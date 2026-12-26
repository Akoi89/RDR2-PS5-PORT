#!/usr/bin/env python3
"""tools/eboot.py and check_eboot.py against a small made-up eboot: no game file is needed."""
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import check_eboot  # noqa: E402
from eboot import IMAGE_BASE, Eboot, nid  # noqa: E402

SOURCE = check_eboot.patcher_source()
SITES = check_eboot.known_sites(SOURCE)
CODE = 0x7549000  # as long as the real one's code, so every site is inside
STUB, SLOT, DATA = 0x6B5DD60, 0x7600000, 0x7600000
SUBMIT, SUBMIT_STUB, SLEEP = 0x1458F0, 0x6B5F090, 0x6B5DBC0  # what the frame order (src/order.h) calls
ROOM = check_eboot.room_functions()
results = []


def check(name, ok, detail=""):
    results.append(bool(ok))
    print(f"  {'PASS' if ok else 'FAIL'}  {name}" + (f"  -- {detail}" if not ok else ""))


def settings_table(spoil=None):
    """the game's list of its settings, 56 bytes each: name, and its type 16 bytes on"""
    start, end = check_eboot.SETTINGS_TABLE
    out = bytearray(end - start)
    rows = check_eboot.graphics_settings()
    if spoil == "order":
        rows[0], rows[1] = (rows[0][0], rows[1][1], rows[0][2]), (rows[1][0], rows[0][1], rows[1][2])
    rows.sort(key=lambda r: (r[1] < 0x168, r[1]))
    for i, (name, _, kind) in enumerate(rows):
        code = min(check_eboot.SETTING_TYPES[kind])
        if spoil == "type" and name == "grassLod":
            code = 5
        if spoil == "name" and name == "treeQuality":
            name = "bushQuality"
        struct.pack_into("<I12xB", out, i * 56, check_eboot.name_hash(name), code)
    return bytes(out)


START = bytes(int(b, 16) for b in check_eboot.re.findall(r"0x([0-9a-f]{2})\b", check_eboot.re.search(
    r"INJ_START\[32\] = \{(.*?)\}", (ROOT / "src" / "inject.h").read_text(), check_eboot.re.S).group(1)))
KNOWN = [(int(f["hash"], 16), int(f["address"], 16) - IMAGE_BASE) for f in
         json.loads((ROOT / "tools" / "known-1.32.json").read_text())["functions"].values()]


def make(path, natives, prepatched=False, flip="sceVideoOutSetFlipRate", spoil=None, signed=False):
    code = bytearray(CODE)
    for name, address, clean in SITES:
        at = address - IMAGE_BASE - 32
        code[at:at + 64] = clean
        if name == "PATCH_CTX" and prepatched:
            code[at + 32:at + 35] = b"\x31\xf6\x90"
    for i, stub in enumerate((STUB, SUBMIT_STUB, SLEEP)):
        code[stub:stub + 6] = b"\xff\x25" + struct.pack("<i", SLOT + 8 * i - (stub + 6))
    for i, name in enumerate(("game_lock", "game_unlock"), 3):
        stub = ROOM[name] - IMAGE_BASE
        code[stub:stub + 6] = b"\xff\x25" + struct.pack("<i", SLOT + 8 * i - (stub + 6))
    for name in ("alloc", "free", "fits", "kind"):
        at = ROOM[f"game_main_{name}"] - IMAGE_BASE
        code[at:at + 4] = b"\x55\x48\x89\xe5" if spoil != "memory" or name != "kind" else b"\xcc" * 4
    pool = bytearray(96)
    for at, name in ((0x20, "alloc"), (0x30, "free"), (0x58, "size")):
        struct.pack_into("<Q", pool, at, ROOM[f"game_pool_{name}"] - IMAGE_BASE)
    if spoil == "pool":
        pool[0x20] ^= 1
    code[SUBMIT:SUBMIT + 5] = b"\xe9" + struct.pack("<i", (SUBMIT_STUB if spoil != "submit" else STUB) - (SUBMIT + 5))
    at = 0x1000
    table = settings_table(spoil)
    table_at = check_eboot.SETTINGS_TABLE[0] - IMAGE_BASE
    for key, handler in natives:
        code[at:at + 17] = (b"\x48\xb9" + struct.pack("<Q", key) + b"\x48\x8d\x15"
                            + struct.pack("<i", handler - (at + 17)))
        at += 32
    player = dict(natives).get(check_eboot.PLAYER_PED)
    if player:
        code[player:player + 32] = START if spoil != "start" else START[:-1] + b"\0"
    if spoil == "tail":
        code[check_eboot.TAIL + 0x900] = 1
    strings, symbols, slots = b"\0", bytes(24), b""
    for i, name in enumerate((flip, "sceGnmSubmitCommandBuffers", "sceKernelUsleep", "scePthreadMutexLock", "scePthreadMutexUnlock")):
        symbols += struct.pack("<I", len(strings)) + bytes(20)
        strings += nid(name).encode() + b"#A#B\0"
        slots += struct.pack("<QQq", SLOT + 8 * i, (i + 1) << 32 | 7, 0)
    lib = strings.ljust(128, b"\0") + symbols
    rela = len(lib)
    lib += slots
    names = len(lib)
    dyn = b"".join(struct.pack("<QQ", *t) for t in (
        (0x61000035, 0), (0x61000039, 128), (0x61000029, rela), (0x6100002D, len(slots))))
    off = 0x4000
    segs = [(1, 5, off, 0, CODE), (1, 6, off + CODE, DATA, 0x100),
            (0x61000000, 4, off + CODE + 0x100, 0, names + len(dyn)),  # the list of what is where is inside it
            (2, 6, off + CODE + 0x100 + len(lib), 0, len(dyn)),
            (1, 6, off + CODE + 0x100 + len(lib) + len(dyn), table_at, len(table)),
            (1, 6, off + CODE + 0x100 + len(lib) + len(dyn) + len(table), check_eboot.ROOM_TABLE - IMAGE_BASE, len(pool))]
    head = bytearray(b"\x7fELF".ljust(0x40, b"\0"))
    struct.pack_into("<Q", head, 0x20, 0x40)
    struct.pack_into("<H", head, 0x38, len(segs))
    for kind, flags, offset, address, size in segs:
        head += struct.pack("<IIQQQQQQ", kind, flags, offset, address, 0, size, size, 16)
    if signed:  # as in a package: a header of its own, and the blocks somewhere else than the ELF says
        blocks = [(i, s) for i, s in enumerate(segs) if s[0] != 2]
        front, body = bytearray(b"\x4f\x15\x3d\x1d".ljust(0x20, b"\0")), b""
        struct.pack_into("<H", front, 0x18, len(blocks))
        parts = {0: bytes(code), 1: bytes(0x100), 2: lib + dyn, 4: table, 5: bytes(pool)}
        first = 0x20 + 32 * len(blocks) + len(head)
        for i, _ in blocks:
            front += struct.pack("<QQQQ", i << 20 | 0x2804, first + len(body), len(parts[i]), len(parts[i]))
            body += parts[i]
        path.write_bytes(bytes(front) + bytes(head) + body)
        return
    path.write_bytes(bytes(head).ljust(off, b"\0") + code + bytes(0x100) + lib + dyn + table + pool)


