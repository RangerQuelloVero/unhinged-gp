"""Makes the running Koopa of the Kamek event out of the one of the game's award ceremony.

The game has a standing Koopa Troopa (Demo/Award.szs, nk.brres) but no run for it, so the run is written here:
the legs, arms and body are posed for every frame of a cycle and put in place of the data of one of its
animations (demooth, which keeps its name: the bones are then found exactly as before).
Only the user's own copy of the game is read, and the result is never part of the repository.
"""
import math, struct

FRAMES = 32     # of a cycle, two steps
ANIMATION = "demooth"
AXES = "xyz"


def u32(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def s32(data, offset):
    return struct.unpack_from(">i", data, offset)[0]


def string(data, offset):
    return bytes(data[offset:offset + u32(data, offset - 4)]).decode("latin1")


def group(data, start):
    """The entries of a resource group: name, data, where the entry is."""
    for i in range(1, u32(data, start + 4) + 1):
        entry = start + 8 + 16 * i
        yield string(data, start + s32(data, entry + 8)), start + s32(data, entry + 12), entry


def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]


def transpose(a):
    return [list(row) for row in zip(*a)]


def turn(axis, degrees):
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    return {"x": [[1, 0, 0], [0, c, -s], [0, s, c]],
            "y": [[c, 0, s], [0, 1, 0], [-s, 0, c]],
            "z": [[c, -s, 0], [s, c, 0], [0, 0, 1]]}[axis]


def from_angles(angles):
    """The rotation of a bone: around x, then y, then z."""
    return mul(turn("z", angles[2]), mul(turn("y", angles[1]), turn("x", angles[0])))


def to_angles(m, before):
    """The angles of a rotation which are closest to the ones of the frame before."""
    if abs(m[2][0]) > 0.99999:  # y at a right angle: only the sum or difference of x and z matters
        side = -1 if m[2][0] > 0 else 1
        x, y, z = math.degrees(math.atan2(side * m[0][1], side * m[0][2])), 90 * side, 0.0
        found = [(x, y, z)]
    else:
        x = math.degrees(math.atan2(m[2][1], m[2][2]))
        y = math.degrees(math.asin(-m[2][0]))
        z = math.degrees(math.atan2(m[1][0], m[0][0]))
        found = [(x, y, z), (x + 180, 180 - y, z + 180)]
    near = [[a + 360 * round((b - a) / 360) for a, b in zip(angles, before)] for angles in found]
    return min(near, key=lambda angles: sum((a - b) ** 2 for a, b in zip(angles, before)))


def run_pose(phase):
    """Turns of the bones, around the axes of the model (x to its left, y up, z forward), and height of the body.

    A negative turn around x swings a leg or a hanging arm forward."""
    wave = math.sin(2 * math.pi * phase)
    turns = {"spin": [("y", 9 * wave), ("x", 16)], "face_1": [("x", -12)]}
    for side, sign, shift in (("l", 1, 0.0), ("r", -1, 0.5)):
        at = 2 * math.pi * (phase + shift)
        thigh = -48 * math.sin(at)
        knee = 14 + 70 * max(0.0, math.cos(at))  # bent while the leg comes forward
        turns[f"leg_{side}1"] = [("x", thigh)]
        turns[f"leg_{side}2"] = [("x", knee)]
        turns[f"ankle_{side}1"] = [("x", -0.6 * (thigh + knee))]
        # down from the T pose, then swinging against the leg of the same side
        turns[f"arm_{side}1"] = [("x", 42 * math.sin(at)), ("z", -70 * sign)]
        turns[f"arm_{side}2"] = [("x", -65)]
    return turns, 2.5 - 2.5 * math.cos(4 * math.pi * phase)


def read_bones(data, model):
    bones = {}
    for name, at, _ in group(data, model + s32(data, model + 0x14)):
        parent = s32(data, at + 0x5C)
        bones[at] = {"name": name, "parent": at + parent if parent else None,
                     "angles": struct.unpack_from(">3f", data, at + 0x2C),
                     "move": struct.unpack_from(">3f", data, at + 0x38)}
    for bone in bones.values():  # parents come first
        above = bones[bone["parent"]]["rest"] if bone["parent"] else [[1, 0, 0], [0, 1, 0], [0, 0, 1]]
        bone["above"] = above
        bone["rest"] = mul(above, from_angles(bone["angles"]))
    return {bone["name"]: bone for bone in bones.values()}


