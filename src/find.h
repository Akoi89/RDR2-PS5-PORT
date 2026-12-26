/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * find.h: where this copy of the game has its script functions. The game registers each one with
 *     mov rcx, <its hash>; lea rdx, [the function]
 * so the hash leads to it in any copy, European or American. cowboy-menu published that pattern, and
 * Project-Dead reads the running game this way to serve both; no code of either is used here.
 *
 * Part of inject.h, which has FN_PLACE: the places in the European 1.32, and what we expect to find. */
#ifndef PORT_FIND_H
#define PORT_FIND_H

static const uint64_t FN_HASH[F_COUNT] = {
#define FN(name, place, hash) [F_##name] = hash,
#include "../core/functions.h"
#undef FN
};
/* All of 1.32's registrations of ours are in the first stretch. The second is the whole of the code. */
static const uint32_t FIND_IN[2][2] = {{0x1d00000, 0x2500000}, {0, 0x7540000}};
#define FIND_LONG 17u /* bytes of one registration */

/* Brings FN_PLACE in line with the running game. NULL, or why the core can't go in. */
static const char *find_functions(uint32_t pid, uint64_t base) {
    static uint8_t part[0x10000 + FIND_LONG];
    static uint32_t found[F_COUNT];
    static char wrong[64];
    unsigned i, pass, seen = 0, missing = 1, moved = 0;
    memset(found, 0, sizeof(found));
    for (pass = 0; pass < 2 && missing; pass++) {
        uint32_t at;
        for (at = FIND_IN[pass][0]; at < FIND_IN[pass][1]; at += sizeof(part) - FIND_LONG) {
            const uint8_t *p = part, *const end = part + sizeof(part) - FIND_LONG;
            if (proc_read(pid, base + at, part, sizeof(part)))
                continue;
            for (; p < end && (p = memchr(p, 0x48, (size_t)(end - p))); p++) {
                uint64_t hash;
                int32_t far;
                uint32_t place;
                if (p[1] != 0xb9 || p[10] != 0x48 || p[11] != 0x8d || p[12] != 0x15)
                    continue;
                memcpy(&hash, p + 2, 8), memcpy(&far, p + 13, 4);
                place = at + (uint32_t)(p - part) + FIND_LONG + (uint32_t)far;
                seen++;
                for (i = 1; i < F_COUNT; i++) /* some are registered twice: the place we know counts */
                    if (FN_HASH[i] == hash && place < FIND_IN[1][1] && (!found[i] || place == FN_PLACE[i]))
                        found[i] = place;
            }
        }
        if (!seen) { /* it can't be read: what GET_PLAYER_PED begins with still tells another build apart */
            logmsg("WARN", "the game's list of functions can't be read, going by the known places");
            return NULL;
        }
        for (missing = 0, i = 1; i < F_COUNT; i++)
            missing += !found[i];
    }
    if (missing) {
        for (i = 1; i < F_COUNT && found[i]; i++)
            ;
        snprintf(wrong, sizeof(wrong), "this copy lacks %u of the %u functions", missing, F_COUNT - 1);
        logmsg("WARN", "the first function that isn't there: %016llx", (unsigned long long)FN_HASH[i]);
        return wrong;
    }
    for (i = 1; i < F_COUNT; i++)
        if (found[i] != FN_PLACE[i])
            FN_PLACE[i] = found[i], moved++;
    logmsg("OK", "%u script functions found by their hashes, %u at another place than in the European 1.32", F_COUNT - 1, moved);
    return NULL;
}
#endif