def run(*args):
    p = subprocess.run([sys.executable, str(ROOT / "tools" / "check_eboot.py"), *map(str, args)],
                       capture_output=True, text=True)
    return p.returncode, p.stdout + p.stderr


def main():
    # published pair, so the hash itself is known to be right
    check("import names", nid("sceKernelLoadStartModule") == "wzvqT4UqKX8", nid("sceKernelLoadStartModule"))
    check("all five sites are read from the patcher", len(SITES) == 5 and all(len(c) == 64 for _, _, c in SITES))
    published = dict(KNOWN)
    wanted = [(n, h) for n, h in check_eboot.core_functions() if h not in published]
    natives = [(key, 0x200000 + 16 * i) for i, (_, key) in enumerate(wanted)] + KNOWN
    check("the menu's functions are listed", len(wanted) > 200 and len(dict(natives)) == len(natives))
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        game, out = tmp / "eboot.bin", tmp / "out.json"

        make(game, natives)
        e = Eboot(game)
        found, twice = e.natives()
        check("every function found at its address",
              found == {k: h + IMAGE_BASE for k, h in natives} and not twice)
        code, text = run(game, "--out", out)
        check("clean game passes", code == 0, text)
        check("graphics settings pass", "ok    39 graphics settings" in text, text)
        check("the memory for the picture passes", "ok    the memory for the full 4K picture" in text, text)
        check("published functions pass", f"{len(KNOWN)}/{len(KNOWN)} functions are where" in text, text)
        make(game, natives, signed=True)
        code, text = run(game)
        check("the same in a package's form", code == 0 and "can switch while playing" in text, text)
        for spoil, says in (("type", "grassLod has type 0x5"), ("name", "treeQuality isn't in"),
                            ("order", "in another order"), ("start", "WRONG the function the menu hooks"),
                            ("tail", "WRONG the room after the code"),
                            ("pool", "game_pool_alloc isn't in the pool's table"),
                            ("memory", "game_main_kind isn't the start of a function"),
                            ("submit", "WRONG the frame order calls sceGnmSubmitCommandBuffers")):
            make(game, natives, spoil=spoil)
            code, bad = run(game)
            check(f"a game with a wrong {spoil} fails", code == 1 and says in bad, bad)
        make(game, natives[:-1])
        code, bad = run(game)
        check("a published function that moved is named", code == 1 and "not SET_ENTITY_COORDS" in bad, bad)
        make(game, natives)
        check("says 30/60 can switch live", "can switch while playing" in text, text)
        table = json.loads(out.read_text())
        check("offsets written", len(table["natives"]) == len(check_eboot.core_functions()) and
              table["natives"][wanted[7][0]] == hex(0x200000 + 16 * 7 + IMAGE_BASE), table)

        make(game, natives[1:] + [(natives[2][0], 0x300000)], prepatched=True, flip="sceVideoOutWaitVblank")
        code, text = run(game)
        check("a changed game fails", code == 1, text)
        check("names the built-in 60 fps", "built into this copy" in text, text)
        check("missing function named", f"missing {wanted[0][0]}\n" in text, text)
        check("a function with two handlers isn't trusted", f"missing {wanted[2][0]}\n" in text, text)
        check("another import isn't taken for the frame rate",
              "can switch" not in text and nid("sceVideoOutWaitVblank") in text, text)
        game.write_bytes(b"\0" * 5000)
        code, text = run(game)
        check("an encrypted file is refused", code != 0 and "decrypted" in text, text)
    print(f"{sum(results)}/{len(results)} checks passed")
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
