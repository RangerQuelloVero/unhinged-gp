"""Green copy of Pulsar's purple drift effects, for the fourth level of the karts (drift frenzy event).

The purple of those effects is in their colours, not in their textures (grey): the copy changes the hue of the
colours, turns off the colour animations and renames every effect (rk_driftSpark3... -> rk_driftSpark4...,
rk_purple... -> rk_greenn..., same length). The code loads it next to the original (UltraMiniTurbos.cpp).
"""
import struct

RENAMES = ((b"rk_driftSpark3", b"rk_driftSpark4"), (b"rk_purple", b"rk_greenn"))
COLOR_TARGETS = (0, 4, 8, 12)  # in an animation curve: the four colours of a particle


def green(breff):
    data = bytearray(breff)
    # table of the effects: after the file and block headers and the header of the project
    table = 0x18 + struct.unpack_from(">I", data, 0x18)[0]
    count = struct.unpack_from(">H", data, table + 4)[0]
    entry = table + 8
    for _ in range(count):
        entry += 2 + struct.unpack_from(">H", data, entry)[0]
        offset, size = struct.unpack_from(">II", data, entry)
        entry += 8
        start = table + offset
        param = start + 8 + struct.unpack_from(">I", data, start + 4)[0]
        for color in range(param + 4, param + 20, 4):
            rgb = data[color:color + 3]
            low, high = min(rgb), max(rgb)
            if high - low > 30:
                data[color:color + 3] = bytes((low, high, low))
        curves = param + 4 + struct.unpack_from(">I", data, param)[0]
        for i in range(curves, start + size - 3, 4):
            # magic, target, type (0 = bytes, as colours are), channels
            if data[i] in (0xAB, 0xAC) and data[i + 1] in COLOR_TARGETS and data[i + 2] == 0 and 0 < data[i + 3] <= 7:
                data[i + 3] = 0
    result = bytes(data)
    for old, new in RENAMES:
        result = result.replace(old, new)
    return result
