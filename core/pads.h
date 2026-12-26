/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * pads.h: the game's own pictures of the controller's buttons, made to look like a DualSense's.
 *
 * The game can't write to its pictures itself, so the payload does it (src/pads.h). This only says
 * when they should be ours: not when it's switched off, and never in an online session. */
#ifndef PORT_PADS_H
#define PORT_PADS_H

#include "host.h"

static struct {
    uint64_t again;         /* when to ask next */
    uint32_t number, asked; /* the last question, and the one without an answer yet */
    int was, ever, over;
} g_pads_ask;
static int g_buttons = 1; /* the menu's switch */

static void tell_number(char kind, const char *what, int value);

/* Once a frame. The payload looks through a part of the memory for one question, so this asks until
 * it has found them; then again now and then, because the game may have read them anew. */
static void pads_step(const core_host *h, int ours, uint64_t now)
{
    if (g_pads_ask.over || !(g_pads_ask.ever |= ours))
        return;
    if (g_pads_ask.asked && __atomic_load_n(&h->pads_answer, __ATOMIC_ACQUIRE) == g_pads_ask.asked) {
        g_pads_ask.asked = 0, g_pads_ask.over = h->pads_found == PADS_NONE;
        g_pads_ask.again = h->pads_found == PADS_FOUND ? now + 20000000 : 0;
        if (g_pads_ask.over)
            return;
    }
    if (ours != g_pads_ask.was)
        g_pads_ask.was = ours, g_pads_ask.again = 0;
    if (now < g_pads_ask.again)
        return;
    g_pads_ask.number = (g_pads_ask.number + 1) & 0xffffff;
    g_pads_ask.asked = (g_pads_ask.number + 1) << 1 | (uint32_t)ours; /* never 0 */
    g_pads_ask.again = now + 3000000; /* no answer by then: once more */
    tell_number('B', "", (int)g_pads_ask.asked);
}

#endif
