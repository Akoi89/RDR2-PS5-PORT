/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * host.h: what the payload (src/inject.h) hands to the core, the part that runs inside the game. */
#ifndef PORT_HOST_H
#define PORT_HOST_H

#include <stdint.h>

enum {
    F_NONE,
#define FN(name, place, hash) F_##name,
#include "functions.h"
#undef FN
    F_COUNT
};

#define KEPT 1200
#define HOST_MAGIC 0x32524452u /* "RDR2" */

/* One of the game's pictures of a button, as the payload found it (src/pads.h). */
enum { PAD_ICON_ANY, PAD_ICON_OPTIONS, PAD_ICON_TOUCHPAD };
#define PAD_ICONS 160
typedef struct {
    uint64_t pixels;
    uint32_t blocks; /* 4x4 pixels each, or one pixel in the formats without blocks */
    uint16_t wide, high;
    uint8_t format, mode, levels, what; /* DXGI's number, the console's tile mode, mip levels, PAD_ICON_* */
} pad_icon;
/* What the payload says to a "B" packet. */
enum { PADS_LOOKING, PADS_FOUND, PADS_NONE };

/* All addresses are the game's own. 0 = this console or game doesn't have it. */
typedef struct {
    uint32_t magic, port; /* the payload listens on 127.0.0.1:port, UDP */
    uint64_t fn[F_COUNT]; /* the game's script functions */
    void (*original)(void *ctx); /* GET_PLAYER_PED without our hook */
    uint64_t (*time_us)(void);
    int (*user)(int *id);
    int (*pad_handle)(int user, int type, int index);
    int (*pad_read)(int handle, void *data);
    int (*pad_trigger)(int handle, const void *effect);
    int (*pad_light)(int handle, const void *colour);
    int (*socket)(int, int, int);
    int64_t (*sendto)(int, const void *, uint64_t, int, const void *, uint32_t);
    int (*flip_rate)(int handle, int rate); /* 0: every picture of the screen, 1: every second one */
    const int32_t *screen; /* the game's handle for it */
    const uint32_t *wide;  /* the finished picture's width: text is measured in its pixels */
    const uint64_t *script;                 /* the script that runs now */
    const struct effects_of *const *effects; /* which script may load which particle effects; their number comes behind it */
    uint64_t numbers, numbers_here; /* the story's own numbers: 64 blocks, and which of them are there */
    int32_t triggers, light, menu, buttons, fps; /* from settings.ini: 0..100, then 0/1, then 30 or 60 */
    int32_t bullets; /* 1: scripts can fire shots out of nowhere */
    int32_t report; /* 1: what is chosen, and how the game runs, go into the log */
    char options[KEPT], favourites[KEPT], places[KEPT]; /* what the menu kept, in its own words */
    /* the payload's answer: the icons, then what it found, then the number of the question */
    pad_icon pads[PAD_ICONS];
    uint32_t pads_count, pads_found, pads_answer;
} core_host;

/* The core's messages, one a packet: a letter, a space, text.
 *   B <n>: look for the button pictures, once; the answer goes into the table above
 *   L <line for the log>      S <key>=<value for settings.ini>, up to KEPT long */

#endif
