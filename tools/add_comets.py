"""Adds the comets of the comet rain event to the original tracks.

A comet is Grumble Volcano's fireball (VolcanoBall1): the game flies it along a route, crashes it and
leaves fire on the road. Here every track gets some, falling on the road at fixed places (the same on every
console); the code decides when they are thrown and moves each throw to a random point of the road (PulsarEngine/Unhinged/Events/CometRainEvent.cpp).
The files come from the user's own copy of the game and are never part of the repository.
"""
import math, random, shutil, struct, subprocess, tempfile, zlib
from pathlib import Path

WSZST = str(Path(__file__).resolve().parent.parent / "PulsarPackCreator" / "Resources" / "wszst.exe")

COMETS = 16                 # per track, has to be coprime with the step used by the code (7)
MAGIC = 0xC0ED              # setting 4: tells the code which fireballs are comets
SPEED = 60
INTERVAL = 600              # only decides how many balls each comet can have in the air (2)
FIRE = 360                  # frames the fire stays on the road
HEIGHT, RISE, DISTANCE = 6000.0, 500.0, 5000.0
SIDE = 0.6                  # of the width of the CPU route
ROUTE_POINTS = 24
ROAD_POINTS = 128           # listed in comets.bin, the code throws each comet at a random one of them
JITTER = 0.15               # how far a comet can move from its even place, as a part of the gap between two
LONGEST_STEP = 12000.0      # two road points farther apart than this are a cannon or a jump, not road


def read_kmp(path):
    data = path.read_bytes()
    count, header = struct.unpack(">2H", data[8:12])
    offsets = struct.unpack(">%dI" % count, data[16:16 + 4 * count])
    ends = list(offsets[1:]) + [len(data) - header]
    return data[:header], [(data[header + a:header + a + 4].decode(), bytearray(data[header + a:header + b]))
                           for a, b in zip(offsets, ends)]


def write_kmp(path, head, sections):
    offsets, body = [], b""
    for _, section in sections:
        offsets.append(len(body))
        body += bytes(section)
    head = bytearray(head)
    struct.pack_into(">I", head, 4, len(head) + len(body))
    struct.pack_into(">%dI" % len(offsets), head, 16, *offsets)
    path.write_bytes(bytes(head) + body)


def fall(land, direction):
    """Points of the parabola which ends on land, coming from the given direction."""
    u = math.sqrt(2 * RISE) + math.sqrt(2 * RISE + 2 * HEIGHT)
    v, g = math.sqrt(2 * RISE) * u, u * u  # height(t) = HEIGHT + v t - g t^2 / 2, with t from 0 to 1
    top = v / g

    def point(t):
        left = (1 - t) * DISTANCE
        return (land[0] + direction[0] * left, land[1] + HEIGHT + v * t - g * t * t / 2,
                land[2] + direction[1] * left)

    # The second point is very close to the first: the game takes the initial direction from them
    times = sorted({0.0, 0.001, top, 1.0} | {i / ROUTE_POINTS for i in range(1, ROUTE_POINTS)})
    return [(point(t), 1 if t == top else 0) for t in times]


def main_loop(kmp):
    """The road points of one lap, in order: at every fork only the first way, so no stretch counts twice."""
    points = [struct.unpack_from(">4f", kmp["ENPT"], 8 + 20 * i)  # position, width
              for i in range(struct.unpack_from(">H", kmp["ENPT"], 4)[0])]
    groups = [struct.unpack_from(">2B6B6B", kmp["ENPH"], 8 + 16 * i)  # first point, points, previous, next
              for i in range(struct.unpack_from(">H", kmp["ENPH"], 4)[0])]
    seen, group = [], 0
    while group not in seen:
        seen.append(group)
        group = next(g for g in groups[group][8:] if g != 0xFF)
    return [points[i] for g in seen[seen.index(group):] for i in range(groups[g][0], groups[g][0] + groups[g][1])]


def places(road, spots):
    """Where each of spots (0 to 1, how far into the lap) is: position and width of the road there."""
    steps = [(a, b, math.dist(a[:3], b[:3])) for a, b in zip(road, road[1:] + road[:1])]
    steps = [step for step in steps if step[2] <= LONGEST_STEP]
    lap = sum(length for _, _, length in steps)
    found = []
    for spot in spots:
        left = spot % 1.0 * lap
        for a, b, length in steps:
            if left <= length:
                break
            left -= length
        t = min(left / length, 1.0) if length else 0.0
        found.append(tuple(p + (q - p) * t for p, q in zip(a, b)))
    return found


