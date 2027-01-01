"""Adds to the original tracks what the comet rain, Kamek and Goomba horde events need.

A comet is Grumble Volcano's fireball (VolcanoBall1): the game flies it along a route, crashes it and
leaves fire on the road. Here every track gets some, falling on the road at fixed places (the same on every
console); the code decides when they are thrown and moves each throw to a random point of the road (PulsarEngine/Unhinged/Events/CometRainEvent.cpp).
Each track also gets the Goomba of the Kamek event, taken from GCN Mario Circuit (KamekEvent.cpp).
The horde is made of the game's own Goombas, also from GCN Mario Circuit, walking across the road in
groups; the code shows them only during the event (GoombaHordeEvent.cpp).
The files come from the user's own copy of the game and are never part of the repository.
"""
import math, random, shutil, struct, subprocess, tempfile, zlib
from pathlib import Path

from make_koopa import make_koopa

# An edited Goomba (model, bones, animations) put here is used in place of the game's one; not committed
GOOMBA = Path(__file__).resolve().parent.parent / "local" / "ugp_goomba.brres"
KOOPA = GOOMBA.with_name("ugp_koopa.brres")  # same, for the Koopa made by make_koopa.py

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

GOOMBA_ID = 401             # the game's Goomba object (Kuribo)
HORDE_MAGIC = 0x60BA        # setting 8: tells the code which Goombas are of the horde
# 0 groups: the horde is off, the game hangs loading the next race when the tracks have its Goombas.
# With 8 it is back (the code takes at most 32 Goombas)
HORDE_GROUPS, GROUP_SIZE = 0, 4
GROUP_STEP = 450.0          # along the road, between two Goombas of a group
CROSSING = 0.7              # of the half width of the road, how far from the middle they walk
LONGEST_CROSSING = 1200.0   # same, at most
# KCL types a Goomba can stand on: road, off road, boost, ramps, jump pad, item road, sticky and moving road
FLOORS = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0x13, 0x15, 0x16, 0x17, 0x1D}
# The Goomba and the Koopa of the Kamek event, which is not in the mod for now: without it they only take memory
KAMEK = False
CELL = 2000.0               # size of the squares the floor triangles are sorted in


