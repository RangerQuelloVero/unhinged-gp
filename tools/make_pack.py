"""Builds the Riivolution pack of Unhinged GP in out/pack, with the original tracks only.

Config.pul is what Pulsar's Pack Creator would produce; here it is written directly.
With --courses (the Race/Course folder extracted from your own game) the tracks get the comets of the
comet rain event; without it that event never happens.
With --iso it also writes out/unhinged-gp.json, a preset Dolphin can launch.
Run build.ps1 first.
"""
import argparse, json, shutil, struct, subprocess, tempfile
from pathlib import Path

from add_comets import add_comets
from green_sparks import green

NAME = "UnhingedGP"
ROOT = Path(__file__).resolve().parent.parent
RESOURCES = ROOT / "PulsarPackCreator" / "Resources"
ROOM_KEY = 0x55474750          # rooms are only joinable with the same key
WIIMMFI_REGION = 5721          # not used offline
BADGES = {"event_fog.tpl": "ev_fog.tpl", "event_rain.tpl": "ev_rain_.tpl", "event_comet.tpl": "ev_comet.tpl",
          "event_ice.tpl": "ev_ice.tpl", "event_frenzy.tpl": "ev_frenzy.tpl",
          "event_horde.tpl": "ev_horde.tpl", "event_tornado.tpl": "ev_torn.tpl"}
ICONS = {"mystery_orb.tpl": "fm_item_feather.tpl", "bubble_shield.tpl": "fm_item_megaTC.tpl",
         "boo.tpl": "fm_item_feather_2.tpl",
         "shell_banana.tpl": "fm_item_feather_3.tpl"}


def bmg():
    """Menu texts, encoded with the Wiimm tool shipped with Pulsar."""
    text = (RESOURCES / "BMG.txt").read_text(encoding="utf-8-sig")
    text = text.replace("{CC}", "100").replace("{date}", NAME).replace("Wiimmfi", "UGP Connection")
    with tempfile.TemporaryDirectory() as temp:
        (Path(temp) / "BMG.txt").write_text(text + "\n", encoding="utf-8")
        subprocess.run([str(RESOURCES / "wbmgt.exe"), "encode", "BMG.txt"], cwd=temp, check=True)
        return (Path(temp) / "BMG.bmg").read_bytes()


def config():
    info = struct.pack(">5I5?HB40x", ROOM_KEY, 0, 100, WIIMMFI_REGION, 4,
                       False, False, False, False, False, 0, 30)
    info_section = struct.pack(">4sII", b"INFO", 1, 12 + len(info)) + info
    # No custom cups, original tracks shown first (regsMode 1), no trophies, no variants
    cups_section = struct.pack(">4sIIHBx4HI", b"CUPS", 3, 28, 0, 1, 0, 0, 0, 0, 0)
    header_size = 36
    info_offset = header_size
    cups_offset = info_offset + len(info_section)
    bmg_offset = cups_offset + len(cups_section)
    header = struct.pack(">4sIiii16s", b"PULS", 3, info_offset, cups_offset, bmg_offset,
                         ("/" + NAME).encode())
    return header + info_section + cups_section + bmg() + b"FILE\n"


