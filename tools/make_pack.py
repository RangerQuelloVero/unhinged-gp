"""Builds the Riivolution pack of Unhinged GP in out/pack, with the original tracks only.

Config.pul is what Pulsar's Pack Creator would produce; here it is written directly.
With --iso it also writes out/unhinged-gp.json, a preset Dolphin can launch.
Run build.ps1 first.
"""
import argparse, json, shutil, struct, subprocess, tempfile
from pathlib import Path

NAME = "UnhingedGP"
ROOT = Path(__file__).resolve().parent.parent
RESOURCES = ROOT / "PulsarPackCreator" / "Resources"
ROOM_KEY = 0x55474750          # rooms are only joinable with the same key
WIIMMFI_REGION = 5721          # not used offline
ICONS = {"mystery_orb.tpl": "fm_item_feather.tpl", "bubble_shield.tpl": "fm_item_megaTC.tpl"}


def bmg():
    """Menu texts, encoded with the Wiimm tool shipped with Pulsar."""
    text = (RESOURCES / "BMG.txt").read_text(encoding="utf-8-sig")
    text = text.replace("{CC}", "100").replace("{date}", NAME)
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
        subprocess.run([wszst, "create", "files", "--szs", "--dest", "out.szs", "-q"], cwd=temp, check=True)
        shutil.copy(Path(temp) / "out.szs", archive)


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--iso", help="your own copy of the game, only read by Dolphin")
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
    (files / "Binaries" / "Config.pul").write_bytes(config())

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