def read_floor(path):
    """The floor triangles of course.kcl, sorted in squares of the map."""
    data = path.read_bytes()
    positions, normals, prisms, octree = struct.unpack_from(">4I", data)
    prisms += 0x10
    vector = lambda base, i: struct.unpack_from(">3f", data, base + 12 * i)
    cross = lambda a, b: (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
    dot = lambda a, b: sum(x * y for x, y in zip(a, b))
    cells = {}
    for offset in range(prisms, octree - 15, 16):
        length, position, face, na, nb, nc, flag = struct.unpack_from(">f6H", data, offset)
        if flag & 0x1F not in FLOORS:
            continue
        up, third = vector(normals, face), vector(normals, nc)
        if up[1] < 0.5:
            continue
        first = vector(positions, position)
        corners = [first]
        for edge in (cross(vector(normals, nb), up), cross(vector(normals, na), up)):
            along = dot(edge, third)
            if abs(along) < 1e-6:
                break
            corners.append(tuple(p + e * length / along for p, e in zip(first, edge)))
        if len(corners) < 3:
            continue
        xs, zs = [c[0] for c in corners], [c[2] for c in corners]
        for i in range(int(min(xs) // CELL), int(max(xs) // CELL) + 1):
            for j in range(int(min(zs) // CELL), int(max(zs) // CELL) + 1):
                cells.setdefault((i, j), []).append(corners)
    return cells


def ground(floor, x, y, z):
    """Height of the highest floor under (x, z) not far from y, None if there is none."""
    best = None
    for a, b, c in floor.get((int(x // CELL), int(z // CELL)), ()):
        area = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2])
        if not area:
            continue
        u = ((b[2] - c[2]) * (x - c[0]) + (c[0] - b[0]) * (z - c[2])) / area
        v = ((c[2] - a[2]) * (x - c[0]) + (a[0] - c[0]) * (z - c[2])) / area
        if min(u, v, 1 - u - v) < -0.001:
            continue
        height = u * a[1] + v * b[1] + (1 - u - v) * c[1]
        if y - 800 <= height <= y + 300 and (best is None or height > best):
            best = height
    return best


def horde(road, floor, dice):
    """Routes of the horde: each goes from one side of the road to the other, on the ground."""
    lap = sum(s for s in (math.dist(a[:3], b[:3]) for a, b in zip(road, road[1:] + road[:1])) if s <= LONGEST_STEP)
    routes = []
    for group in range(HORDE_GROUPS):
        center = (group + 0.5 + dice.uniform(-JITTER, JITTER)) / HORDE_GROUPS
        for member in range(GROUP_SIZE):
            spot = center + (member - (GROUP_SIZE - 1) / 2) * GROUP_STEP / lap
            behind, (x, y, z, width), ahead = places(road, [spot - 100 / lap, spot, spot + 100 / lap])
            dx, dz = ahead[0] - behind[0], ahead[2] - behind[2]
            size = math.hypot(dx, dz)
            if not size:
                continue
            side = 1 if member % 2 else -1          # they walk in opposite directions
            half = min(width * 50 * CROSSING, LONGEST_CROSSING)
            for part in (1.0, 0.6, 0.3):            # narrower where the road ends before
                points = []
                for t in (-side, 0, side):
                    px, pz = x - dz / size * half * part * t, z + dx / size * half * part * t
                    height = ground(floor, px, y, pz)
                    if height is None:
                        break
                    points.append((px, height, pz))
                if len(points) == 3:
                    routes.append(points)
                    break
    return routes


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

    goombas = horde(main_loop(kmp), read_floor(path.with_name("course.kcl")), dice)
    for number, route in enumerate(goombas):
        # Not smooth, back and forth
        poti += struct.pack(">H2B", len(route), 0, 1)
        for position in route:
            poti += struct.pack(">3f2H", *position, 15, 0)
        yaw = math.degrees(math.atan2(route[-1][0] - route[0][0], route[-1][2] - route[0][2])) + 90
        # Settings as GCN Mario Circuit's: frames to come back, speed, animation speed
        gobj += struct.pack(">2H9fH8HH", GOOMBA_ID, 0, *route[0], 0, yaw, 0, 1, 1, 1, routes + COMETS + number,
                            600, 40, 120, 0, 0, 0, number, HORDE_MAGIC, 63)
        total += len(route)
    if goombas:                             # without the file the event is never picked
        path.with_name("ugp_horde.bin").write_bytes(struct.pack(">I", len(goombas)))

    struct.pack_into(">2H", poti, 4, routes + COMETS + len(goombas), total)
    struct.pack_into(">H", gobj, 4, objects + COMETS + len(goombas))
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
    """courses is the Race/Course folder of the game, out gets a copy of every track with comets and the Goombas."""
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
        circuit = temp / "circuit"
        run("extract", courses / "old_mario_gc.szs", "--dest", circuit)
        goomba = GOOMBA if GOOMBA.is_file() else circuit / "kuribo.brres"
        koopa = None
        if KAMEK:
            award = temp / "award"
            run("extract", courses.parent.parent / "Demo" / "Award.szs", "--dest", award)
            koopa = KOOPA.read_bytes() if KOOPA.is_file() else make_koopa((award / "nk.brres").read_bytes())
        for track in tracks:
            files = temp / "track"
            shutil.rmtree(files, ignore_errors=True)
            run("extract", track, "--dest", files)
            shutil.copy(volcano / "VolcanoBall1.brres", files)
            if KAMEK:
                shutil.copy(goomba, files / "ugp_goomba.brres")
                (files / "ugp_koopa.brres").write_bytes(koopa)
            if HORDE_GROUPS:
                # The horde's Goombas, the game's object with its animation sounds
                shutil.copy(circuit / "kuribo.brres", files / "kuribo.brres")
                shutil.copytree(circuit / "brasd" / "kuribo", files / "brasd" / "kuribo", dirs_exist_ok=True)
            shutil.copytree(volcano / "effect" / "VolcanoBall1", files / "effect" / "VolcanoBall1",
                            dirs_exist_ok=True)
            add_to_kmp(files / "course.kmp", zlib.crc32(track.stem.removesuffix("_d").encode()))
            run("create", files, "--szs", "--dest", out / track.name, "--overwrite")
    return len(tracks)
