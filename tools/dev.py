"""Development window for Unhinged GP running in Dolphin (Windows only).

It finds the block of PulsarEngine/Unhinged/Dev/DevMode.hpp in the memory of the running game and writes
orders in it: force an event, move one lap, try the item roulette from any distance, get an item.

    python tools/dev.py                  opens the window
    python tools/dev.py status           the same from the command line
    python tools/dev.py event 2          -1 planned, 8 none, otherwise the number shown by status
    python tools/dev.py gap 65           hundredths of a lap, -1 real, -2 first place
    python tools/dev.py lap 1 | -1       move the player one lap forward or back
    python tools/dev.py last             bring everyone to the last lap
    python tools/dev.py item 7           give the player an item
"""
import ctypes, struct, subprocess, sys, time
from ctypes import wintypes
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOLPHIN = Path.home() / "FKW-PC/Dolphin/Dolphin-x64/Dolphin.exe"
USER = ROOT.parent / "dolphin-user"
PRESET = ROOT / "out" / "unhinged-gp.json"

MAGIC = b"UGP-DEVMODE-v1\0\0"
SIZE = 0x60 + 8 * 16
FORMAT = ">16sIiiIIiIiiiiI7II"  # up to the names of the events, at 0x60
PLANNED, NO_EVENT, REAL_GAP, FIRST_PLACE = -1, 8, -1, -2
SHIFT_LAP, LAST_LAP, GIVE_ITEM = 1, 2, 3
ITEMS = {0: "Guscio verde", 1: "Guscio rosso", 2: "Banana", 3: "Cubo falso", 4: "Fungo", 5: "Triplo fungo",
         6: "Bob-omba", 7: "Guscio blu", 8: "Fulmine", 9: "Stella", 10: "Fungo d'oro", 11: "Megafungo",
         12: "Calamako", 13: "Blocco POW", 14: "Nuvola", 15: "Pallottolo", 16: "3 gusci verdi",
         17: "3 gusci rossi", 18: "3 banane", 21: "Sfera casuale", 22: "Bolla scudo"}
LABELS = ["difesa", "attacco leggero", "velocità leggera", "attacco medio", "velocità media",
          "attacco devastante", "velocità devastante"]
GAPS = [(REAL_GAP, "Reale"), (FIRST_PLACE, "Sono 1°"), (0, "0"), (15, "0,15"), (35, "0,35"), (65, "0,65"),
        (100, "1 giro"), (200, "2 giri")]

kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)


class Region(ctypes.Structure):
    _fields_ = [("base", ctypes.c_void_p), ("allocation", ctypes.c_void_p), ("protect0", wintypes.DWORD),
                ("partition", wintypes.WORD), ("size", ctypes.c_size_t), ("state", wintypes.DWORD),
                ("protect", wintypes.DWORD), ("type", wintypes.DWORD)]


kernel32.OpenProcess.restype = wintypes.HANDLE
kernel32.VirtualQueryEx.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t]
kernel32.ReadProcessMemory.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t,
                                       ctypes.c_void_p]
kernel32.WriteProcessMemory.argtypes = kernel32.ReadProcessMemory.argtypes


def dolphins():
    out = subprocess.run(["tasklist", "/fi", "imagename eq Dolphin.exe", "/fo", "csv", "/nh"],
                         capture_output=True, text=True, creationflags=subprocess.CREATE_NO_WINDOW).stdout
    return [int(line.split('","')[1]) for line in out.splitlines() if line.startswith('"Dolphin.exe"')]


class Game:
    """The block of a running game."""

    def __init__(self, handle, address):
        self.handle, self.address = handle, address

    def read(self, address=None, size=SIZE):
        data = ctypes.create_string_buffer(size)
        if not kernel32.ReadProcessMemory(self.handle, address or self.address, data, size, None):
            return None
        return data.raw

    def write(self, offset, data):
        kernel32.WriteProcessMemory(self.handle, self.address + offset, data, len(data), None)

    def state(self):
        data = self.read()
        if data is None or data[:16] != MAGIC:
            return None
        v = struct.unpack_from(FORMAT, data)
        names = [data[0x60 + 16 * i:0x70 + 16 * i].split(b"\0")[0].decode("ascii", "replace")
                 for i in range(min(v[20], 8))]
        return {"beat": v[1], "event": v[2], "gap_order": v[3], "number": v[4], "done": v[7], "lap": v[8],
                "position": v[9], "gap": v[10], "active": v[11], "boxes": v[12], "chances": v[13:20],
                "names": names}

    def force_event(self, index):
        self.write(0x14, struct.pack(">i", index))

    def force_gap(self, gap):
        self.write(0x18, struct.pack(">i", gap))

    def command(self, command, arg=0):
        number = self.state()["number"]
        self.write(0x20, struct.pack(">Ii", command, arg))
        self.write(0x1c, struct.pack(">I", number + 1))  # last, so the game reads a complete order


def find():
    """The game whose frame counter is moving, or else any copy of the block."""
    found = []
    for pid in dolphins():
        handle = kernel32.OpenProcess(0x0400 | 0x0008 | 0x0010 | 0x0020, False, pid)
        if not handle:
            continue
        address, region = 0, Region()
        while kernel32.VirtualQueryEx(handle, address, ctypes.byref(region), ctypes.sizeof(region)):
            base = region.base or 0
            # the emulated memory is made of large mapped blocks
            if region.state == 0x1000 and region.type == 0x40000 and region.size >= 0x1000000:
                data = Game(handle, base).read(base, region.size)
                at = data.find(MAGIC) if data else -1
                while at >= 0:
                    found.append(Game(handle, base + at))
                    at = data.find(MAGIC, at + 16)
            address = base + region.size
        if found:
            break
    if not found:
        return None
    before = [game.state() for game in found]
    time.sleep(0.2)
    for game, old in zip(found, before):
        new = game.state()
        if old and new and new["beat"] != old["beat"]:
            return game
    return found[0]