def add_picture(layout, source, name, texture):
    """Adds to a layout a picture like the one called source, with its own name and texture."""
    head, count = layout[:16], struct.unpack_from(">H", layout, 14)[0]
    sections, offset = [], 16
    for _ in range(count):
        size = struct.unpack_from(">I", layout, offset + 4)[0]
        sections.append(bytearray(layout[offset:offset + size]))
        offset += size

    def find(magic):
        return next(i for i, section in enumerate(sections) if section[:4] == magic)

    def resize(section):
        section += b"\0" * (-len(section) % 4)
        struct.pack_into(">I", section, 4, len(section))

    # texture list: (offset of the name, 0) for each texture, then the names
    txl = sections[find(b"txl1")]
    textures = struct.unpack_from(">H", txl, 8)[0]
    names = [bytes(txl[12 + struct.unpack_from(">I", txl, 12 + 8 * i)[0]:]).split(b"\0")[0] for i in range(textures)]
    names.append(texture)
    table, strings = b"", b""
    for string in names:
        table += struct.pack(">2I", 8 * len(names) + len(strings), 0)
        strings += string + b"\0"
    txl[8:] = struct.pack(">2H", len(names), 0) + table + strings
    resize(txl)

    # the picture, and the material it uses
    picture = next(i for i, section in enumerate(sections)
                   if section[:4] == b"pic1" and section[12:28].rstrip(b"\0") == source)
    pane = bytearray(sections[picture])
    old = struct.unpack_from(">H", pane, 0x5C)[0]

    mat = sections[find(b"mat1")]
    materials = struct.unpack_from(">H", mat, 8)[0]
    starts = list(struct.unpack_from(">%dI" % materials, mat, 12))
    ends = starts[1:] + [len(mat)]
    blocks = [bytearray(mat[a:b]) for a, b in zip(starts, ends)]
    block = bytearray(blocks[old])
    block[:20] = name.ljust(20, b"\0")
    # name, three colours, four constant colours, flags; then the first texture map starts with its texture
    struct.pack_into(">H", block, 20 + 3 * 8 + 4 * 4 + 4, textures)
    blocks.append(block)
    position, table = 12 + 4 * len(blocks), b""
    for one in blocks:
        table += struct.pack(">I", position)
        position += len(one)
    mat[8:] = struct.pack(">2H", len(blocks), 0) + table + b"".join(blocks)
    resize(mat)

    pane[12:28] = name.ljust(16, b"\0")
    struct.pack_into(">H", pane, 0x5C, materials)
    sections.insert(picture + 1, pane)

    body = b"".join(bytes(section) for section in sections)
    head = bytearray(head)
    struct.pack_into(">I", head, 8, 16 + len(body))
    struct.pack_into(">H", head, 14, len(sections))
    return bytes(head) + body


def add_event_layout(files):
    """Copies a small layout of Pulsar's with two pictures, adds two more and gives them the badges of the events."""
    layout = files / "game_image" / "blyt" / "ko_winner.brlyt"
    control = files / "game_image" / "ctrl" / "ko_winner.brctr"

    def rename(data, old, new):
        assert old in data and len(new) <= len(old), old
        return data.replace(old, new.ljust(len(old), b"\0"))

    data = rename(layout.read_bytes(), b"tt_baby_luigi_64x64.tpl", b"ev_fog.tpl")
    data = rename(data, b"ko_crown.tpl", b"ev_rain_.tpl")
    data = bytearray(add_picture(rename(data, b"ko_winner", b"ugp_event"), b"crown", b"comet", b"ev_comet.tpl"))
    data = bytearray(add_picture(bytes(data), b"comet", b"ice", b"ev_ice.tpl"))
    data = bytearray(add_picture(bytes(data), b"ice", b"frenzy", b"ev_frenzy.tpl"))
    data = bytearray(add_picture(bytes(data), b"frenzy", b"horde", b"ev_horde.tpl"))
    data = bytearray(add_picture(bytes(data), b"horde", b"tornado", b"ev_torn.tpl"))
    # all pictures the same size and in the same place: only one is shown at a time
    for name in (b"chara", b"crown", b"comet", b"ice", b"frenzy", b"horde", b"tornado"):
        pane = data.index(b"pic1", data.index(b"ugp_event_null"))
        while data[pane + 12:pane + 28].rstrip(b"\0") != name:
            pane = data.index(b"pic1", pane + 4)
        struct.pack_into(">3f", data, pane + 36, 0, 0, 0)          # position
        struct.pack_into(">4f", data, pane + 60, 1, 1, 32, 32)     # scale, size
    layout.with_name("ugp_event.brlyt").write_bytes(data)
    control.with_name("ugp_event.brctr").write_bytes(rename(control.read_bytes(), b"ko_winner", b"ugp_event"))
    for badge, texture in BADGES.items():
        shutil.copy(ROOT / "assets" / badge, files / "game_image" / "timg" / texture)


