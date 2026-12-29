"""A virtual controller for testing in Dolphin, without using the keyboard or taking the focus.

Run it and leave it open: it is a DSU (cemuhook) server on 127.0.0.1:26760.
Send it commands with:  python virtual_pad.py send "A" "DOWN" "A:3" "wait:2"
(button:seconds holds the button, wait:seconds pauses)
"""
import socket, struct, sys, time, zlib

DSU = ("127.0.0.1", 26760)
CONTROL = ("127.0.0.1", 26761)
MAC = b"\x02UGPAD"
# name: (bit mask in the two button bytes, offset in the analog button block)
BUTTONS = {"UP": (0x0010, 3), "RIGHT": (0x0020, 2), "DOWN": (0x0040, 1), "LEFT": (0x0080, 0),
           "START": (0x0008, None), "A": (0x4000, 5), "B": (0x2000, 6), "L": (0x0400, 9),
           "SHOT": (0x1000, 7)}  # SHOT: bind it to "Take Screenshot" in Dolphin


def packet(kind, payload):
    body = struct.pack("<I", kind) + payload
    head = struct.pack("<4sHHII", b"DSUS", 1001, len(body), 0, 1)
    crc = zlib.crc32(head + body)
    return head[:8] + struct.pack("<I", crc) + head[12:] + body


def slot_info(slot):
    if slot:
        return struct.pack("<4B6sB", slot, 0, 0, 0, bytes(6), 0)
    return struct.pack("<4B6sB", 0, 2, 2, 1, MAC, 5)


def pad_data(number, held):
    mask = 0
    analog = bytearray(12)  # d-pad (4) then face and shoulder buttons (8)
    for name in held:
        bit, index = BUTTONS[name]
        mask |= bit
        if index is not None:
            analog[index] = 255
    payload = slot_info(0) + struct.pack("<BIBBBB4B", 1, number, mask & 0xFF, mask >> 8, 0, 0,
                                         128, 128, 128, 128)
    payload += bytes(analog) + bytes(12) + struct.pack("<Q6f", time.time_ns() // 1000, *[0.0] * 6)
    return packet(0x100002, payload)


def serve():
    dsu = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    dsu.bind(DSU)
    control = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    control.bind(CONTROL)
    dsu.setblocking(False)
    control.setblocking(False)
    clients, queue, held, until, number = {}, [], [], 0.0, 0
    while True:
        now = time.monotonic()
        try:
            data, address = dsu.recvfrom(1024)
            kind = struct.unpack_from("<I", data, 16)[0]
            if kind == 0x100001:
                count = struct.unpack_from("<i", data, 20)[0]
                for slot in data[24:24 + count]:
                    dsu.sendto(packet(0x100001, slot_info(slot) + b"\0"), address)
            elif kind == 0x100002:
                clients[address] = now
        except (BlockingIOError, ConnectionResetError):
            pass
        try:
            for step in control.recv(4096).decode().split():
                name, _, seconds = step.partition(":")
                if name == "quit":
                    return
                if name == "wait":
                    queue.append(([], float(seconds)))
                elif name.upper() in BUTTONS:  # press, then a pause so two presses stay apart
                    queue += [([name.upper()], float(seconds or 0.15)), ([], 0.35)]
        except BlockingIOError:
            pass
        if now >= until:
            held, length = queue.pop(0) if queue else ([], 0.0)
            if held:
                print("press", held, "to", [a[1] for a, s in clients.items() if now - s < 5], flush=True)
            until = now + length
        number += 1
        for address, seen in list(clients.items()):
            if now - seen < 5:
                dsu.sendto(pad_data(number, held), address)
        time.sleep(0.008)


if __name__ == "__main__":
    if sys.argv[1:2] == ["send"]:
        socket.socket(socket.AF_INET, socket.SOCK_DGRAM).sendto(" ".join(sys.argv[2:]).encode(), CONTROL)
    else:
        serve()