def launch():
    subprocess.Popen([str(DOLPHIN), "-u", str(USER), "-e", str(PRESET)])


def window():
    import tkinter as tk
    from tkinter import ttk

    root = tk.Tk()
    root.title("Unhinged GP - sviluppo")
    root.attributes("-topmost", True)
    root.resizable(False, False)
    current = {"game": None, "names": None, "searched": 0.0, "beat": None, "moved": 0.0}
    status = tk.StringVar(value="In attesa del gioco…")
    chances = tk.StringVar(value="Prendi un cubo per vedere le probabilità")
    event = tk.IntVar(value=PLANNED)
    gap = tk.IntVar(value=REAL_GAP)

    def order(action):
        if current["game"] and current["game"].state():
            action(current["game"])

    def section(title):
        frame = ttk.LabelFrame(root, text=title, padding=6)
        frame.pack(fill="x", padx=8, pady=3)
        return frame

    ttk.Label(root, textvariable=status, padding=8, font=("Segoe UI", 10, "bold")).pack(anchor="w")
    ttk.Button(root, text="Avvia il gioco", command=launch).pack(anchor="w", padx=8)
    events = section("Evento")

    def event_buttons(names):
        for child in events.winfo_children():
            child.destroy()
        choices = [(PLANNED, "Normale"), (NO_EVENT, "Nessuno")] + list(enumerate(names))
        for i, (value, text) in enumerate(choices):
            ttk.Radiobutton(events, text=text, value=value, variable=event, style="Toolbutton", width=15,
                            command=lambda: order(lambda g: g.force_event(event.get()))
                            ).grid(row=i // 3, column=i % 3, padx=2, pady=2)

    event_buttons([])

    laps = section("Giri")
    for text, action in (("Doppio gli altri (+1 giro)", lambda g: g.command(SHIFT_LAP, 1)),
                         ("Vengo doppiato (-1 giro)", lambda g: g.command(SHIFT_LAP, -1)),
                         ("Porta il 1° all'ultimo giro", lambda g: g.command(LAST_LAP))):
        ttk.Button(laps, text=text, command=lambda a=action: order(a)).pack(fill="x", pady=1)

    roulette = section("Ruota oggetti: fingi un distacco dal 1° (in giri)")
    for i, (value, text) in enumerate(GAPS):
        ttk.Radiobutton(roulette, text=text, value=value, variable=gap, style="Toolbutton", width=11,
                        command=lambda: order(lambda g: g.force_gap(gap.get()))
                        ).grid(row=i // 4, column=i % 4, padx=2, pady=2)
    ttk.Label(roulette, textvariable=chances, justify="left").grid(row=2, column=0, columnspan=4, sticky="w")

    items = section("Dammi un oggetto")
    for i, (item, text) in enumerate(ITEMS.items()):
        ttk.Button(items, text=text, width=14,
                   command=lambda item=item: order(lambda g: g.command(GIVE_ITEM, item))
                   ).grid(row=i // 3, column=i % 3, padx=1, pady=1)

    def refresh():
        now = time.monotonic()
        game = current["game"]
        state = game.state() if game else None
        if state and state["beat"] != current["beat"]:
            current["beat"], current["moved"] = state["beat"], now
        # a block which stopped moving can be the one of a closed game: look again from time to time
        if (not state or now - current["moved"] > 5) and now - current["searched"] > 3:
            current["searched"] = now
            game = current["game"] = find()
            state = game.state() if game else None
            if state:  # the buttons keep what was chosen, also after a restart of the game
                game.force_event(event.get())
                game.force_gap(gap.get())
        if not state:
            status.set("In attesa del gioco…")
        else:
            if state["names"] and state["names"] != current["names"]:
                current["names"] = state["names"]
                event_buttons(state["names"])
            if state["lap"] >= 0:
                active = state["names"][state["active"]] if 0 <= state["active"] < len(state["names"]) else "nessuno"
                status.set(f"Giro {max(state['lap'], 1)} · {state['position']}° · distacco {state['gap'] / 100:.2f} giri"
                           f" · evento: {active}")
            else:
                status.set("Collegato: entra in una gara VS o Gran Premio")
            if state["boxes"]:
                chances.set("Ultimo cubo:\n" + "\n".join(
                    f"  {label}: {value / 10:.0f}%" for label, value in zip(LABELS, state["chances"]) if value))
        root.after(250, refresh)

    refresh()
    root.mainloop()


def main():
    if len(sys.argv) == 1:
        return window()
    name, args = sys.argv[1], [int(a) for a in sys.argv[2:]]
    game = find()
    if not game:
        raise SystemExit("The game is not running")
    if name == "event":
        game.force_event(args[0])
    elif name == "gap":
        game.force_gap(args[0])
    elif name == "lap":
        game.command(SHIFT_LAP, args[0])
    elif name == "last":
        game.command(LAST_LAP)
    elif name == "item":
        game.command(GIVE_ITEM, args[0])
    time.sleep(0.3)
    print(game.state())


if __name__ == "__main__":
    main()