def add_to_kmp(path, seed):
    head, sections = read_kmp(path)
    kmp = dict(sections)
    dice = random.Random(seed)
    # Same distance between two comets all around the lap, moved a little so it does not look like a grid
    spots = places(main_loop(kmp), [(i + 0.5 + dice.uniform(-JITTER, JITTER)) / COMETS for i in range(COMETS)])
    poti, gobj = kmp["POTI"], kmp["GOBJ"]
    routes, total = struct.unpack_from(">2H", poti, 4)
    objects = struct.unpack_from(">H", gobj, 4)[0]

    homes = []
    for comet, (x, y, z, width) in enumerate(spots):
        # Moved a bit to the sides
        angle, away = dice.uniform(0, 2 * math.pi), dice.uniform(0, SIDE) * width * 50
        land = (x + math.sin(angle) * away, y, z + math.cos(angle) * away)
        angle = dice.uniform(0, 2 * math.pi)
        route = fall(land, (math.sin(angle), math.cos(angle)))
        homes.append(struct.pack(">3f", *route[-1][0]))

        # Smooth, and it has to stop at the end: a route which loops never lets the ball crash and burn
        poti += struct.pack(">H2B", len(route), 1, 1)
        for position, flag in route:
            poti += struct.pack(">3f2H", *position, flag, 0)
        # id, pad, position, rotation, scale, route, settings, presence
        gobj += struct.pack(">2H9fH8HH", 214, 0, *route[0][0], 0, 0, 0, 1, 1, 1, routes + comet,
                            SPEED, 0, INTERVAL, FIRE, MAGIC, COMETS, comet, 0, 63)
        total += len(route)

    struct.pack_into(">2H", poti, 4, routes + COMETS, total)
    struct.pack_into(">H", gobj, 4, objects + COMETS)
    write_kmp(path, head, sections)

    # For the code: where each comet falls as written above, then points evenly spaced along a lap
    road = places(main_loop(kmp), [i / ROAD_POINTS for i in range(ROAD_POINTS)])
    path.with_name("comets.bin").write_bytes(b"".join(homes) + b"".join(struct.pack(">4f", *p) for p in road))


# The files of the 32 tracks, each with its split screen version (_d)
TRACKS = """beginner farm kinoko factory castle shopping boardcross truck senior water treehouse volcano desert
ridgehighway koopa rainbow""".split()
RETRO = """peach_gc falls_ds obake_sfc mario_64 sherbet_64 heyho_gba town_ds waluigi_gc desert_ds koopa_gba
donkey_64 mario_gc mario_sfc garden_ds donkey_gc koopa_64""".split()
FILES = [name + split for name in [t + "_course" for t in TRACKS] + ["old_" + t for t in RETRO]
         for split in ("", "_d")]


def add_comets(courses, out):
    """courses is the Race/Course folder of the game, out gets a copy of every track with comets."""
    courses, out = Path(courses), Path(out)
    tracks = [courses / (name + ".szs") for name in FILES]
    missing = [track.name for track in tracks if not track.is_file()]
    if missing:
        raise SystemExit(f"Not in {courses}: {', '.join(missing)}")
    out.mkdir(parents=True, exist_ok=True)

    def run(*args):
        subprocess.run([WSZST, *map(str, args), "-q"], check=True)

    with tempfile.TemporaryDirectory() as temp:
        temp = Path(temp)
        volcano = temp / "volcano"
        run("extract", courses / "volcano_course.szs", "--dest", volcano)
        for track in tracks:
            files = temp / "track"
            shutil.rmtree(files, ignore_errors=True)
            run("extract", track, "--dest", files)
            shutil.copy(volcano / "VolcanoBall1.brres", files)
            shutil.copytree(volcano / "effect" / "VolcanoBall1", files / "effect" / "VolcanoBall1",
                            dirs_exist_ok=True)
            add_to_kmp(files / "course.kmp", zlib.crc32(track.stem.removesuffix("_d").encode()))
            run("create", files, "--szs", "--dest", out / track.name, "--overwrite")
    return len(tracks)
