#!/usr/bin/env python3
"""Checks everything the port knows about the game against your own decrypted 1.32 eboot.bin.

Usage: check_eboot.py eboot.bin [--out offsets.json]

Only reads. --out gets the address of every script function in tools/natives.txt, for make_functions.py.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

from eboot import IMAGE_BASE, Eboot, nid
from make_functions import LINE

ROOT = Path(__file__).resolve().parent.parent
SITES = {"PATCH_CTX": "PATCH_RVA", "RES_SCALE_CTX": "RES_SCALE_RVA", "RES_FAKE_CTX": "RES_FAKE_RVA",
         "RES_SNAP_CTX": "RES_SNAP_RVA", "ORDER_CTX": "ORDER_RVA"}


def patcher_source() -> str:
    return (ROOT / "src" / "rdr2-60fps.c").read_text() + (ROOT / "src" / "order.h").read_text()


def known_sites(source: str) -> list[tuple[str, int, bytes]]:
    """(name, address, the 64 clean bytes from 32 before it), as the patcher has them."""
    out = []
    for array, rva in SITES.items():
        body = re.search(array + r"\[64\] = \{(.*?)\}", source, re.S).group(1)
        address = int(re.search(rf"#define {rva}\s+(0x[0-9a-f]+)", source).group(1), 16) + IMAGE_BASE
        out.append((array, address, bytes(int(b, 16) for b in re.findall(r"0x([0-9a-f]{2})\b", body))))
    return out


SETTINGS_TABLE = (0x7AFC268 + IMAGE_BASE, 0x7AFD160 + IMAGE_BASE)
PLAYER_PED = 0x275f255ed201b937  # GET_PLAYER_PED
TAIL = 0x7548000  # RES_TAIL_RVA
SETTING_TYPE_AT = 16  # bytes from the name
SETTING_TYPES = {"B": {0}, "I": {5, 6}, "F": {7}, "L": {0xE}}


def name_hash(name: str) -> int:
    """Jenkins one-at-a-time, capitals kept: how the game's own data names its fields."""
    h = 0
    for c in name.encode():
        h = (h + c) * 1025 & 0xFFFFFFFF
        h ^= h >> 6
    h = h * 9 & 0xFFFFFFFF
    h ^= h >> 11
    return h * 32769 & 0xFFFFFFFF


def graphics_settings() -> list[tuple[str, int, str]]:
    text = (ROOT / "src" / "gfx_settings.h").read_text()
    return [(n, int(o, 16), t) for n, o, t in re.findall(r"GFX\((\w+),\s+(0x\w+), ([LIBF]),", text)]


def wrong_settings(game: Eboot) -> list[str]:
    """The game lists its graphics settings by name: each of ours has to be there, with our type and
    in the order of our offsets (the advanced ones, below 0x168, are a list of their own)."""
    start, end = SETTINGS_TABLE
    try:
        table = game.read(start, end - start)
    except ValueError:
        return ["the list of settings isn't in this file"]
    words = struct.unpack(f"<{len(table) // 4}I", table)
    bad, at = [], {}
    for name, offset, kind in graphics_settings():
        if words.count(name_hash(name)) != 1:
            bad.append(f"{name} isn't in the game's list")
            continue
        at[offset] = words.index(name_hash(name)) * 4
        if table[at[offset] + SETTING_TYPE_AT] not in SETTING_TYPES[kind]:
            bad.append(f"{name} has type {table[at[offset] + SETTING_TYPE_AT]:#x}")
    for low, high in ((0, 0x168), (0x168, 0x1B0)):
        group = [at[o] for o in sorted(at) if low <= o < high]
        if group != sorted(group):
            bad.append(f"the settings from {low:#x} are in another order")
    return bad


ROOM_TABLE = 0x77E87E0 + IMAGE_BASE  # the functions of the graphics chip's pool (src/room.h)


def room_functions() -> dict[str, int]:
    """The game's own functions that core/room.c calls."""
    text = (ROOT / "core" / "room.ld").read_text()
    return {n: int(a, 16) + IMAGE_BASE for n, a in re.findall(r"^(game_\w+) = (0x[0-9a-f]+);", text, re.M)}


