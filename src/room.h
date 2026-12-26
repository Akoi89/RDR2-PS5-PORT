/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * room.h: puts core/room.c into the game. It makes room for the full 3840x2160 picture, and for the
 * larger targets of the "ultra" graphics.
 *
 * What changes in the game: the code itself, in the empty end of the game's own; the empty end of its
 * data, for what the code remembers; and three entries (take, give back, how large) in the table of
 * functions that only the pool for the graphics chip uses. The code is reached from the settings cave,
 * and until then the three do what the game's own did. */
#ifndef PORT_ROOM_H
#define PORT_ROOM_H
#include "room_image.h"

#define ROOM_TABLE 0x77e87e0u  /* the pool's table of functions */
#define ROOM_POOL 0x91c2c20u   /* the pool: the table's address, +64 bytes used, +72 its size */
#define ROOM_STATE_LEN 0x1a8u
#define ROOM_PIECES 0x128u     /* in there: 8 of {address, pages of 64 KB, in use} */
#define ROOM_MB 0x100000ull
#define ROOM_FULL (512 * ROOM_MB)  /* the full picture needs about 455 MB more than checkerboard */
#define ROOM_LARGER (64 * ROOM_MB) /* larger reflections and light volumes: about 65 */
#define ROOM_SHADOWS (320 * ROOM_MB) /* shadows at 3: 252 for two maps twice as wide and high, and what goes with them */

/* where, the game's own, ours; taking memory comes last, giving it back has to know ours by then */
static const struct { uint32_t at, was, now; } ROOM_ENTRIES[3] = {
    {0x58, 0x537b9d0u, ROOM_SIZE}, {0x30, 0x537b970u, ROOM_FREE}, {0x20, 0x537b8f0u, ROOM_ALLOC}};

_Static_assert(ROOM_CAVE >= 0x7549000u && ROOM_CAVE + ROOM_LEN <= 0x754ae00u, "between the core's ways in and the frame order");
_Static_assert(ROOM_STATE + ROOM_STATE_LEN <= 0x9738000u, "in the last page of the game's data");

static uint64_t room_get64(const uint8_t *p) {
    uint64_t v;
    memcpy(&v, p, 8);
    return v;
}

/* 1: the table has our functions, 0: the game's own, -1: something else or not there */
static int room_in(uint32_t pid, uint64_t base) {
    uint8_t b[8];
    unsigned i, ours = 0;
    for (i = 0; i < 3; i++) {
        uint64_t v;
        if (proc_read(pid, base + ROOM_TABLE + ROOM_ENTRIES[i].at, b, 8))
            return -1;
        v = room_get64(b);
        if (v == base + ROOM_ENTRIES[i].now)
            ours++;
        else if (v != base + ROOM_ENTRIES[i].was)
            return -1;
    }
    return ours == 3 ? 1 : ours ? -1 : 0;
}

/* Puts it in; the caller has checked that the end of the game's code is empty. */
static int room_put(uint32_t pid, uint64_t base, uint64_t bytes, int fake4k, int full) {
    uint8_t state[ROOM_STATE_LEN];
    uint32_t flags[2] = {fake4k != 0, full != 0};
    unsigned i;
    if (room_in(pid, base) != 0 || proc_read(pid, base + ROOM_STATE, state, sizeof(state)) || !all_zero(state, sizeof(state))) {
        logmsg("WARN", "picture memory: the game's own isn't as expected, so the picture stays checkerboard");
        return -1;
    }
    memcpy(state, &bytes, 8);
    memcpy(state + 8, flags, 8);
    if (res_write(pid, base + ROOM_CAVE, ROOM_CODE, ROOM_LEN, "picture memory code") ||
        res_write(pid, base + ROOM_STATE, state, 16, "picture memory size"))
        return -1;
    for (i = 0; i < 3; i++) {
        uint64_t to = base + ROOM_ENTRIES[i].now;
        if (res_write(pid, base + ROOM_TABLE + ROOM_ENTRIES[i].at, (const uint8_t *)&to, 8, "picture memory table")) {
            while (i--) { /* half of it is worse than none */
                to = base + ROOM_ENTRIES[i].was;
                res_write(pid, base + ROOM_TABLE + ROOM_ENTRIES[i].at, (const uint8_t *)&to, 8, "picture memory table");
            }
            return -1;
        }
    }
    logmsg("OK", "picture memory: %u bytes at 0x%llx, up to %u MB of the game's main memory", ROOM_LEN,
           (unsigned long long)(base + ROOM_CAVE), (unsigned)(bytes / ROOM_MB));
    return 0;
}

/* In MB: the memory above, the game's own for its pictures, and the pieces it had to ask for one by one. */
typedef struct {
    unsigned lent, lent_all, own, own_all, extra, pieces;
    uint32_t state; /* 1: the memory above is there */
} room_use;
static int room_look(uint32_t pid, uint64_t base, room_use *u) {
    uint8_t s[ROOM_STATE_LEN], pool[16];
    uint32_t pages, busy;
    unsigned i;
    memset(u, 0, sizeof(*u));
    if (proc_read(pid, base + ROOM_STATE, s, sizeof(s)) || proc_read(pid, base + ROOM_POOL + 64, pool, sizeof(pool)))
        return -1;
    memcpy(&u->state, s + 16, 4);
    for (i = ROOM_PIECES; i < ROOM_STATE_LEN; i += 16) {
        memcpy(&pages, s + i + 8, 4), memcpy(&busy, s + i + 12, 4);
        if (busy)
            u->pieces++, u->extra += pages / 16;
    }
    if (u->state == 1)
        u->lent = (unsigned)(room_get64(s + 0x70) / ROOM_MB), u->lent_all = (unsigned)(room_get64(s + 0x78) / ROOM_MB);
    u->own = (unsigned)(room_get64(pool) / ROOM_MB), u->own_all = (unsigned)(room_get64(pool + 8) / ROOM_MB);
    return 0;
}
/* What became of it, for the log. */
static void room_report(uint32_t pid, uint64_t base) {
    room_use u;
    if (room_look(pid, base, &u))
        return;
    if (u.state == 1)
        logmsg("OK", "picture memory: %u of %u MB used, %u of the game's own %u MB, and %u MB in %u pieces", u.lent, u.lent_all, u.own,
               u.own_all, u.extra, u.pieces);
    else
        logmsg("WARN", "picture memory: %s", u.state ? "the game's main memory had no room, so the picture is checkerboard"
                                                   : "not needed, the TV doesn't get a 4K picture");
}

#endif