def animate(bones):
    """For each bone, its angles and position at every frame of the cycle (the last is the first again)."""
    result = {name: ([], []) for name in bones}
    for frame in range(FRAMES + 1):
        turns, height = run_pose(frame / FRAMES)
        for name, bone in bones.items():
            turned = from_angles(bone["angles"])
            change = [[1, 0, 0], [0, 1, 0], [0, 0, 1]]
            for axis, degrees in turns.get(name, []):
                change = mul(change, turn(axis, degrees))
            # the turn is given in the space of the model, the bone turns in the one of its parent
            turned = mul(transpose(bone["above"]), mul(change, mul(bone["above"], turned)))
            angles, places = result[name]
            angles.append(to_angles(turned, angles[-1] if angles else bone["angles"]))
            move = list(bone["move"])
            if bone["parent"] is None:
                move[1] += height
            places.append(move)
    return result


def channel(values):
    """A number if it never changes, else keyframes (format I12: frame, value, slope)."""
    if max(values) - min(values) < 0.001:
        return values[0], None
    keys = struct.pack(">2Hf", len(values), 0, 1.0 / FRAMES)
    for frame, value in enumerate(values):
        before = values[frame - 1] if frame else values[FRAMES - 1]
        after = values[frame + 1] if frame < FRAMES else values[1]
        slope = (after - before) / 2
        keys += struct.pack(">3f", frame, value, slope)
    return None, keys


def entry(name_offset, old_code, angles, places):
    """The data of one bone in a CHR0 animation: scale of one, rotation and translation."""
    channels = [channel([a[i] for a in angles]) for i in range(3)] + [channel([p[i] for p in places])
                                                                      for i in range(3)]
    # keeps the flags about the model and the scale of the parent; no scale of its own
    code = old_code & 0x1F80 | 0x1 | 0x8 | 0x10 | 0xE000 | 0x800000 | 0x1000000 | 3 << 27 | 3 << 30
    words, keys = [], b""
    for i, (fixed, track) in enumerate(channels):
        if track is None:
            code |= 1 << (16 + i)
            words.append(struct.pack(">f", fixed))
        else:
            words.append(struct.pack(">I", 8 + 4 * 6 + len(keys)))
            keys += track
    return struct.pack(">iI", name_offset, code) + b"".join(words) + keys


def make_koopa(source):
    """source is nk.brres of Award.szs; returns it with the run in place of one animation."""
    data = bytearray(source)
    if data[:4] != b"bres":
        raise SystemExit("The Koopa of Award.szs is not a BRRES file")
    folders = {name: at for name, at, _ in group(data, struct.unpack_from(">H", data, 12)[0] + 8)}
    model = next(at for name, at, _ in group(data, folders["3DModels(NW4R)"]) if name == "model")
    old, record = next((at, rec) for name, at, rec in group(data, folders["AnmChr(NW4R)"]) if name == ANIMATION)
    if u32(data, old + 8) != 5:
        raise SystemExit("The Koopa of Award.szs has an animation of an unknown version")
    frames = animate(read_bones(data, model))

    # A copy of the animation at the end of the file, where it has room to grow
    data += bytes(-len(data) % 32)
    new = len(data)
    moved = old - new  # to be added to every offset from the animation to a name
    animation = bytearray(source[old:old + u32(source, old + 4)])
    animation += bytes(-len(animation) % 4)
    struct.pack_into(">i", animation, 0x0C, -new)
    for offset in (0x18, 0x1C):
        if s32(animation, offset):
            struct.pack_into(">i", animation, offset, s32(animation, offset) + moved)
    struct.pack_into(">H", animation, 0x20, FRAMES)
    struct.pack_into(">I", animation, 0x24, 1)  # loops

    start = s32(animation, 0x10)
    for i in range(1, u32(animation, start + 4) + 1):
        place = start + 8 + 16 * i
        block = start + s32(animation, place + 12)
        name = string(data, old + start + s32(source, old + place + 8))
        block_name = s32(animation, block) + old + block - (new + len(animation))
        made = entry(block_name, u32(animation, block + 4), *frames[name])
        # the names are now before the animation: a negative offset, which the console adds just the same
        struct.pack_into(">i", animation, place + 8, s32(animation, place + 8) + moved)
        struct.pack_into(">i", animation, place + 12, len(animation) - start)
        animation += made
    struct.pack_into(">I", animation, 4, len(animation))

    struct.pack_into(">i", data, record + 12, new - folders["AnmChr(NW4R)"])
    data += animation
    struct.pack_into(">I", data, 8, len(data))
    return bytes(data)
