#!/usr/bin/env python3
"""Writes core/functions.h (each script function the core uses, its place in the 1.32 image and its hash) and
core/natives.h (a C function for each, so that the compiler checks every call).

Usage: make_functions.py [offsets.json] [--list NativeList.inc]

offsets.json is what check_eboot.py --out found in your own eboot. Without it only the places in
known-1.32.json are filled in; 0 stands for one that isn't known yet.
--list: Rampagio's src/data/NativeList.inc. Needed when the core starts using another function;
tools/natives.txt then keeps its hash and arguments.
"""
import argparse
import json
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
CORE = HERE.parent / "core"
IMAGE_BASE = 0x400000
LINE = re.compile(r"^([0-9a-f]{16}) (.+?) ([A-Z_][A-Z0-9_]*)\((.*)\)$", re.M)
HEADER = """/* Made by tools/make_functions.py. Names, hashes and arguments: tools/natives.txt. */
"""


def listed(path: Path) -> dict[str, tuple[str, str, str]]:
    """{name: (hash, result, arguments)} of Rampagio's list."""
    rows = re.findall(r'\{ "\w+", "(\w+)", 0x([0-9A-F]+)ull, \d+, "([^"]*)", "([^"]*)", \d+ \}', path.read_text())
    return {n: (f"{int(h, 16):016x}", r, a) for n, h, r, a in rows}


def used() -> list[str]:
    """Every name in capitals that the core calls or asks for."""
    files = [p for p in sorted(CORE.glob("*.[ch]")) if p.name not in ("functions.h", "natives.h")] + [HERE.parent / "src" / "inject.h"]
    text = "\n".join(p.read_text() for p in files)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return sorted(set(re.findall(r"\b([A-Z_][A-Z0-9_]{3,})\(", text)) | set(re.findall(r"\bF_([A-Z_][A-Z0-9_]{3,})\b", text)))


def wrapper(name: str, result: str, arguments: str) -> str:
    params, slots = [], []
    for i, a in enumerate(a.strip() for a in arguments.split(",") if a.strip()):
        kind = a.rsplit(" ", 1)[0].replace(" *", "*").strip()
        if a.rsplit(" ", 1)[-1].startswith("*"):
            kind += "*"
        if kind.endswith("*"):
            params.append(f"{'const char' if kind.startswith('const char') else 'const void'} *a{i}"), slots.append(f"arg_p(a{i})")
        elif kind == "float":
            params.append(f"float a{i}"), slots.append(f"arg_f(a{i})")
        elif kind == "Hash":
            params.append(f"uint32_t a{i}"), slots.append(f"arg_u(a{i})")
        else:
            params.append(f"int a{i}"), slots.append(f"arg_i(a{i})")
    room = max(16, len(slots) + 2)
    call = f"call_n(r, F_{name}, {len(slots)}, (slot[{room}]){{{', '.join(slots) or '{0}'}}})"
    c, value = {"void": ("void", ""), "float": ("float", "r->f"), "Hash": ("uint32_t", "(uint32_t)r->u"),
                "const char*": ("const char *", "r->p"), "Vector3": ("vec3", "(vec3){r[0].f, r[1].f, r[2].f}"),
                }.get(result, ("int", "(int32_t)r->i"))
    body = f"slot r[4]; {call}; " + (f"return {value}; " if value else "")
    return f"NATIVE {c}{'' if c.endswith('*') else ' '}{name}({', '.join(params) or 'void'}) {{ {body}}}"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("offsets", nargs="?", type=Path)
    parser.add_argument("--list", type=Path)
    args = parser.parse_args()
    table = HERE / "natives.txt"
    if args.list:
        every = listed(args.list)
        table.write_text("# The script functions the core uses: hash, result, name, arguments. From the list in\n"
                         "# Evasion3356/Rampagio (MIT), whose names are those of alloc8or/rdr3-nativedb-data.\n"
                         + "".join(f"{every[n][0]} {every[n][1]} {n}({every[n][2]})\n" for n in used() if n in every))
    natives = {n: (h, r, a) for h, r, n, a in LINE.findall(table.read_text())}
    known = {n: int(f["address"], 16) for n, f in json.loads((HERE / "known-1.32.json").read_text())["functions"].items()}
    if args.offsets:
        known |= {n: int(a, 16) for n, a in json.loads(args.offsets.read_text())["natives"].items()}
    (CORE / "functions.h").write_text(HEADER + "".join(
        f"FN({n}, {known[n] - IMAGE_BASE if n in known else 0:#x}, 0x{h})\n" for n, (h, _, _) in natives.items()))
    (CORE / "natives.h").write_text(HEADER + "#ifndef PORT_NATIVES_H\n#define PORT_NATIVES_H\n\n#include \"call.h\"\n\n"
                                    + "\n".join(wrapper(n, r, a) for n, (_, r, a) in natives.items()) + "\n\n#endif\n")
    print(f"{len(natives)} functions, {sum(n in known for n in natives)} with a published place")


if __name__ == "__main__":
    main()
