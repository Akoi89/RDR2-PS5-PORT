/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * A made-up gamepad_icons dictionary, laid out as the PS4's: our own drawings in a DualShock 4's
 * colours, as BC3 blocks in the console's order. */
#ifndef FAKE_PADS_H
#define FAKE_PADS_H

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FAKE_ICONS = 58, FAKE_SIDE = 64, FAKE_VIRTUAL = 0x20000, FAKE_PIXELS = 0x80000 };

static uint32_t fake_hash(const char *s)
{
    uint32_t h = 0;
    for (; *s; s++)
        h += (uint8_t)*s, h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
static uint32_t fake_place(uint32_t x, uint32_t y, uint32_t across) /* of a block; tile by tile, from the format notes */
{
    static const uint8_t order[8] = {0, 1, 4, 5, 16, 17, 20, 21};
    return (y / 8 * (across / 8) + x / 8) * 64 + order[x % 8] + 2u * order[y % 8];
}

static float fake_line(float x, float y, float ax, float ay, float bx, float by)
{
    const float dx = bx - ax, dy = by - ay;
    float t = ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return hypotf(x - ax - t * dx, y - ay - t * dy);
}
/* what icon n looks like at (x, y), -1..1 */
static void fake_art(int n, float x, float y, uint8_t out[4])
{
    static const uint8_t colours[4][3] = {{124, 178, 232}, {255, 102, 102}, {255, 105, 248}, {64, 226, 160}};
    const uint8_t grey[3] = {200, 200, 200};
    const uint8_t *c = n >= 30 && n < 34 ? colours[n - 30] : grey;
    const float r = hypotf(x, y), w = 0.075f;
    float d = 1, edge = r - 0.94f;
    if (n == 30)
        d = fminf(fake_line(x, y, -0.42f, -0.42f, 0.42f, 0.42f), fake_line(x, y, -0.42f, 0.42f, 0.42f, -0.42f)) - w;
    else if (n == 31)
        d = fabsf(r - 0.48f) - w;
    else if (n == 32)
        d = fabsf(fmaxf(fabsf(x), fabsf(y)) - 0.42f) - w;
    else if (n == 33)
        d = fminf(fminf(fake_line(x, y, 0, -0.5f, 0.5f, 0.38f), fake_line(x, y, -0.5f, 0.38f, 0.5f, 0.38f)), fake_line(x, y, 0, -0.5f, -0.5f, 0.38f)) - w;
    else if (n == 38) /* a DualShock 4's Options: a thin upright pill */
        edge = hypotf(x, fmaxf(fabsf(y) - 0.42f, 0)) - 0.4f, d = fabsf(edge + 0.06f) - 0.05f;
    else if (n == 39)
        edge = fmaxf(fabsf(x) - 0.92f, fabsf(y) - 0.5f), d = fabsf(edge + 0.06f) - 0.05f;
    else
        d = fake_line(x, y, -0.35f, 0, 0.35f, 0.01f * (float)n - 0.3f) - w;
    const float light = fminf(1, fmaxf(0, 0.5f - d * 32)), solid = fminf(1, fmaxf(0, 0.5f - edge * 32));
    for (int k = 0; k < 3; k++)
        out[k] = (uint8_t)(18 + light * (float)(c[k] - 18));
    out[3] = (uint8_t)(solid * 255);
}

static void fake_encode(const uint8_t px[16][4], uint8_t out[16])
{
    int lo = 0, hi = 0;
    uint64_t alpha = 0;
    uint32_t choice = 0;
    uint16_t c[2];
#define BRIGHT(p) ((p)[0] + (p)[1] + (p)[2])
    for (int i = 1; i < 16; i++)
        lo = BRIGHT(px[i]) < BRIGHT(px[lo]) ? i : lo, hi = BRIGHT(px[i]) > BRIGHT(px[hi]) ? i : hi;
    const int a = BRIGHT(px[lo]), b = BRIGHT(px[hi]);
    for (int i = 0; i < 16; i++) {
        const int s = (int)((255 - px[i][3]) * 7 / 255.0 + 0.5), l = b > a ? (int)((BRIGHT(px[i]) - a) * 3.0 / (b - a) + 0.5) : 3;
        alpha |= (uint64_t)(s == 0 ? 0 : s == 7 ? 1 : s + 1) << (3 * i);
        choice |= (uint32_t)(l == 3 ? 0 : l == 0 ? 1 : l == 2 ? 2 : 3) << (2 * i);
    }
    for (int k = 0; k < 2; k++) {
        const uint8_t *p = px[k ? lo : hi];
        c[k] = (uint16_t)(p[0] >> 3 << 11 | p[1] >> 2 << 5 | p[2] >> 3);
    }
    alpha = alpha << 16 | 0xff;
    memcpy(out, &alpha, 8), memcpy(out + 8, c, 4), memcpy(out + 12, &choice, 4);
}
static void fake_decode(const uint8_t in[16], uint8_t px[16][4])
{
    uint64_t alpha;
    uint32_t choice;
    uint16_t c[2];
    memcpy(&alpha, in, 8), memcpy(c, in + 8, 4), memcpy(&choice, in + 12, 4);
    const int a0 = alpha & 255, a1 = alpha >> 8 & 255;
    for (int i = 0; i < 16; i++) {
        const int s = alpha >> (16 + 3 * i) & 7, l = choice >> (2 * i) & 3;
        for (int k = 0; k < 3; k++) {
            const int shift = k == 0 ? 11 : k == 1 ? 5 : 0, top = k == 1 ? 63 : 31;
            const int p = (c[0] >> shift & top) * 255 / top, q = (c[1] >> shift & top) * 255 / top;
            px[i][k] = (uint8_t)(l == 0 ? p : l == 1 ? q : l == 2 ? (2 * p + q) / 3 : (p + 2 * q) / 3);
        }
        px[i][3] = (uint8_t)(s == 0 ? a0 : s == 1 ? a1 : a0 > a1 ? ((8 - s) * a0 + (s - 1) * a1) / 7 : s == 6 ? 0 : s == 7 ? 255 : ((6 - s) * a0 + (s - 1) * a1) / 5);
    }
}

static void fake_paint(uint8_t *to, int n)
{
    for (int by = 0; by < FAKE_SIDE / 4; by++)
        for (int bx = 0; bx < FAKE_SIDE / 4; bx++) {
            uint8_t px[16][4];
            for (int i = 0; i < 16; i++)
                fake_art(n, ((float)(bx * 4 + i % 4) + 0.5f) * 2 / FAKE_SIDE - 1, ((float)(by * 4 + i / 4) + 0.5f) * 2 / FAKE_SIDE - 1, px[i]);
            fake_encode((const uint8_t(*)[4])px, to + 16 * fake_place((uint32_t)bx, (uint32_t)by, FAKE_SIDE / 4));
        }
}
/* The picture as it is now, side x side x 4 bytes. */
static void fake_look(const uint8_t *from, uint8_t *out)
{
    for (int y = 0; y < FAKE_SIDE; y += 4)
        for (int x = 0; x < FAKE_SIDE; x += 4) {
            uint8_t px[16][4];
            fake_decode(from + 16 * fake_place((uint32_t)x / 4, (uint32_t)y / 4, FAKE_SIDE / 4), px);
            for (int i = 0; i < 16; i++)
                memcpy(out + ((y + i / 4) * FAKE_SIDE + x + i % 4) * 4, px[i], 4);
        }
}

/* Puts the dictionary into `virtual_` (FAKE_VIRTUAL bytes), its pictures into `pixels`. Names begin
 * with `prefix`; two others are in it as well, one of them no button. */
static void fake_dictionary(uint8_t *virtual_, uint8_t *pixels, const char *prefix)
{
    enum { ALL = FAKE_ICONS + 2 };
    static char names[ALL][40];
    int order[ALL];
    memset(virtual_, 0, FAKE_VIRTUAL);
    for (int i = 0; i < ALL; i++) {
        uint8_t *t = virtual_ + 0x4000 + 0x90 * i;
        const int icon = i < FAKE_ICONS;
        const uint32_t blocks = icon ? 256 : 1, each = 16;
        const uint16_t side = icon ? FAKE_SIDE : 4;
        const uint64_t name = (uint64_t)(virtual_ + 0x1000 + 40 * i), at = (uint64_t)(pixels + 4096 * i);
        snprintf(names[i], 40, icon ? "%sbutton_%d_img" : i == FAKE_ICONS ? "%sbutton_%d_img" : "mouse_%s%d", prefix, i);
        strcpy((char *)name, names[i]);
        memcpy(t + 8, &blocks, 4), memcpy(t + 12, &each, 4), memcpy(t + 0x18, &side, 2), memcpy(t + 0x1a, &side, 2);
        t[0x1c] = 1, t[0x1f] = 77, t[0x20] = 13, t[0x22] = 1;
        memcpy(t + 0x28, &name, 8), memcpy(t + 0x38, &at, 8);
        if (icon)
            fake_paint(pixels + 4096 * i, i);
        order[i] = i;
    }
    for (int i = 1; i < ALL; i++) /* by hash */
        for (int k = i; k && fake_hash(names[order[k]]) < fake_hash(names[order[k - 1]]); k--) {
            const int t = order[k];
            order[k] = order[k - 1], order[k - 1] = t;
        }
    const uint64_t hashes = (uint64_t)(virtual_ + 0x200), places = (uint64_t)(virtual_ + 0x800);
    const uint16_t count = ALL;
    memcpy(virtual_ + 0x20, &hashes, 8), memcpy(virtual_ + 0x28, &count, 2), memcpy(virtual_ + 0x2a, &count, 2);
    memcpy(virtual_ + 0x30, &places, 8), memcpy(virtual_ + 0x38, &count, 2), memcpy(virtual_ + 0x3a, &count, 2);
    for (int i = 0; i < ALL; i++) {
        const uint32_t h = fake_hash(names[order[i]]);
        const uint64_t t = (uint64_t)(virtual_ + 0x4000 + 0x90 * order[i]);
        memcpy(virtual_ + 0x200 + 4 * i, &h, 4), memcpy(virtual_ + 0x800 + 8 * i, &t, 8);
    }
}

#endif