def add_icons(archive):
    """Puts the icons of the new items in Pulsar's race assets, over the ones this mod does not use."""
    wszst = str(RESOURCES / "wszst.exe")
    with tempfile.TemporaryDirectory() as temp:
        shutil.copy(archive, Path(temp) / "in.szs")
        subprocess.run([wszst, "extract", "in.szs", "--dest", "files", "-q"], cwd=temp, check=True)
        for icon, replaced in ICONS.items():
            target = Path(temp) / "files" / "game_image" / "timg" / replaced
            if not target.is_file():
                raise SystemExit(f"{replaced} is not in {archive.name}")
            shutil.copy(ROOT / "assets" / icon, target)
        add_event_layout(Path(temp) / "files")
        # the item window has room for one more picture only: the second road shell gets a new one
        layout = Path(temp) / "files" / "game_image" / "blyt" / "PULitem.brlyt"
        layout.write_bytes(add_picture(layout.read_bytes(), b"feather_3", b"shell_mush", b"sh_mush.tpl"))
        shutil.copy(ROOT / "assets" / "shell_mushroom.tpl", Path(temp) / "files" / "game_image" / "timg" / "sh_mush.tpl")
        subprocess.run([wszst, "create", "files", "--szs", "--dest", "out.szs", "-q"], cwd=temp, check=True)
        shutil.copy(Path(temp) / "out.szs", archive)


# icons of the filter grid which are ours, under short names of their own
GRID_ICONS = {"mystery_orb.tpl": "ug_orb.tpl", "bubble_shield.tpl": "ug_bubb.tpl", "boo.tpl": "ug_boo.tpl",
              "event_fog.tpl": "ug_fog.tpl", "event_ice.tpl": "ug_ice.tpl", "event_tornado.tpl": "ug_torn.tpl",
              "event_comet.tpl": "ug_comet.tpl", "event_frenzy.tpl": "ug_fren.tpl", "event_rain.tpl": "ug_rain.tpl"}


def button_layout(data):
    """Turns the arrow button of the team selection into a square one with a full colour picture."""
    head, count = bytearray(data[:16]), struct.unpack_from(">H", data, 14)[0]
    sections, offset = [], 16
    for _ in range(count):
        size = struct.unpack_from(">I", data, offset + 4)[0]
        sections.append(bytearray(data[offset:offset + size]))
        offset += size
    mat = next(section for section in sections if section[:4] == b"mat1")
    materials = struct.unpack_from(">H", mat, 8)[0]
    starts = list(struct.unpack_from(">%dI" % materials, mat, 12))
    blocks = [bytearray(mat[a:b]) for a, b in zip(starts, starts[1:] + [len(mat)])]

    # A box of 66x50 units with a square picture: units are wider than tall on a 16:9 screen
    icon = None
    boxes = {b"touch": (0, 0, 70, 54), b"color_base": (0, 0, 62, 46), b"shadow": (1, -2, 66, 50),
             b"fuchi_black": (0, 0, 66, 50), b"border": (0, 0, 64, 48), b"color_down": (0, 0, 66, 50),
             b"color_yajirushi": (0, 0, 52, 37)}
    for section in sections:
        if section[:4] not in (b"pan1", b"pic1", b"bnd1"):
            continue
        name = bytes(section[12:28]).rstrip(b"\0")
        if name in (b"RootPane", b"pause_w_fade_n"):
            continue
        struct.pack_into(">2f", section, 60, 1, 1)  # scale
        if name == b"pause_w_null":
            continue
        x, y, width, height = boxes.get(name, (0, 0, 0, 0))  # the arrow and its lights take no room
        struct.pack_into(">2f", section, 36, x, y)
        struct.pack_into(">2f", section, 68, width, height)
        if name == b"color_yajirushi":
            section[10] = 255  # opaque
            section[76:92] = b"\xff" * 16  # white corners
            struct.pack_into(">8f", section, 96, 0, 0, 1, 0, 0, 1, 1, 1)  # the whole texture
            icon = struct.unpack_from(">H", section, 0x5C)[0]

    # the icon keeps its own colours: black stays black, white stays white, one texture and nothing else
    old = blocks[icon]
    texture = struct.unpack_from(">H", old, 64)[0]
    block = bytearray(old[:20])
    block += struct.pack(">4h", 0, 0, 0, 0) + struct.pack(">4h", 255, 255, 255, 255) + struct.pack(">4h", 255, 255, 255, 255)
    block += b"\xff" * 16
    block += struct.pack(">I", 1 | 1 << 4 | 1 << 8)  # a texture, its transform and its coordinates
    block += struct.pack(">HBB", texture, 0, 0) + struct.pack(">5f", 0, 0, 0, 1, 1) + bytes((1, 4, 30, 0))
    blocks[icon] = block
    position, table = 12 + 4 * len(blocks), b""
    for one in blocks:
        table += struct.pack(">I", position)
        position += len(one)
    mat[8:] = struct.pack(">2H", len(blocks), 0) + table + b"".join(blocks)
    struct.pack_into(">I", mat, 4, len(mat))

    body = b"".join(bytes(section) for section in sections)
    struct.pack_into(">I", head, 8, 16 + len(body))
    # behind the icon, a picture like it with the box which says whether the button is on
    data = add_picture(bytes(head) + body, b"color_yajirushi", b"state", b"ug_on.tpl")
    sections, offset = [], 16
    for _ in range(struct.unpack_from(">H", data, 14)[0]):
        size = struct.unpack_from(">I", data, offset + 4)[0]
        sections.append(bytearray(data[offset:offset + size]))
        offset += size
    names = [bytes(section[12:28]).rstrip(b"\0") if section[:4] == b"pic1" else None for section in sections]
    state = sections.pop(names.index(b"state"))
    struct.pack_into(">2f", state, 68, 60, 44)
    sections.insert(names.index(b"color_yajirushi"), state)
    return blank_arrow(data[:16] + b"".join(bytes(section) for section in sections))


