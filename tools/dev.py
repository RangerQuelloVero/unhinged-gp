"""Development window for Unhinged GP running in Dolphin (Windows only).

It finds the block of PulsarEngine/Unhinged/Dev/DevMode.hpp in the memory of the running game and writes
orders in it: force an event, move one lap, try the item roulette from any distance, get an item.

    python tools/dev.py                  opens the window
    python tools/dev.py play             starts the game in Dolphin with the mod
    python tools/dev.py status           the same from the command line
    python tools/dev.py event 2          -1 planned, 8 none, otherwise the number shown by status
    python tools/dev.py gap 65           hundredths of a lap, -1 real, -2 first place
    python tools/dev.py lap 1 | -1       move the player one lap forward or back
    python tools/dev.py last             bring everyone to the last lap
    python tools/dev.py item 7           give the player an item
    python tools/dev.py log              only reads: records memory, laps and events in out/logs until Ctrl+C

Online tests, with the code built by "build.ps1 -OnlineTest" in every game of the room:
    python tools/dev.py all event 2      the same order to every running game, Dolphin or WiiCompiled
    python tools/dev.py compare a.log b  compares the UGPLOG lines two games printed, b can be "dolphin"
"""
import ctypes, struct, subprocess, sys, time
from ctypes import wintypes
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOLPHIN = Path.home() / "UGP-PC/Dolphin/Dolphin-x64/Dolphin.exe"
USER = ROOT.parent / "dolphin-user"
PRESET = ROOT / "out" / "unhinged-gp.json"

MAGIC = b"UGP-DEVMODE-v1\0\0"
SIZE = 0x60 + 8 * 16 + 16  # the last 16 bytes are the memory figures
CHUNK = 0x400000  # memory read at once while looking for the block
FORMAT = ">16sIiiIIiIiiiiI7II"  # up to the names of the events, at 0x60
PLANNED, NO_EVENT, REAL_GAP, FIRST_PLACE = -1, 8, -1, -2
SHIFT_LAP, LAST_LAP, GIVE_ITEM = 1, 2, 3
ITEMS = {0: "Guscio verde", 1: "Guscio rosso", 2: "Banana", 3: "Cubo falso", 4: "Fungo", 5: "Triplo fungo",
         6: "Bob-omba", 7: "Guscio blu", 8: "Fulmine", 9: "Stella", 10: "Fungo d'oro", 11: "Megafungo",
         12: "Calamako", 13: "Blocco POW", 14: "Nuvola", 15: "Pallottolo", 16: "3 gusci verdi",
         17: "3 gusci rossi", 18: "3 banane", 21: "Sfera casuale", 22: "Bolla scudo", 23: "Boo", 24: "Guscio banane", 25: "Guscio funghi"}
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


PC_GAMES = ("HNS-Plus.exe", "UnhingedGP.exe")  # WiiCompiled builds


def processes(*names):
    out = subprocess.run(["tasklist", "/fo", "csv", "/nh"], capture_output=True, text=True,
                         creationflags=subprocess.CREATE_NO_WINDOW).stdout
    rows = [line.split('","') for line in out.splitlines()]
    return [int(row[1]) for row in rows if len(row) > 1 and row[0].lstrip('"') in names]


def search(handle, base, size):
    """Addresses of MAGIC in a region, read a piece at a time: copying a whole one can take hundreds of MB."""
    reader = Game(handle, base)
    for start in range(0, size, CHUNK):
        data = reader.read(base + start, min(CHUNK + len(MAGIC) - 1, size - start))  # also a block across two
        at = data.find(MAGIC) if data else -1
        while 0 <= at < CHUNK:
            yield base + start + at
            at = data.find(MAGIC, at + 16)


def blocks(pid):
    """Every copy of the block in one process."""
    handle = kernel32.OpenProcess(0x0400 | 0x0008 | 0x0010 | 0x0020, False, pid)
    if not handle:
        return []
    found, address, region = [], 0, Region()
    while kernel32.VirtualQueryEx(handle, address, ctypes.byref(region), ctypes.sizeof(region)):
        base = region.base or 0
        # the emulated memory is made of large blocks
        if region.state == 0x1000 and not region.protect & 0x101 and 0x1000000 <= region.size <= 0x20000000:
            found += [Game(handle, at) for at in search(handle, base, region.size)]
        address = base + region.size
        if address >= 0x7FFFFFFF0000:
            break
    return found


