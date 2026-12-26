/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * pads.h: the game's own pictures of the controller's buttons, made to look like a DualSense's.
 *
 * A DualShock 4 has a blue cross and a red circle, a DualSense has none of these colours. The colours
 * of a block of 4x4 pixels are two numbers in it, so taking them out needs neither the picture's
 * layout nor to know which button it is. Options and the touchpad have another shape on a DualSense:
 * those two are drawn anew.
 *
 * The payload finds the pictures (src/pads.h). What was there is kept, and put back when this is
 * switched off or an online session starts. */
#ifndef PORT_PADS_H
#define PORT_PADS_H

#include "host.h"

#define PADS_ROOM 0x80000u /* what was there: 160 pictures of 64x64 take less */
#define PADS_A_FRAME 4     /* this memory is slow to read */

static struct {
    uint64_t pixels;
    uint32_t sum, at, bytes; /* of ours; of what was there, in g_pads_old */
    uint16_t step, part;     /* a block's size, and how much of it changes */
} g_pads_done[PAD_ICONS];
static uint64_t g_pads_old[PADS_ROOM / 8];
static uint32_t g_pads_used, g_pads_asked, g_pads_next;
static uint64_t g_pads_us;
static int g_buttons = 1; /* the menu's switch */

/* ---- a block's colours ---- */

/* as bright as its brightest colour; `odd`: how far that is from a grey */
static uint32_t pads_bright565(uint32_t c, uint32_t *odd)
{
    const uint32_t r = (c >> 11) * 255 / 31, g = (c >> 5 & 63) * 255 / 63, b = (c & 31) * 255 / 31;
    const uint32_t v = r > g ? r > b ? r : b : g > b ? g : b, low = r < g ? r < b ? r : b : g < b ? g : b;
    *odd = v - low;
    return v;
}
/* `top`: the brightest there is, which becomes white; so a red circle isn't darker than a pink square */
static uint32_t pads_grey565(uint32_t c, uint32_t top)
{
    uint32_t odd, v = pads_bright565(c, &odd) * 247 / top;
    v = ((v > 247 ? 247 : v) * 31 + 127) / 255;
    return v << 11 | (v * 63 + 15) / 31 << 5 | v; /* the green next to it, or it shows */
}

/* The two colours and the 16 choices between them. `three`: in a format where the order of the two
 * says whether the last choice is a colour or nothing at all. */
static uint64_t pads_grey(uint64_t v, int three, uint32_t top)
{
    const uint32_t a = v & 0xffff, b = v >> 16 & 0xffff;
    uint32_t x = pads_grey565(a, top), y = pads_grey565(b, top), choice = (uint32_t)(v >> 32);
    if (three && a > b) {
        if (x == y)
            choice = 0; /* one colour is left */
        else if (x < y) {
            const uint32_t t = x;
            x = y, y = t, choice ^= 0x55555555u;
        }
    } else if (three && x > y) {
        const uint32_t t = x, first = ~(choice | choice >> 1) & 0x55555555u, second = choice & ~(choice >> 1) & 0x55555555u;
        x = y, y = t, choice = (choice & ~(first | second)) | first; /* 0 and 1 change places, 2 and 3 stay */
    }
    return (uint64_t)choice << 32 | y << 16 | x;
}

static int pads_blocks8(int format) { return format >= 70 && format <= 72; }   /* BC1 */
static int pads_blocks16(int format) { return format >= 73 && format <= 78; }  /* BC2, BC3: the colours are the last 8 bytes */
static int pads_plain(int format) { return (format >= 27 && format <= 29) || (format >= 87 && format <= 93); } /* 4 bytes a pixel */

/* ---- two shapes ---- */

static float pads_abs(float v) { return v < 0 ? -v : v; }
static float pads_max(float a, float b) { return a > b ? a : b; }
static float pads_length(float x, float y) /* good to 0.1% */
{
    const float v = x * x + y * y;
    float r = x + y;
    for (int i = 0; i < 5 && r > 0; i++)
        r = (r + v / r) / 2;
    return r;
}

/* how far (x, y) is outside a box with round corners */
static float pads_box(float x, float y, float half_x, float half_y, float corner)
{
    const float dx = pads_abs(x) - half_x + corner, dy = pads_abs(y) - half_y + corner;
    const float ox = pads_max(dx, 0), oy = pads_max(dy, 0), inside = pads_max(dx, dy);
    return (inside < 0 ? inside : 0) + pads_length(ox, oy) - corner;
}

