"""Reads a decrypted RDR2 (PS4) eboot.bin: its bytes by address, its imports and its script functions.

Reading the SELF follows OpenLeonidaMenu's base/tools/eboot.py (MIT, jamesst20). That each script
function is registered with `movabs rcx, hash; lea rdx, handler` was published for 1.00 by PdB333.
"""

from __future__ import annotations

import base64
import hashlib
import re
import struct
from pathlib import Path

IMAGE_BASE = 0x400000
PT_LOAD, PT_DYNAMIC, PT_SCE_DYNLIBDATA, PT_SCE_RELRO = 1, 2, 0x61000000, 0x61000010
DT_SCE_JMPREL, DT_SCE_PLTRELSZ, DT_SCE_STRTAB, DT_SCE_SYMTAB = 0x61000029, 0x6100002D, 0x61000035, 0x61000039
NID_SUFFIX = bytes.fromhex("518D64A635DED8C1E6B039B1C3E55230")


def nid(name: str) -> str:
    """The short name a PS4 library function is imported by."""
    digest = hashlib.sha1(name.encode() + NID_SUFFIX).digest()[:8][::-1]
    return base64.b64encode(digest, altchars=b"+-").decode().rstrip("=")


class Eboot:
    def __init__(self, path: Path):
        self.data = Path(path).read_bytes()
        elf = self.data.find(b"\x7fELF", 0, 0x10000)
        if elf < 0:
            raise ValueError(f"{path}: no ELF header; is it decrypted?")
        table = struct.unpack_from("<Q", self.data, elf + 0x20)[0]
        count = struct.unpack_from("<H", self.data, elf + 0x38)[0]
        self.headers = [struct.unpack_from("<IIQQQQQQ", self.data, elf + table + i * 56) for i in range(count)]
        if elf == 0:
            self.offsets = {i: h[2] for i, h in enumerate(self.headers)}
        else:
            self.offsets = {}
            for i in range(struct.unpack_from("<H", self.data, 0x18)[0]):
                props, offset = struct.unpack_from("<QQ", self.data, 0x20 + i * 32)
                if props & 0x800:
                    self.offsets[(props >> 20) & 0xFFF] = offset
        # (start, end, place in the file, is code)
        self.segments = sorted(
            (h[3] + IMAGE_BASE, h[3] + IMAGE_BASE + h[5], self.offsets[i], bool(h[1] & 1))
            for i, h in enumerate(self.headers)
            if h[0] in (PT_LOAD, PT_SCE_RELRO) and h[5] and i in self.offsets)

    def _at(self, i: int) -> int:
        """Where header i's bytes are in the file. A SELF holds only some of the blocks; the rest lie inside those."""
        if i in self.offsets:
            return self.offsets[i]
        begin, size = self.headers[i][2], self.headers[i][5]
        for k, offset in self.offsets.items():
            if self.headers[k][2] <= begin and begin + size <= self.headers[k][2] + self.headers[k][5]:
                return offset + begin - self.headers[k][2]
        return begin

    def read(self, address: int, size: int) -> bytes:
        for start, end, offset, _ in self.segments:
            if start <= address and address + size <= end:
                return self.data[offset + address - start:offset + address - start + size]
        raise ValueError(f"{address:#x} is not in the file")

    def code(self) -> tuple[int, bytes]:
        for start, end, offset, is_code in self.segments:
            if is_code:
                return start, self.data[offset:offset + end - start]
        raise ValueError("no code segment")

    def natives(self) -> tuple[dict[int, int], list[int]]:
        """hash -> handler, and the hashes that are registered with two different handlers."""
        start, code = self.code()
        found, twice = {}, []
        for m in re.finditer(rb"\x48\xb9(.{8})\x48\x8d\x15(.{4})", code, re.S):
            key = struct.unpack("<Q", m.group(1))[0]
            handler = start + m.end() + struct.unpack("<i", m.group(2))[0]
            if not start <= handler < start + len(code):
                continue
            if found.setdefault(key, handler) != handler:
                twice.append(key)
        # Of two functions whose hashes are neighbours the first is kept in another register:
        # movabs r13, hash ... lea rcx or rdx, handler; inc ebx; mov [r14 + rax * 8 + 0x48], r13
        kept = [(m.start(), m.group(1)) for m in re.finditer(rb"\x49\xbd(.{8})", code, re.S)]
        for m in re.finditer(rb"\x48\x8d[\x0d\x15](.{4})\xff\xc3\x4d\x89\x6c\xc6\x48", code, re.S):
            before = [key for at, key in kept if m.start() - 0x1000 < at < m.start()]
            handler = start + m.start() + 7 + struct.unpack("<i", m.group(1))[0]
            if before and start <= handler < start + len(code):
                found.setdefault(struct.unpack("<Q", before[-1])[0], handler)
        return found, twice

    def imports(self) -> dict[int, str]:
        """import slot -> the short name of the function that goes there."""
        at = {h[0]: self._at(i) for i, h in enumerate(self.headers)}
        size = {h[0]: h[5] for h in self.headers}
        if PT_DYNAMIC not in at or PT_SCE_DYNLIBDATA not in at:
            return {}
        tags = dict(struct.iter_unpack("<QQ", self.data[at[PT_DYNAMIC]:][:size[PT_DYNAMIC] // 16 * 16]))
        lib = at[PT_SCE_DYNLIBDATA]
        slots = {}
        for i in range(tags.get(DT_SCE_PLTRELSZ, 0) // 24):
            slot, info, _ = struct.unpack_from("<QQq", self.data, lib + tags[DT_SCE_JMPREL] + i * 24)
            name = struct.unpack_from("<I", self.data, lib + tags[DT_SCE_SYMTAB] + (info >> 32) * 24)[0]
            text = lib + tags[DT_SCE_STRTAB] + name
            slots[slot + IMAGE_BASE] = self.data[text:self.data.index(b"\0", text)].decode().split("#")[0]
        return slots

    def called_import(self, call: int) -> str | None:
        """The short name of the library function that the `call` at this address reaches."""
        code = self.read(call, 5)
        return self.import_at(call + 5 + struct.unpack("<i", code[1:])[0]) if code[0] == 0xE8 else None

    def import_at(self, stub: int) -> str | None:
        """The same for the address that is called. Some of the game's functions only jump on to one."""
        code = self.read(stub, 5)
        if code[0] == 0xE9:
            stub += 5 + struct.unpack("<i", code[1:])[0]
        jump = self.read(stub, 6)
        if jump[:2] != b"\xff\x25":
            return None
        return self.imports().get(stub + 6 + struct.unpack("<i", jump[2:])[0])
