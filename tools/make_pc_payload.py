"""Makes out/pc/payload.RMCPD00.bin, the online code a WiiCompiled build is compiled with.

A PC program cannot download WiiLink WFC's code while running: it is translated together with the game. The build
package it is made with carries that code for its own server, so this copies it and puts UGP Connection's name in its
place. Both names are as long as each other, so nothing else moves.
WiiLink WFC is AGPL-3.0, see PulsarEngine/Unhinged/Online/WIILINK-WFC-LICENSE.
"""
import argparse, re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "out" / "pc" / "payload.RMCPD00.bin"
CONNECTION = ROOT / "PulsarEngine" / "Unhinged" / "Online" / "UgpServer.cpp"
DOMAIN = rb"[0-9a-f]{8}\.nip\.io"
# The message the player sees. The whole of UGP's greeting does not fit where the package's one is.
GREETING = "Welcome to\nBOZO WFC!".encode("utf-16-be")
OUR_GREETING = "UGP Connection!".encode("utf-16-be")


def server_domain():
    """The name the mod connects to, read from the generated connection file."""
    for array in re.findall(r"static const u8 \w+\[\] = \{(.*?)\};", CONNECTION.read_text()):
        found = re.search(rb"gs\.(" + DOMAIN + rb")\x00", bytes(int(x, 16) for x in array.split(",")))
        if found:
            return found[1]
    raise SystemExit(f"No server name in {CONNECTION}")


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("payload", type=Path,
                      help="the package's build/hns-wfc/payload/binary/payload.RMCPD00.bin")
    data = args.parse_args().payload.read_bytes()
    ours = server_domain()
    theirs = set(re.findall(DOMAIN, data))
    if data[:4] != b"WWFC" or len(theirs) != 1:
        raise SystemExit("Not a WiiLink WFC payload for one server")
    if data.count(GREETING) != 1:
        raise SystemExit("The package's greeting is not the expected one: check the names it shows")
    data = data.replace(GREETING, OUR_GREETING.ljust(len(GREETING), b"\0"))
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_bytes(data.replace(theirs.pop(), ours))
    print(OUTPUT, len(data), "bytes, for", ours.decode())


if __name__ == "__main__":
    main()
