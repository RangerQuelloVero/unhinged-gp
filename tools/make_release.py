"""Zips out/pack into out/release, ready to be attached to a GitHub release.

Run build.ps1, tools/make_pack.py, build.ps1 -PC -Out out/pc and tools/make_pc_payload.py first.
"""
import argparse, hashlib, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACK = ROOT / "out" / "pack"
# The code Bozo Wizard builds the WiiCompiled version from.
PC_CODE = ROOT / "out" / "pc" / "Code.pul"
# Its online code, translated with the game: see tools/make_pc_payload.py.
PC_PAYLOAD = ROOT / "out" / "pc" / "payload.RMCPD00.bin"


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("version", help="for example 0.1.0")
    version = args.parse_args().version

    target = ROOT / "out" / "release" / f"UnhingedGP-{version}.zip"
    if not PC_CODE.is_file():
        raise SystemExit(f"{PC_CODE} is missing: run build.ps1 -PC -Out out/pc")
    if not PC_PAYLOAD.is_file():
        raise SystemExit(f"{PC_PAYLOAD} is missing: run tools/make_pc_payload.py")
    target.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(PACK.rglob("*")):
            name = path.relative_to(PACK).as_posix()
            if name.startswith("UnhingedGP/Tracks/"):
                if path.is_file():
                    continue  # courses copied from the user's game: never distributed
            if path.is_file():
                archive.write(path, name)
            elif not any(path.iterdir()) or name == "UnhingedGP/Tracks":
                archive.writestr(name + "/", "")  # folders the patch expects
        archive.write(PC_CODE, "UnhingedGP/Binaries-PC/Code.pul")
        archive.write(PC_PAYLOAD, "UnhingedGP/Binaries-PC/payload.RMCPD00.bin")
        archive.write(ROOT / "docs" / "release" / "LEGGIMI.txt", "LEGGIMI.txt")
        archive.write(ROOT / "LICENSE", "LICENSE.txt")
        archive.write(ROOT / "LICENSE-PULSAR", "LICENSE-PULSAR.txt")
        archive.write(ROOT / "NOTICE.md", "NOTICE.md")
        archive.write(ROOT / "PulsarEngine/Unhinged/Items/MKW-ITEM-EXPANSION-LICENSE", "MKW-ITEM-EXPANSION-LICENSE.txt")
        archive.write(ROOT / "PulsarEngine/Unhinged/Online/WIILINK-WFC-LICENSE", "WIILINK-WFC-LICENSE.txt")
    print(target, target.stat().st_size, "bytes")
    print("SHA-256", hashlib.sha256(target.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