def blank_arrow(data):
    """The lights of the arrow are brought back by its animations when selected or pressed: they keep their
    place but show a texture with nothing in it."""
    head, sections, offset = bytearray(data[:16]), [], 16
    for _ in range(struct.unpack_from(">H", data, 14)[0]):
        size = struct.unpack_from(">I", data, offset + 4)[0]
        sections.append(bytearray(data[offset:offset + size]))
        offset += size
    txl = next(section for section in sections if section[:4] == b"txl1")
    count = struct.unpack_from(">H", txl, 8)[0]
    names = [bytes(txl[12 + struct.unpack_from(">I", txl, 12 + 8 * i)[0]:]).split(b"\0")[0] for i in range(count)]
    names.append(b"ug_none.tpl")
    table, strings = b"", b""
    for string in names:
        table += struct.pack(">2I", 8 * len(names) + len(strings), 0)
        strings += string + b"\0"
    txl[8:] = struct.pack(">2H", len(names), 0) + table + strings
    txl += b"\0" * (-len(txl) % 4)
    struct.pack_into(">I", txl, 4, len(txl))

    mat = next(section for section in sections if section[:4] == b"mat1")
    lights = (b"chara_shadow", b"chara_c_down", b"chara_light_01", b"chara_light_02")
    blanked = 0
    for section in sections:
        if section[:4] == b"pic1" and bytes(section[12:28]).rstrip(b"\0") in lights:
            material = struct.unpack_from(">H", section, 0x5C)[0]
            start = struct.unpack_from(">I", mat, 12 + 4 * material)[0]
            struct.pack_into(">H", mat, start + 64, count)  # its first texture
            blanked += 1
    assert blanked == len(lights), blanked

    body = b"".join(bytes(section) for section in sections)
    struct.pack_into(">I", head, 8, 16 + len(body))
    return bytes(head) + body


def box_texture(fill, frame):
    """A 64x64 opaque RGB5A3 texture, a fill within a frame, with the header of one of ours."""
    header = (ROOT / "assets" / "boo.tpl").read_bytes()[:-64 * 64 * 2]
    pixels = bytearray()
    for tile_y in range(0, 64, 4):
        for tile_x in range(0, 64, 4):
            for y in range(tile_y, tile_y + 4):
                for x in range(tile_x, tile_x + 4):
                    r, g, b = frame if min(x, y, 63 - x, 63 - y) < 5 else fill
                    pixels += struct.pack(">H", 0x8000 | r >> 3 << 10 | g >> 3 << 5 | b >> 3)
    return header + bytes(pixels)