def live(found):
    """The copy whose frame counter is moving, or else any."""
    if not found:
        return None
    before = [game.state() for game in found]
    time.sleep(0.2)
    for game, old in zip(found, before):
        new = game.state()
        if old and new and new["beat"] != old["beat"]:
            return game
    return found[0]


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
        memory = struct.unpack_from(">4I", data, 0xE0)
        return {"memory": memory, "beat": v[1], "event": v[2], "gap_order": v[3], "number": v[4], "done": v[7], "lap": v[8],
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
    """The first running game."""
    for pid in processes("Dolphin.exe", *PC_GAMES):
        game = live(blocks(pid))
        if game:
            game.pid = pid
            return game
    return None


def find_all():
    games = {pid: live(blocks(pid)) for pid in processes("Dolphin.exe", *PC_GAMES)}
    return {pid: game for pid, game in games.items() if game and game.state()}


def read_log(source):
    """{(seed, kind, time, id, occurrence): position} from a file of game output, or from a running Dolphin."""
    rows = []
    if source == "dolphin":
        for pid in processes("Dolphin.exe"):
            for block in blocks(pid)[:1]:
                address, region = 0, Region()
                while kernel32.VirtualQueryEx(block.handle, address, ctypes.byref(region), ctypes.sizeof(region)):
                    base = region.base or 0
                    if region.state == 0x1000 and not region.protect & 0x101 and 0x1000000 <= region.size <= 0x20000000:
                        data = Game(block.handle, base).read(base, region.size) or b""
                        at = data.find(b"UGP-TESTLOG-1\0\0\0")
                        if at >= 0 and not rows:
                            seed, count = struct.unpack_from(">II", data, at + 16)
                            for i in range(max(0, count - 2048), count):
                                kind, moment, ident, x, y, z = struct.unpack_from(">III3f", data, at + 24 + 24 * (i % 2048))
                                rows.append((seed, kind, moment, ident, int(x), int(y), int(z)))
                    address = base + region.size
                    if address >= 0x7FFFFFFF0000:
                        break
    else:
        for line in Path(source).read_text(errors="replace").splitlines():
            part = line.split("UGPLOG ")[-1].split() if "UGPLOG " in line else []
            if len(part) == 7:
                rows.append(tuple(int(value) for value in part))
    found, seen = {}, {}
    for seed, kind, moment, ident, x, y, z in rows:
        key = (seed, kind, moment, ident)
        seen[key] = seen.get(key, 0) + 1
        found[key + (seen[key],)] = (x, y, z)
    return found


def compare(first, second):
    a, b = read_log(first), read_log(second)
    for kind, name in enumerate(("comets", "item drops", "items lying on the track")):
        keys_a = {k for k in a if k[1] == kind}
        keys_b = {k for k in b if k[1] == kind}
        both = keys_a & keys_b
        if kind == 2:  # the two games list them in different orders: pair each with the nearest of its kind
            gaps = []
            for group in {k[:4] for k in both}:
                left = [a[k] for k in keys_a if k[:4] == group]
                right = [b[k] for k in keys_b if k[:4] == group]
                pairs = sorted((max(abs(x - y) for x, y in zip(p, q)), i, j)
                               for i, p in enumerate(left) for j, q in enumerate(right))
                used_left, used_right = set(), set()
                for gap, i, j in pairs:
                    if i not in used_left and j not in used_right:
                        used_left.add(i)
                        used_right.add(j)
                        gaps.append(gap)
        else:
            gaps = [max(abs(x - y) for x, y in zip(a[k], b[k])) for k in both]
        print(f"{name}: {len(keys_a)} and {len(keys_b)}, {len(gaps)} paired, {sum(g == 0 for g in gaps)} identical, "
              f"{sum(g <= 100 for g in gaps)} within 100 units, largest difference {max(gaps, default=0)}")


def dialogs(pid):
    """Titles and texts of the message boxes a process is showing, such as Dolphin's warnings."""
    user32 = ctypes.WinDLL("user32")
    callback = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    found = []

    def text(window, function=user32.GetWindowTextW):
        buffer = ctypes.create_unicode_buffer(1024)
        function(window, buffer, 1024)
        return buffer.value

    def child(window, _):
        if text(window):
            found.append(text(window))
        return True

    def top(window, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(window, ctypes.byref(owner))
        # message boxes are the windows which have an owner
        if owner.value == pid and user32.IsWindowVisible(window) and user32.GetWindow(window, 4):
            found.append("[" + text(window) + "]")
            user32.EnumChildWindows(window, callback(child), 0)
        return True

    user32.EnumWindows(callback(top), 0)
    return " | ".join(found)


def record():
    """Writes what happens to the running games, to look at after a crash. Never writes into a game."""
    folder = ROOT / "out" / "logs"
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / time.strftime("dev-%Y%m%d-%H%M%S.log")
    print(path, flush=True)
    games, searched = {}, {}
    with path.open("a", encoding="utf-8", buffering=1) as log:
        def line(pid, text):
            log.write(time.strftime("%H:%M:%S ") + f"[{pid}] {text}\n")

        while True:
            now = time.monotonic()
            for pid in processes("Dolphin.exe", *PC_GAMES):
                # looking for the block reads the whole process: not too often
                if pid in games or now - searched.get(pid, -100) < 15:
                    continue
                searched[pid] = now
                game = live(blocks(pid))
                if game:
                    game.pid = pid
                    games[pid] = {"game": game, "handle": kernel32.OpenProcess(0x1000, False, pid),
                                  "last": None, "beat": None, "moved": now, "written": 0.0, "box": ""}
                    line(pid, "collegato al gioco")
            for pid, seen in list(games.items()):
                code = wintypes.DWORD()
                if kernel32.GetExitCodeProcess(seen["handle"], ctypes.byref(code)) and code.value != 259:  # running
                    line(pid, f"il gioco si è chiuso, codice di uscita {code.value:#x}")
                    del games[pid]
                    continue
                shown = dialogs(pid)
                if shown != seen["box"]:
                    seen["box"] = shown
                    line(pid, f"avviso a schermo: {shown}" if shown else "avviso chiuso")
                state, now = seen["game"].state(), time.monotonic()
                if not state:
                    continue
                if state["beat"] != seen["beat"]:
                    if seen["beat"] is not None and now - seen["moved"] > 5:
                        line(pid, f"il gioco riprende dopo {now - seen['moved']:.0f} s fermo")
                    seen["beat"], seen["moved"] = state["beat"], now
                event = state["names"][state["active"]] if 0 <= state["active"] < len(state["names"]) else "nessuno"
                free1, free2, lowest1, lowest2 = state["memory"]
                key = (state["lap"], event, state["event"], free1 // 65536, free2 // 65536)
                if key != seen["last"] or (now - seen["written"] > 10 and now - seen["moved"] < 1):
                    seen["last"], seen["written"] = key, now
                    line(pid, f"giro {state['lap']} pos {state['position']} evento {event} forzato {state['event']}"
                              f" MEM1 {free1 // 1024} KB (min {lowest1 // 1024})"
                              f" MEM2 {free2 // 1024} KB (min {lowest2 // 1024})")
            time.sleep(0.5)


def launch():
    # Dolphin's own log, in dolphin-user/Logs: it keeps the text of its warnings (invalid read, and so on)
    logs = ["Options.WriteToFile", "Logs.MASTER", "Logs.COMMON", "Logs.OSREPORT", "Logs.OSREPORT_HLE", "Logs.PowerPC"]
    settings = [part for name in logs for part in ("-C", f"Logger.{name}=True")]
    for needed in (DOLPHIN, PRESET):
        if not needed.is_file():
            return f"Manca il file {needed}"
    if processes("Dolphin.exe"):
        return "Dolphin è già aperto: chiudilo, così carica la mod aggiornata"
    subprocess.Popen([str(DOLPHIN), "-u", str(USER), *settings, "-e", str(PRESET)])
    return f"Avvio {PRESET.name}…"


def window():
    import tkinter as tk
    from tkinter import ttk

    root = tk.Tk()
    root.title("Unhinged GP - sviluppo")
    root.attributes("-topmost", True)
    root.resizable(False, False)
    current = {"game": None, "pid": None, "names": None, "searched": 0.0, "beat": None, "moved": 0.0}
    status = tk.StringVar(value="In attesa del gioco…")
    chances = tk.StringVar(value="Prendi un cubo per vedere le probabilità")
    memory = tk.StringVar(value="Entra in una gara")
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
    started = tk.StringVar(value=f"Preset: {PRESET.name}")
    ttk.Button(root, text="Avvia il gioco", command=lambda: started.set(launch())).pack(anchor="w", padx=8)
    ttk.Label(root, textvariable=started, padding=(8, 2), wraplength=340).pack(anchor="w")
    ttk.Label(section("Memoria libera del gioco"), textvariable=memory, justify="left").pack(anchor="w")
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
            if state:
                # a game opened again starts with the normal events and the real distance
                if current["pid"] not in (None, game.pid):
                    event.set(PLANNED)
                    gap.set(REAL_GAP)
                current["pid"] = game.pid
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
            free1, free2, lowest1, lowest2 = state["memory"]
            if 0 < lowest1 <= free1:  # zero or nonsense: not measured yet, or a game built without it
                memory.set(f"MEM1: {free1 // 1024:,} KB (minimo della gara {lowest1 // 1024:,})\n"
                           f"MEM2: {free2 // 1024:,} KB (minimo della gara {lowest2 // 1024:,})".replace(",", "."))
            if state["boxes"]:
                chances.set("Ultimo cubo:\n" + "\n".join(
                    f"  {label}: {value / 10:.0f}%" for label, value in zip(LABELS, state["chances"]) if value))
        root.after(250, refresh)

    refresh()
    root.mainloop()


def main():
    if len(sys.argv) == 1:
        return window()
    if sys.argv[1] == "log":
        return record()
    if sys.argv[1] == "play":
        return print(launch())
    if sys.argv[1] == "compare":
        return compare(*sys.argv[2:4])
    everyone = sys.argv[1] == "all"
    words = sys.argv[2:] if everyone else sys.argv[1:]
    name, args = words[0], [int(a) for a in words[1:]]
    games = find_all() if everyone else {0: find()}
    games = {pid: game for pid, game in games.items() if game}
    if not games:
        raise SystemExit("The game is not running")
    for pid, game in games.items():
        order_game(game, name, args)
        if everyone:
            print("game", pid)
            order_game(game, "status", [])


def order_game(game, name, args):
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