/* How light and how solid the picture is there; both go from -1 to 1 over it, y down. */
static void pads_shape(int what, float x, float y, float pixel, float *light, float *solid)
{
    float edge, lines = 1;
    if (what == PAD_ICON_OPTIONS) {
        edge = pads_box(x, y, 0.92f, 0.70f, 0.42f);
        for (int i = -1; i <= 1; i++) {
            const float d = pads_box(x, y - 0.29f * (float)i, 0.44f, 0.065f, 0.065f);
            lines = d < lines ? d : lines;
        }
    } else { /* wider at the top, with a line where the light bar is */
        edge = pads_box(x / (0.95f - 0.11f * y), y, 0.92f, 0.62f, y > 0 ? 0.34f : 0.16f);
    }
    const float ring = pads_abs(edge + 0.055f) - 0.055f;
    lines = ring < lines ? ring : lines;
    const float a = 0.5f - lines / pixel, b = 0.5f - edge / pixel;
    *light = a < 0 ? 0 : a > 1 ? 1 : a;
    *solid = b < 0 ? 0 : b > 1 ? 1 : b;
}

/* where a block is in a picture of the console's layout: rows of 8x8, in each x and y take turns */
static uint32_t pads_place(uint32_t x, uint32_t y, uint32_t across)
{
    uint32_t in = 0;
    for (uint32_t i = 0; i < 3; i++)
        in |= (x >> i & 1) << (2 * i) | (y >> i & 1) << (2 * i + 1);
    return (y / 8 * ((across + 7) / 8) + x / 8) * 64 + in;
}

static void pads_draw_block(const pad_icon *p, uint32_t bx, uint32_t by, uint64_t out[2])
{
    const float unit = 2.0f / (float)p->wide;
    uint64_t alpha = 0, choice = 0;
    for (uint32_t i = 0; i < 16; i++) {
        float light, solid;
        pads_shape(p->what, ((float)(bx * 4 + i % 4) + 0.5f) * unit - 1, ((float)(by * 4 + i / 4) + 0.5f) * unit - 1, unit, &light, &solid);
        /* solid is 1 of 8 steps from the first number, 255, to the second, 0; dark behind the lines is not quite solid */
        const float a = solid * (light + (1 - light) * 0.86f);
        const uint32_t s = (uint32_t)((1 - a) * 7 + 0.5f), l = (uint32_t)(light * 3 + 0.5f);
        alpha |= (uint64_t)(s == 0 ? 0 : s == 7 ? 1 : s + 1) << (3 * i);
        choice |= (uint64_t)(l == 3 ? 0 : l == 0 ? 1 : l == 2 ? 2 : 3) << (2 * i);
    }
    out[0] = alpha << 16 | 0x00ff;
    out[1] = choice << 32 | 0x18c3u << 16 | 0xf7beu; /* near white, near black */
}

/* ---- one picture ---- */

static uint32_t pads_sum(const volatile uint8_t *at, uint32_t blocks, uint32_t step, uint32_t skip, uint32_t part)
{
    uint64_t h = 0x9e3779b97f4a7c15ull;
    for (uint32_t i = 0; i < blocks; i++)
        for (uint32_t k = 0; k < part; k += 4)
            h = (h ^ *(const volatile uint32_t *)(at + i * step + skip + k)) * 0x100000001b3ull, h ^= h >> 29;
    return (uint32_t)(h ^ h >> 32);
}

