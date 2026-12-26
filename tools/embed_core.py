#!/usr/bin/env python3
"""Compiles what runs inside the game, core/core.c (the menu, the controller) and core/files.c (the
player's own files and words), and writes both as a C header for the payload: the bytes of their memory, the places
that hold an address in it, and where their hooks and tables are.

Usage: embed_core.py clang ld.lld out.h
"""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

CORE = Path(__file__).resolve().parent.parent / "core"
# Runs on the game's threads: no library, no AVX, whose upper halves the game may not expect to change
FLAGS = ["--target=x86_64-unknown-none-elf", "-std=c11", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
         "-fno-jump-tables", "-fPIE", "-fvisibility=hidden", "-mno-avx", "-Os", "-ffunction-sections", "-fdata-sections",
         "-Wall", "-Wextra", "-Werror"]


def build(clang: str, lld: str, source: str, wanted: list[str]) -> list[str]:
    prefix = source.upper()
    with tempfile.TemporaryDirectory() as tmp:
        obj, elf = Path(tmp) / "core.o", Path(tmp) / "core.elf"
        subprocess.run([clang, *FLAGS, "-c", CORE / f"{source}.c", "-o", obj], check=True)
        keep = [flag for name in wanted for flag in ("-u", name)]
        subprocess.run([lld, "-pie", "--no-dynamic-linker", "-z", "norelro", "-z", "max-page-size=16", "--gc-sections", "--hash-style=sysv",
                        "-T", CORE / "core.ld", "-e", wanted[0], *keep, obj, "-o", elf], check=True)
        data = elf.read_bytes()
    phoff, shoff = struct.unpack_from("<QQ", data, 32)
    phnum, shnum = struct.unpack_from("<H", data, 56)[0], struct.unpack_from("<H", data, 60)[0]
    loads = [p for i in range(phnum) if (p := struct.unpack_from("<IIQQQQQQ", data, phoff + 56 * i))[0] == 1]
    assert len(loads) == 1 and loads[0][3] == 0, "the core is one segment from 0"
    _, _, offset, _, _, filled, size, _ = loads[0]
    image = bytearray(data[offset:offset + filled])
    sections = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + 64 * i) for i in range(shnum)]
    relocs, symbols = [], {}
    for _, kind, _, _, at, length, link, _, _, _ in sections:
        if kind == 4:
            for i in range(at, at + length, 24):
                place, info, addend = struct.unpack_from("<QQq", data, i)
                assert info == 8, f"an address the payload can't fill in: type {info:#x} at {place:#x}"
                struct.pack_into("<Q", image, place, addend)
                relocs.append(place)
        elif kind == 2:
            names = sections[link][4]
            for i in range(at, at + length, 24):
                name, _, _, section, value, _ = struct.unpack_from("<IBBHQQ", data, i)
                if section:
                    symbols[data[names + name:data.index(b"\0", names + name)].decode()] = value
    while image and not image[-1]:
        image.pop()
    lines = [", ".join(f"0x{b:02x}" for b in image[i:i + 24]) for i in range(0, len(image), 24)]
    print(f"{source}: {len(image)} bytes, {size} in memory, {len(relocs)} addresses")
    return [f"#define {prefix}_SIZE {size:#x}u /* in memory */",
            *(f"#define {name.upper()} {symbols[name]:#x}u" for name in wanted),
            f"static const uint32_t {prefix}_ADDRESSES[] = {{{', '.join(hex(r) for r in sorted(relocs))}}};",
            f"static const uint8_t {prefix}_BYTES[] = {{\n    " + ",\n    ".join(lines) + "};"]


def main() -> None:
    clang, lld, out = sys.argv[1:4]
    Path(out).write_text("\n".join([
        "/* Made by tools/embed_core.py from core/core.c and core/files.c. */",
        *build(clang, lld, "core", ["core_hook", "core_table"]),
        *build(clang, lld, "files", ["files_device", "files_object", "files_texts", "files_table"])]) + "\n")


if __name__ == "__main__":
    main()