def add_filter_grid(archive):
    """Adds to Pulsar's UI assets the button of the filter grid, a copy of the team arrow, and our icons."""
    wszst = str(RESOURCES / "wszst.exe")
    with tempfile.TemporaryDirectory() as temp:
        shutil.copy(archive, Path(temp) / "in.szs")
        subprocess.run([wszst, "extract", "in.szs", "--dest", "files", "-q"], cwd=temp, check=True)
        button = Path(temp) / "files" / "button"
        layout = (button / "blyt" / "TeamArrow.brlyt").read_bytes()
        (button / "blyt" / "ItemArrow.brlyt").write_bytes(button_layout(layout))
        control = (button / "ctrl" / "TeamArrow.brctr").read_bytes()
        (button / "ctrl" / "ItemArrow.brctr").write_bytes(control.replace(b"TeamArrow", b"ItemArrow"))
        for animation in (button / "anim").glob("TeamArrow*"):
            shutil.copy(animation, animation.with_name(animation.name.replace("TeamArrow", "ItemArrow")))
        for icon, name in GRID_ICONS.items():
            shutil.copy(ROOT / "assets" / icon, button / "timg" / name)
        (button / "timg" / "ug_on.tpl").write_bytes(box_texture((245, 245, 245), (255, 190, 0)))
        (button / "timg" / "ug_off.tpl").write_bytes(box_texture((28, 28, 28), (90, 90, 90)))
        empty = box_texture((0, 0, 0), (0, 0, 0))
        (button / "timg" / "ug_none.tpl").write_bytes(empty[:-64 * 64 * 2] + bytes(64 * 64 * 2))  # all see-through
        subprocess.run([wszst, "create", "files", "--szs", "--dest", "out.szs", "-q"], cwd=temp, check=True)
        shutil.copy(Path(temp) / "out.szs", archive)


def add_green_sparks(archive):
    """Adds to Pulsar's common assets the green copy of its purple drift effects."""
    wszst = str(RESOURCES / "wszst.exe")
    with tempfile.TemporaryDirectory() as temp:
        shutil.copy(archive, Path(temp) / "in.szs")
        subprocess.run([wszst, "extract", "in.szs", "--dest", "files", "-q"], cwd=temp, check=True)
        effects = Path(temp) / "files" / "Effect"
        (effects / "PulsarGreen.breff").write_bytes(green((effects / "Pulsar.breff").read_bytes()))
        shutil.copy(effects / "Pulsar.breft", effects / "PulsarGreen.breft")
        subprocess.run([wszst, "create", "files", "--szs", "--dest", "out.szs", "-q"], cwd=temp, check=True)
        shutil.copy(Path(temp) / "out.szs", archive)


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--iso", help="your own copy of the game, only read by Dolphin")
    args.add_argument("--courses", help="Race/Course folder of your own copy of the game")
    args = args.parse_args()

    code = ROOT / "out" / "Code.pul"
    pack = ROOT / "out" / "pack"
    files = pack / NAME
    for folder in ("Binaries", "Assets", "Tracks", "Ghosts/Experts", "My Stuff", "CTBRSTM"):
        (files / folder).mkdir(parents=True, exist_ok=True)
    shutil.copy(code, files / "Binaries" / "Code.pul")
    shutil.copy(RESOURCES / "Loader.pul", files / "Binaries" / "Loader.pul")
    for asset in ("RaceAssets.szs", "CommonAssets.szs", "UIAssets.szs"):
        shutil.copy(RESOURCES / asset, files / "Assets" / asset)
    add_icons(files / "Assets" / "RaceAssets.szs")
    add_filter_grid(files / "Assets" / "UIAssets.szs")
    add_green_sparks(files / "Assets" / "CommonAssets.szs")
    (files / "Binaries" / "Config.pul").write_bytes(config())
    if args.courses:
        print("Comets added to", add_comets(args.courses, files / "Tracks"), "tracks")

    xml = pack / "riivolution" / (NAME + ".xml")
    xml.parent.mkdir(exist_ok=True)
    xml.write_text((RESOURCES / "Base.xml").read_text(encoding="utf-8-sig").replace("{$pack}", NAME),
                   encoding="utf-8")

    if args.iso:
        preset = {
            "type": "dolphin-game-mod-descriptor", "version": 1,
            "base-file": Path(args.iso).resolve().as_posix(), "display-name": "Unhinged GP",
            "riivolution": {"patches": [{
                "xml": xml.as_posix(), "root": pack.as_posix(),
                "options": [{"section-name": NAME, "option-name": "Pack", "choice": 1},
                            {"section-name": NAME, "option-name": "My Stuff", "choice": 0}]}]}}
        (ROOT / "out" / "unhinged-gp.json").write_text(json.dumps(preset, indent=2), encoding="utf-8")
    print("Pack ready:", pack)


if __name__ == "__main__":
    main()