/* Makes it ours, or puts back what was there. 0 when it's a kind this doesn't know. */
static int pads_change(const pad_icon *p, int ours)
{
    uint8_t *const at = (uint8_t *)(uintptr_t)p->pixels;
    const uint32_t across = (p->wide + 3u) / 4, down = (p->high + 3u) / 4;
    const int drawn = p->what != PAD_ICON_ANY && pads_blocks16(p->format) && p->format >= 76 && p->mode == 13 && p->levels == 1 &&
                      p->wide == p->high && p->wide >= 32 && p->blocks >= ((across + 7) & ~7u) * ((down + 7) & ~7u);
    const uint32_t step = pads_blocks8(p->format) ? 8 : pads_blocks16(p->format) ? 16 : pads_plain(p->format) ? 4 : 0;
    const uint32_t part = drawn ? 16 : step == 16 ? 8 : step, skip = step - part, bytes = p->blocks * part;
    if (!step)
        return 0;
    int k = -1, spare = -1;
    for (int i = 0; i < PAD_ICONS && k < 0; i++)
        if (g_pads_done[i].pixels == p->pixels)
            k = i;
        else if (!g_pads_done[i].pixels && spare < 0)
            spare = i;
    const int same = k >= 0 && g_pads_done[k].bytes == bytes && g_pads_done[k].step == step && g_pads_done[k].part == part;
    const int is_ours = same && pads_sum(at, p->blocks, step, skip, part) == g_pads_done[k].sum;
    if (is_ours == ours || (!ours && !is_ours)) /* never put back over something else */
        return 1;
    if (!ours) {
        const uint8_t *old = (const uint8_t *)g_pads_old + g_pads_done[k].at;
        for (uint32_t i = 0; i < p->blocks; i++)
            for (uint32_t j = 0; j < part; j += 4)
                *(volatile uint32_t *)(at + i * step + skip + j) = *(const uint32_t *)(old + i * part + j);
        return 1;
    }
    if (!same) { /* else the game read it again: the same room will do */
        if (bytes > PADS_ROOM - g_pads_used || (k < 0 && spare < 0))
            return 0;
        k = k < 0 ? spare : k;
        g_pads_done[k].pixels = p->pixels, g_pads_done[k].at = g_pads_used, g_pads_done[k].bytes = bytes;
        g_pads_done[k].step = (uint16_t)step, g_pads_done[k].part = (uint16_t)part;
        g_pads_used += (bytes + 7) & ~7u;
    }
    uint32_t top = 0; /* only a coloured picture gets lighter: a grey one is as it should be */
    for (uint32_t i = 0; i < p->blocks && part == 8; i++) {
        const uint32_t v = *(const volatile uint32_t *)(at + i * step + skip);
        for (uint32_t j = 0; j < 2; j++) {
            uint32_t odd;
            const uint32_t one = pads_bright565(v >> (16 * j) & 0xffff, &odd);
            top = odd > 60 && one > top ? one : top;
        }
    }
    top = top < 128 ? 247 : top;
    uint8_t *old = (uint8_t *)g_pads_old + g_pads_done[k].at;
    for (uint32_t i = 0; i < p->blocks; i++) {
        if (part == 4) {
            volatile uint32_t *const to = (volatile uint32_t *)(at + i * 4);
            const uint32_t v = *to, a = v & 255, b = v >> 8 & 255, c = v >> 16 & 255, top = a > b ? a > c ? a : c : b > c ? b : c;
            *(uint32_t *)(old + i * 4) = v, *to = (v & 0xff000000u) | top * 0x10101u;
        } else {
            volatile uint64_t *const to = (volatile uint64_t *)(at + i * step + skip);
            for (uint32_t j = 0; j < part / 8; j++)
                ((uint64_t *)(old + i * part))[j] = to[j];
            if (!drawn)
                *to = pads_grey(*to, step == 8, top);
        }
    }
    for (uint32_t y = 0; drawn && y < down; y++)
        for (uint32_t x = 0; x < across; x++) {
            uint64_t block[2];
            volatile uint64_t *const to = (volatile uint64_t *)(at + pads_place(x, y, across) * 16);
            pads_draw_block(p, x, y, block), to[0] = block[0], to[1] = block[1];
        }
    g_pads_done[k].sum = pads_sum(at, p->blocks, step, skip, part);
    return 1;
}

/* Once a frame. Asks the payload where the pictures are, and changes a few of them a frame. Asks
 * again now and then: the game may have read them anew. */
static void tell_number(char kind, const char *what, int value);
static void pads_step(core_host *h, int ours, uint64_t now)
{
    static int was = -1, over, refused, said;
    if (over)
        return;
    if (was < 0 && !ours) /* nothing was ever changed */
        return;
    if (ours != was)
        was = ours, g_pads_us = 0, g_pads_next = 0;
    const uint32_t answer = __atomic_load_n(&h->pads_answer, __ATOMIC_ACQUIRE);
    if (g_pads_next) { /* at it */
        for (int i = 0; i < PADS_A_FRAME && g_pads_next; i++) {
            refused += !pads_change(&h->pads[g_pads_next - 1], ours);
            g_pads_next--;
        }
        if (g_pads_next)
            return;
        if (refused && !said)
            tell_number('L', "button pictures of an unknown kind: ", refused);
        said = refused, over = refused == (int)h->pads_count, refused = 0;
        return;
    }
    if (g_pads_asked && answer == g_pads_asked) {
        g_pads_asked = 0;
        if (h->pads_found == PADS_NONE)
            over = 1;
        else if (h->pads_found == PADS_FOUND)
            g_pads_next = h->pads_count <= PAD_ICONS ? h->pads_count : 0, g_pads_us = now + 20000000;
        else
            g_pads_us = 0; /* still looking: asks again in the next frame */
        return;
    }
    if (now < g_pads_us)
        return;
    static uint32_t number;
    g_pads_asked = ++number ? number : ++number;
    g_pads_us = now + 3000000; /* no answer by then: once more */
    tell_number('B', "", (int)g_pads_asked);
}

#endif
