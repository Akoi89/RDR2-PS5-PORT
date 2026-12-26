#!/usr/bin/env python3
"""Unpacks your own decrypted 1.32 eboot.bin for test_files: its memory, the places that hold an address,
and which library function belongs in which place. Usage: real_image.py eboot.bin folder"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
from eboot import (DT_SCE_STRTAB, DT_SCE_SYMTAB, IMAGE_BASE, PT_DYNAMIC, PT_SCE_DYNLIBDATA, Eboot)  # noqa: E402

DT_SCE_RELA, DT_SCE_RELASZ = 0x6100002F, 0x61000031


def main() -> None:
    eboot, out = Eboot(Path(sys.argv[1])), Path(sys.argv[2])
    end = max(h[3] + h[6] for h in eboot.headers if h[0] in (1, 0x61000010))
    image = bytearray(end)
    for start, stop, offset, _ in eboot.segments:
        image[start - IMAGE_BASE:stop - IMAGE_BASE] = eboot.data[offset:offset + stop - start]
    at = {h[0]: eboot._at(i) for i, h in enumerate(eboot.headers)}
    size = {h[0]: h[5] for h in eboot.headers}
    tags = dict(struct.iter_unpack("<QQ", eboot.data[at[PT_DYNAMIC]:][:size[PT_DYNAMIC] // 16 * 16]))
    lib = at[PT_SCE_DYNLIBDATA]
    addresses, imports = [], [(slot - IMAGE_BASE, name) for slot, name in eboot.imports().items()]
    for place, info, addend in struct.iter_unpack("<QQq", eboot.data[lib + tags[DT_SCE_RELA]:][:tags[DT_SCE_RELASZ] // 24 * 24]):
        if info & 0xFFFFFFFF == 8:
            struct.pack_into("<Q", image, place, addend)
            addresses.append(place)
        else:
            name = struct.unpack_from("<I", eboot.data, lib + tags[DT_SCE_SYMTAB] + (info >> 32) * 24)[0]
            text = lib + tags[DT_SCE_STRTAB] + name
            imports.append((place, "=" + eboot.data[text:eboot.data.index(b"\0", text)].decode().split("#")[0]))
    (out / "image").write_bytes(image)
    (out / "addresses").write_bytes(struct.pack(f"<{len(addresses)}I", *addresses))
    (out / "imports").write_text("".join(f"{place:x} {name}\n" for place, name in imports))


if __name__ == "__main__":
    main()
