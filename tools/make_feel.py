#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes core/feel_data.h, the feel of each weapon and the vibration recipes, from
OldKrab/rdr2-dualsense's data. Only needed when that data changes:
    python3 -I tools/make_feel.py <clone of rdr2-dualsense> > core/feel_data.h"""
import json
import sys
from pathlib import Path


def joaat(name):
    h = 0
    for c in name.lower().encode():
        h = (h + c) * 1025 & 0xFFFFFFFF
        h ^= h >> 6
    h = h * 9 & 0xFFFFFFFF
    h ^= h >> 11
    return h * 32769 & 0xFFFFFFFF


def merge(a, b):
    out = dict(a)
    for k, v in b.items():
        out[k] = merge(out[k], v) if isinstance(v, dict) and isinstance(out.get(k), dict) else v
    return out


def zones(v):
    v = (list(v or []) + [0] * 10)[:10]
    assert all(0 <= x <= 8 for x in v), v
    return "{" + ", ".join(map(str, v)) + "}"


def layers(recipes, name, delay=0.0, amp=1.0, depth=0):
    """A recipe's layers with the recipes it refers to written out."""
    assert depth < 5, name
    r = recipes[name]
    amp *= r.get("gain", 1)
    for l in r["layers"]:
        if l["type"] == "ref":
            yield from layers(recipes, l["name"], delay + l.get("delay_ms", 0), amp * l.get("amp", 1), depth + 1)
        elif l["type"] == "game":  # made from the game's own sound there: the replacement it names
            for f in r.get("fallback", []):
                yield dict(f, delay_ms=delay + f.get("delay_ms", 0), amp=amp * f.get("amp", 1))
        else:
            yield dict(l, delay_ms=delay + l.get("delay_ms", 0), amp=amp * l.get("amp", 1))


def f(v):
    return f"{float(v):.6g}" + ("f" if "." in f"{float(v):.6g}" else ".0f")


def main():
    root = Path(sys.argv[1]) / "tools" / "trigger_lab" / "data"
    weapons = json.loads((root / "weapons.json").read_text())
    recipes = {k: v for k, v in json.loads((root / "haptics.json").read_text()).items() if k[0] != "_"}
    licence = (Path(sys.argv[1]) / "LICENSE").read_text().strip().splitlines()

    print("/* Written by tools/make_feel.py: change that, not this.\n *\n"
          " * The feel of each weapon and the vibration recipes are OldKrab's, from\n"
          " * https://github.com/OldKrab/rdr2-dualsense (tools/trigger_lab/data):\n *")
    print("\n".join(f" * {l}".rstrip() for l in licence))
    print(" */\n#ifndef PORT_FEEL_DATA_H\n#define PORT_FEEL_DATA_H\n\n#include <stdint.h>\n")

    flat = {n: list(layers(recipes, n)) for n in recipes}
    print("/* sound shapes: a tap (a = Hz, b = cycles), a fading tone (from a to b Hz), noise (between a and b\n"
          " * Hz). Times in ms; pan -1 left .. 1 right */\n"
          "enum { LAYER_CLICK, LAYER_TONE, LAYER_NOISE };\n"
          "typedef struct {\n    uint8_t type;\n    float pan, delay, a, b, attack, decay, amp;\n} haptic_layer;")
    print("static const haptic_layer haptic_layers[] = {")
    first, at = {}, 0
    for name, ls in flat.items():
        first[name] = at
        print(f"    /* {name} */")
        for l in ls:
            t = l["type"]
            a, b, attack, decay = {"click": (l.get("hz", 250), l.get("cycles", 1), 0, 0),
                                   "tone": (l.get("hz", 60), l.get("to_hz", l.get("hz", 60)), l.get("attack_ms", 1),
                                            l.get("decay_ms", 50)),
                                   "noise": (l.get("lo", 60), l.get("hi", 300), l.get("attack_ms", 0.5),
                                             l.get("decay_ms", 30))}[t]
            print(f"    {{LAYER_{t.upper()}, {', '.join(map(f, (l.get('pan', 0), l['delay_ms'], a, b, attack, decay, l['amp'])))}}},")
        at += len(ls)
    print("};\n")
    print(f"#define HAPTIC_MOST_LAYERS {max(map(len, flat.values()))}")
    print("enum {\n    HAPTIC_NONE,")
    for n in flat:
        print(f"    HAPTIC_{n.upper()},")
    print("    HAPTIC_COUNT\n};")
    print("/* takes: how many versions there are, so that no two steps feel the same */\n"
          "static const struct {\n    uint16_t first;\n    uint8_t count, takes;\n} haptic_recipes[HAPTIC_COUNT] = {")
    for n, ls in flat.items():
        print(f"    [HAPTIC_{n.upper()}] = {{{first[n]}, {len(ls)}, {min(8, max(1, recipes[n].get('variants', 1)))}}},")
    print("};\n")

    print("""/* a weapon, by its name's hash. Strengths are 0 (free) .. 8 along the trigger's ten zones */
enum { FEEL_GUN, FEEL_AUTO, FEEL_BOW, FEEL_THROW, FEEL_TENSION };
typedef struct {
    uint32_t hash;
    uint8_t kind;
    uint8_t dead;          /* empty, its trigger does nothing; other guns' hammer falls */
    uint8_t aim[10];       /* L2 */
    uint8_t pull[10];      /* R2 up to the shot */
    uint8_t work[10];      /* R2 to cock it or work its action before the next shot */
    uint8_t kick[8];       /* the shot in R2: strength by strength, 0 ends it */
    uint8_t kick_ms, kick_hz;
    uint8_t slack, tense;  /* bow, lasso, rod: R2 at no strain and at full strain */
    uint8_t shot, action;  /* HAPTIC_* */
    uint16_t action_ms;    /* the action's, this long after the shot */
} feel_gun;""")
    rows = []
    for w in weapons["weapons"]:
        c = merge(weapons["classes"][w["class"]], w.get("tune", {}))
        kind = {"gun": "GUN", "auto": "AUTO", "bow": "BOW", "throw": "THROW", "tension": "TENSION"}.get(c["type"])
        if not kind:  # knives, fists and lanterns leave the triggers alone
            continue
        fire, recoil, action = c.get("fire", {}), c["recoil"], c.get("action", {})
        kick = recoil.get("trigger", {})
        steps = kick.get("steps", [])[:7]
        slack, tense = 0, 0
        if kind == "BOW":
            slack, tense = c["draw"]["rest_strength"], c["draw"]["strength_to"]
        elif kind == "TENSION":
            slack, tense = c["tension"]["base"], min(8, c["tension"]["base"] + c["tension"]["range"])
        name = lambda n: f"HAPTIC_{n.upper()}" if n else "HAPTIC_NONE"
        rows.append((joaat(w["name"]), w["name"], ", ".join((
            f"FEEL_{kind}", str(int(fire.get("empty") == "dead")), zones(c.get("aim_curve")), zones(fire.get("curve")),
            zones(action.get("curve")), "{" + ", ".join(map(str, steps or [0])) + "}", str(kick.get("step_ms", 0)),
            str(kick.get("freq", 0) if steps else 0), str(slack), str(tense), name(recoil.get("haptic")),
            name(action.get("auto")), str(action.get("auto_ms", 0))))))
    rows.sort()
    print("static const feel_gun feel_guns[] = { /* by hash */")
    for h, n, rest in rows:
        print(f"    /* {n} */\n    {{{h:#010x}, {rest}}},")
    print("};\n#define FEEL_GUNS (sizeof(feel_guns) / sizeof(*feel_guns))\n\n#endif")


main()