def wrong_memory(game: Eboot) -> list[str]:
    calls = room_functions()
    bad = []
    try:
        table = struct.unpack("<12Q", game.read(ROOM_TABLE, 96))
        for at, name in ((0x20, "game_pool_alloc"), (0x30, "game_pool_free"), (0x58, "game_pool_size")):
            if table[at // 8] + IMAGE_BASE != calls[name]:
                bad.append(f"{name} isn't in the pool's table")
        for name, library in (("game_lock", "scePthreadMutexLock"), ("game_unlock", "scePthreadMutexUnlock")):
            if game.import_at(calls[name]) != nid(library):
                bad.append(f"{name} isn't {library}")
        for name in ("game_main_alloc", "game_main_free", "game_main_fits", "game_main_kind"):
            if game.read(calls[name], 4) != b"\x55\x48\x89\xe5":
                bad.append(f"{name} isn't the start of a function")
    except (ValueError, struct.error) as error:
        bad.append(str(error))
    return bad


def core_functions() -> list[tuple[str, int]]:
    """(name, hash) of every script function the core uses."""
    return [(n, int(h, 16)) for h, _, n, _ in LINE.findall((ROOT / "tools" / "natives.txt").read_text())]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("eboot", type=Path)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    try:
        game = Eboot(args.eboot)
    except ValueError as error:
        sys.exit(f"error: {error}")
    print(f"sha256 {hashlib.sha256(game.data).hexdigest()}")

    wrong = 0
    source = patcher_source()
    for name, address, clean in known_sites(source):
        try:
            there = game.read(address - 32, 64)
        except ValueError:
            there = b""
        prepatched = name == "PATCH_CTX" and there[32:35] == b"\x31\xf6\x90"
        ok = there == clean
        wrong += not ok
        print(f"{'ok   ' if ok else 'WRONG'} {name} at {address:#x}"
              + (": 60 fps is built into this copy, use the plain update" if prepatched else ""))

    bad = wrong_settings(game)
    wrong += len(bad)
    print("\n".join(f"WRONG {b}" for b in bad) or f"ok    {len(graphics_settings())} graphics settings")

    bad = wrong_memory(game)
    wrong += len(bad)
    print("\n".join(f"WRONG {b}" for b in bad) or "ok    the memory for the full 4K picture")

    fps = next(a for n, a, _ in known_sites(source) if n == "PATCH_CTX")
    try:
        called = game.called_import(fps + 3)
    except (ValueError, struct.error):
        called = None
    live = called == nid("sceVideoOutSetFlipRate")
    print(f"the frame rate goes to {'sceVideoOutSetFlipRate: 30/60 can switch while playing' if live else called or 'something that is not an import'}")

    for what, name in (("SUBMIT", "sceGnmSubmitCommandBuffers"), ("SLEEP", "sceKernelUsleep")):
        address = int(re.search(rf"#define ORDER_{what} (0x[0-9a-f]+)", source).group(1), 16) + IMAGE_BASE
        try:
            there = game.import_at(address) == nid(name)
        except (ValueError, struct.error):
            there = False
        wrong += not there
        print(f"{'ok   ' if there else 'WRONG'} the frame order calls {name}")

    natives, twice = game.natives()
    hook = (ROOT / "src" / "inject.h").read_text()
    start = bytes(int(b, 16) for b in re.findall(r"0x([0-9a-f]{2})\b", re.search(r"INJ_START\[32\] = \{(.*?)\}", hook, re.S).group(1)))
    player = natives.get(PLAYER_PED)
    same = len(start) == 32 and player is not None and game.read(player, 32) == start
    begin, code = game.code()
    used = code[TAIL:].strip(b"\0")
    wrong += (not same) + bool(used)
    print(f"{'ok   ' if same else 'WRONG'} the function the menu hooks")
    print(f"{'ok   ' if not used else 'WRONG'} the room after the code is empty")
    print(f"{len(natives)} script functions, {len(twice)} registered twice")
    known = json.loads((ROOT / "tools" / "known-1.32.json").read_text())["functions"]
    off = [n for n, f in known.items() if natives.get(int(f["hash"], 16)) != int(f["address"], 16)]
    wrong += len(off)
    print(f"{'ok   ' if not off else 'WRONG'} {len(known) - len(off)}/{len(known)} functions are where they were published"
          + (f"; not {', '.join(off)}" if off else ""))
    table = {}
    for name, key in core_functions():
        if key not in natives or key in twice:
            print(f"missing {name}")
            wrong += 1
        else:
            table[name] = f"{natives[key]:#x}"
    print(f"{len(table)}/{len(core_functions())} of the menu's functions found")
    if args.out:
        args.out.write_text(json.dumps({"image_base": f"{IMAGE_BASE:#x}", "natives": table}, indent=1) + "\n")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
