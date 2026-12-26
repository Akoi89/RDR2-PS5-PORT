/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * A made-up gamepad_icons_ps4 dictionary, laid out as the one in the memory of 1.32 on a PS5: 62
 * pictures, BC7 blocks in the console's order. The drawings are our own. */
#ifndef FAKE_PADS_H
#define FAKE_PADS_H

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FAKE_ICONS = 62, FAKE_SIDE = 64, FAKE_VIRTUAL = 0x20000, FAKE_PIXELS = 0x80000 };

static uint32_t fake_hash(const char *s)
{
    uint32_t h = 0;
    for (; *s; s++)
        h += (uint8_t)*s, h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
static uint32_t fake_place(uint32_t x, uint32_t y) /* of a block; tile by tile, from the format notes */
{
    static const uint8_t order[8] = {0, 1, 4, 5, 16, 17, 20, 21};
    return (y / 8 * 2 + x / 8) * 64 + order[x % 8] + 2u * order[y % 8];
}

/* `n` bits of a block, from bit *at on; and the other way round */
static uint32_t fake_take(const uint8_t in[16], int *at, int n)
{
    uint32_t v = 0;
    for (int i = 0; i < n; i++, ++*at)
        v |= (uint32_t)(in[*at / 8] >> (*at % 8) & 1) << i;
    return v;
}
static void fake_give(uint8_t out[16], int *at, uint32_t v, int n)
{
    for (int i = 0; i < n; i++, ++*at)
        out[*at / 8] |= (uint8_t)((v >> i & 1) << (*at % 8));
}
/* BC7, the two modes in here: 6 (the game's, most of the time) and 5 (ours). 0 for another one. */
static int fake_decode(const uint8_t in[16], uint8_t px[16][4])
{
    static const int two[4] = {0, 21, 43, 64}, four[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};
    int c[4][2], at = 0, mode = 0;
    while (mode < 8 && !fake_take(in, &at, 1))
        mode++;
    if (mode != 5 && mode != 6)
        return 0;
    if (mode == 5 && fake_take(in, &at, 2)) /* colours in each other's places */
        return 0;
    for (int k = 0; k < 4; k++)
        for (int e = 0; e < 2; e++)
            c[k][e] = (int)fake_take(in, &at, mode == 5 && k == 3 ? 8 : 7);
    if (mode == 6)
        for (int e = 0; e < 2; e++) {
            const int last = (int)fake_take(in, &at, 1);
            for (int k = 0; k < 4; k++)
                c[k][e] = c[k][e] << 1 | last;
        }
    else
        for (int k = 0; k < 6; k++)
            c[k / 2][k % 2] = c[k / 2][k % 2] << 1 | c[k / 2][k % 2] >> 6;
    for (int part = 0; part < (mode == 5 ? 2 : 1); part++)
        for (int i = 0; i < 16; i++) {
            const int w = mode == 5 ? two[fake_take(in, &at, i ? 2 : 1)] : four[fake_take(in, &at, i ? 4 : 3)];
            for (int k = part * 3; k < (mode == 5 && !part ? 3 : 4); k++)
                px[i][k] = (uint8_t)((c[k][0] * (64 - w) + c[k][1] * w + 32) >> 6);
        }
    return at == 128;
}

/* icon n: a light sign, and through how much of it one sees */
static void fake_paint(uint8_t *to, int n)
{
    for (int by = 0; by < FAKE_SIDE / 4; by++)
        for (int bx = 0; bx < FAKE_SIDE / 4; bx++) {
            uint8_t *const out = to + 16 * fake_place((uint32_t)bx, (uint32_t)by);
            int at = 0;
            memset(out, 0, 16), fake_give(out, &at, 0x40, 7);
            for (int k = 0; k < 8; k++)
                fake_give(out, &at, k % 2 ? 127 : k == 6 ? 0 : 100, 7);
            fake_give(out, &at, 2, 2);
            for (int i = 0; i < 16; i++) {
                const float x = ((float)(bx * 4 + i % 4) + 0.5f) * 2 / FAKE_SIDE - 1, y = ((float)(by * 4 + i / 4) + 0.5f) * 2 / FAKE_SIDE - 1;
                const float edge = n == 38 ? hypotf(x, fmaxf(fabsf(y) - 0.5f, 0)) - 0.35f : n == 39 ? fmaxf(fabsf(x) - 0.92f, fabsf(y) - 0.6f)
                                                                                                    : hypotf(x, y) - 0.5f - 0.007f * (float)n;
                const float solid = fminf(1, fmaxf(0, 0.5f - edge * 32));
                fake_give(out, &at, (uint32_t)(solid * (i ? 15 : 7)), i ? 4 : 3);
            }
        }
}
/* The picture as it is now, side x side x 4 bytes. 0 when a block is none it knows. */
__attribute__((unused)) static int fake_look(const uint8_t *from, uint8_t *out)
{
    int ok = 1;
    for (int y = 0; y < FAKE_SIDE; y += 4)
        for (int x = 0; x < FAKE_SIDE; x += 4) {
            uint8_t px[16][4] = {{0}};
            ok &= fake_decode(from + 16 * fake_place((uint32_t)x / 4, (uint32_t)y / 4), px);
            for (int i = 0; i < 16; i++)
                memcpy(out + ((y + i / 4) * FAKE_SIDE + x + i % 4) * 4, px[i], 4);
        }
    return ok;
}

/* Puts the dictionary into `virtual_` (FAKE_VIRTUAL bytes), its pictures into `pixels`, 4096 bytes each. */
static void fake_dictionary(uint8_t *virtual_, uint8_t *pixels)
{
    static char names[FAKE_ICONS][40];
    int order[FAKE_ICONS];
    memset(virtual_, 0, FAKE_VIRTUAL), memset(pixels, 0, FAKE_PIXELS);
    for (int i = 0; i < FAKE_ICONS; i++) {
        uint8_t *t = virtual_ + 0x4000 + 0x90 * i;
        const int logo = i == 60, star = i == 61, empty = i >= 48 && i < 58;
        const uint32_t blocks = logo ? 1024 : star || empty ? 64 : 256, each = logo ? 0xc001 : 0xc010; /* a byte; what comes behind it is something else */
        const uint16_t side = logo ? 32 : star ? 16 : empty ? 4 : FAKE_SIDE;
        const uint64_t name = (uint64_t)(virtual_ + 0x1000 + 40 * i), at = (uint64_t)(pixels + 4096 * i);
        snprintf(names[i], 40, logo ? "rockstar_logo" : star ? "wanted_star" : "button_%d_img", i);
        strcpy((char *)name, names[i]);
        memcpy(t + 8, &blocks, 4), memcpy(t + 12, &each, 4), memcpy(t + 0x18, &side, 2), memcpy(t + 0x1a, &side, 2);
        t[0x1c] = 1, t[0x1e] = 1, t[0x1f] = logo ? 65 : 98, t[0x20] = 13, t[0x22] = 1;
        memcpy(t + 0x28, &name, 8), memcpy(t + 0x38, &at, 8);
        fake_paint(pixels + 4096 * i, i);
        order[i] = i;
    }
    for (int i = 1; i < FAKE_ICONS; i++) /* by hash */
        for (int k = i; k && fake_hash(names[order[k]]) < fake_hash(names[order[k - 1]]); k--) {
            const int t = order[k];
            order[k] = order[k - 1], order[k - 1] = t;
        }
    const uint64_t hashes = (uint64_t)(virtual_ + 0x230), places = (uint64_t)(virtual_ + 0x40);
    const uint16_t count = FAKE_ICONS;
    memcpy(virtual_ + 0x20, &hashes, 8), memcpy(virtual_ + 0x28, &count, 2), memcpy(virtual_ + 0x2a, &count, 2);
    memcpy(virtual_ + 0x30, &places, 8), memcpy(virtual_ + 0x38, &count, 2), memcpy(virtual_ + 0x3a, &count, 2);
    for (int i = 0; i < FAKE_ICONS; i++) {
        const uint32_t h = fake_hash(names[order[i]]);
        const uint64_t t = (uint64_t)(virtual_ + 0x4000 + 0x90 * order[i]);
        memcpy(virtual_ + 0x230 + 4 * i, &h, 4), memcpy(virtual_ + 0x40 + 8 * i, &t, 8);
    }
}

#endif
