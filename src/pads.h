/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * pads.h: makes the game's pictures of the controller's buttons look like a DualSense's.
 *
 * On a PS4 they are black and white already. Two of them show a DualShock 4: Options, a bare pill, and
 * the touchpad, with dots on it. Those two are drawn anew, in the way of the game's other ones.
 *
 * They are in a texture dictionary, gamepad_icons_ps4, that stays in memory as long as the game runs.
 * Its layout is the one bt-rs/rdr2-ps4-modding describes for the file: from its start, +0x20 the names'
 * hashes, sorted, +0x30 the textures; a texture is 0x90 bytes. Every name has to fit its hash before
 * anything is believed. What was there is kept, and put back when the core says so.
 *
 * Only ever does something when the core asks (core/pads.h): it runs in the game's own thread, so the
 * game can't be closing then.
 *
 * Part of rdr2-60fps.c and test_game.c, which have proc_next, proc_peek, proc_read, inj_put and logmsg. */
#ifndef PORT_PADS_FIND_H
#define PORT_PADS_FIND_H

#define PADS_SLICE 0x800000u /* looked through for one question */
#define PADS_CHUNK 0x10000u
#define PADS_SIDE  64
#define PADS_BYTES (PADS_SIDE * PADS_SIDE) /* BC7: a byte a pixel */

enum { PADS_OPTIONS, PADS_TOUCHPAD, PADS_ALL };
static struct {
    uint64_t root, at;         /* the dictionary, once found; else how far the search is */
    int pass, over;            /* even: the ordinary memory, odd: the kind for the graphics chip; twice each */
    uint64_t pixels[PADS_ALL]; /* where they are; 0 = not of the kind this draws */
    uint64_t kept[PADS_ALL];   /* where `old` is from */
    int said;
} g_pads;
static uint8_t g_pads_old[PADS_ALL][PADS_BYTES], g_pads_ours[PADS_ALL][PADS_BYTES];

/* ---- the two pictures ---- */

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

/* from -1 to 1, a new number every 1.0: the game's pictures look printed by hand */
static float pads_rough(float x, float y)
{
    const int left = (int)(x + 100), top = (int)(y + 100);
    const float u = x + 100 - (float)left, v = y + 100 - (float)top;
    float n[4];
    for (int i = 0; i < 4; i++) {
        uint32_t h = (uint32_t)(left + i % 2) * 0x9e3779b1u ^ (uint32_t)(top + i / 2) * 0x85ebca77u;
        h = (h ^ h >> 15) * 0x2c1b3c6du, h ^= h >> 12;
        n[i] = (float)(h & 0xffff) / 32768.0f - 1;
    }
    return (n[0] * (1 - u) + n[1] * u) * (1 - v) + (n[2] * (1 - u) + n[3] * u) * v;
}

/* its outline; x and y go from -1 to 1 over the picture, y down */
static float pads_edge(int what, float x, float y)
{
    if (what == PADS_OPTIONS)
        return pads_box(x + 0.04f, y + 0.04f, 0.80f, 0.68f, 0.40f);
    return pads_box((x + 0.03f) / (0.94f - 0.10f * y), y + 0.02f, 0.94f, 0.60f, y > 0 ? 0.36f : 0.14f); /* wider at the top */
}

/* How light and how solid the picture is there, 0 to 1. */
static void pads_shape(int what, float x, float y, float *light, float *solid)
{
    const float pixel = 2.0f / PADS_SIDE, rough = 0.014f * pads_rough(x * 7, y * 7) + 0.010f * pads_rough(x * 19, y * 19);
    const float edge = pads_edge(what, x, y) + rough;
    float dark; /* how far from the black in it */
    if (what == PADS_OPTIONS) {
        dark = 1;
        for (int i = -1; i <= 1; i++) {
            const float d = pads_box(x + 0.04f, y + 0.04f - 0.30f * (float)i, 0.44f, 0.075f, 0.03f);
            dark = d < dark ? d : dark;
        }
    } else
        dark = pads_abs(edge + 0.17f) - 0.035f;
    dark -= rough;
    if (pads_rough(x * 13 + 40, y * 13) + 0.25f * pads_rough(x * 31, y * 31) > 0.98f)
        dark = -pixel * 0.1f; /* a speck of the paper */
    float white = 0.5f - edge / pixel, black = 0.5f - dark / pixel, shadow = 0.5f - (pads_edge(what, x - 0.075f, y - 0.085f) + rough) / pixel;
    white = white < 0 ? 0 : white > 1 ? 1 : white, black = black < 0 ? 0 : black > 1 ? 1 : black;
    shadow = shadow < 0 ? 0 : shadow > 1 ? 1 : shadow;
    *solid = white + (1 - white) * shadow;
    *light = *solid > 0.01f ? white * (1 - black) / *solid : white >= shadow;
}

static void pads_bits(uint64_t out[2], uint32_t *at, uint32_t v, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++, ++*at)
        out[*at / 64] |= (uint64_t)(v >> i & 1) << (*at % 64);
}

/* 4x4 pixels of BC7, mode 5: two colours and two alphas, each with 4 steps from one to the other. */
static void pads_block(int what, uint32_t bx, uint32_t by, uint8_t to[16])
{
    uint32_t step[2][16], at = 0;
    uint64_t out[2] = {0, 0};
    for (uint32_t i = 0; i < 16; i++) {
        float light, solid;
        pads_shape(what, ((float)(bx * 4 + i % 4) + 0.5f) * 2 / PADS_SIDE - 1, ((float)(by * 4 + i / 4) + 0.5f) * 2 / PADS_SIDE - 1, &light, &solid);
        step[0][i] = (uint32_t)(light * 3 + 0.5f), step[1][i] = (uint32_t)(solid * 3 + 0.5f);
    }
    /* the first pixel's step has one bit less: it must be 0 or 1, else the two ends change places */
    const int turn[2] = {step[0][0] > 1, step[1][0] > 1};
    pads_bits(out, &at, 0x20, 8); /* mode 5, the colours in their own places */
    for (int i = 0; i < 6; i++)
        pads_bits(out, &at, i % 2 != turn[0] ? 127 : 5, 7);
    for (int i = 0; i < 2; i++)
        pads_bits(out, &at, i != turn[1] ? 255 : 0, 8);
    for (int k = 0; k < 2; k++)
        for (uint32_t i = 0; i < 16; i++)
            pads_bits(out, &at, turn[k] ? 3 - step[k][i] : step[k][i], i ? 2 : 1);
    memcpy(to, out, 16);
}

/* where a block is in a picture of the console's layout: rows of 8x8, in each x and y take turns */
static uint32_t pads_place(uint32_t x, uint32_t y)
{
    uint32_t in = 0;
    for (uint32_t i = 0; i < 3; i++)
        in |= (x >> i & 1) << (2 * i) | (y >> i & 1) << (2 * i + 1);
    return (y / 8 * (PADS_SIDE / 32) + x / 8) * 64 + in;
}

static void pads_draw(void)
{
    static int drawn;
    if (drawn++)
        return;
    for (int what = 0; what < PADS_ALL; what++)
        for (uint32_t y = 0; y < PADS_SIDE / 4; y++)
            for (uint32_t x = 0; x < PADS_SIDE / 4; x++)
                pads_block(what, x, y, g_pads_ours[what] + 16 * pads_place(x, y));
}

/* ---- finding them ---- */

static uint32_t pads_hash(const char *s) {
    uint32_t h = 0;
    for (; *s; s++)
        h += (uint8_t)*s, h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}

static uint64_t pads_get(const uint8_t *p, unsigned n) {
    uint64_t v = 0;
    memcpy(&v, p, n);
    return v;
}

/* Reads the dictionary at `root`: where the two pictures are goes into g_pads. 0 when it isn't one. */
static int pads_read(uint32_t pid, uint64_t root) {
    static uint8_t hashes[1024 * 4], places[1024 * 8];
    uint8_t head[0x40], t[0x90];
    uint64_t found[PADS_ALL] = {0};
    unsigned count, i, seen = 0;
    if (proc_read(pid, root, head, sizeof(head)))
        return 0;
    count = (unsigned)pads_get(head + 0x28, 2);
    if (count < 10 || count > 1024 || pads_get(head + 0x38, 2) != count ||
        proc_read(pid, pads_get(head + 0x20, 8), hashes, count * 4) || proc_read(pid, pads_get(head + 0x30, 8), places, count * 8))
        return 0;
    for (i = 0; i < count; i++) {
        char name[48];
        int what;
        if (proc_read(pid, pads_get(places + i * 8, 8), t, sizeof(t)) ||
            proc_read(pid, pads_get(t + 0x28, 8), (uint8_t *)name, sizeof(name)))
            return 0;
        name[sizeof(name) - 1] = 0;
        if (pads_hash(name) != pads_get(hashes + i * 4, 4))
            return 0;
        what = !strcmp(name, "button_38_img") ? PADS_OPTIONS : !strcmp(name, "button_39_img") ? PADS_TOUCHPAD : -1;
        if (what < 0)
            continue;
        seen++;
        /* 256 blocks of 16 bytes, 64x64, BC7, the console's layout for small pictures, no smaller copies */
        if (pads_get(t + 0x08, 4) == PADS_BYTES / 16 && t[0x0c] == 16 && pads_get(t + 0x18, 2) == PADS_SIDE && pads_get(t + 0x1a, 2) == PADS_SIDE &&
            t[0x1f] >= 97 && t[0x1f] <= 99 && t[0x20] == 13 && t[0x22] == 1)
            found[what] = pads_get(t + 0x38, 8);
        else if (!g_pads.said)
            logmsg("WARN", "%s is of another kind: %ux%u, format %u, mode %u, levels %u", name, (unsigned)pads_get(t + 0x18, 2),
                   (unsigned)pads_get(t + 0x1a, 2), t[0x1f], t[0x20], t[0x22]);
    }
    if (!seen)
        return 0;
    memcpy(g_pads.pixels, found, sizeof(found));
    if (!g_pads.said++)
        logmsg("INFO", "button pictures: %u at 0x%llx, Options at 0x%llx, touchpad at 0x%llx", count, (unsigned long long)root,
               (unsigned long long)found[PADS_OPTIONS], (unsigned long long)found[PADS_TOUCHPAD]);
    return 1;
}

/* The hash at `hit` may be one of a dictionary's: its start is near, and points at the list. */
static uint64_t pads_root(uint32_t pid, uint64_t hit) {
    static uint8_t near_[PADS_CHUNK];
    const uint64_t page = hit & ~0x3fffull, low = page > 0x40000 ? page - 0x40000 : 0;
    uint64_t at;
    for (at = low; at < page + 0x40000; at += sizeof(near_)) {
        unsigned i;
        if (proc_peek(pid, at, near_, sizeof(near_)))
            continue;
        for (i = 0x20; i + 0x20 <= sizeof(near_); i += 16) { /* a start is on 16 bytes, and never in a chunk's last ones */
            const uint64_t list = pads_get(near_ + i, 8), n = pads_get(near_ + i + 8, 2);
            if (list <= hit && hit < list + n * 4 && n <= 1024 && pads_read(pid, at + i - 0x20))
                return at + i - 0x20;
        }
    }
    return 0;
}

/* One question of the core's: goes on looking. Gives PADS_*. */
static uint32_t pads_look(uint32_t pid) {
    static uint32_t chunk[PADS_CHUNK / 4];
    const uint32_t name = pads_hash("button_30_img");
    uint32_t left = PADS_SLICE;
    if (g_pads.root) {
        if (pads_read(pid, g_pads.root))
            return PADS_FOUND;
        logmsg("INFO", "the button pictures are gone from 0x%llx", (unsigned long long)g_pads.root);
        memset(&g_pads, 0, sizeof(g_pads));
    }
    if (g_pads.over)
        return PADS_NONE;
    while (left) {
        uint64_t start, len, done;
        int flags;
        if (!proc_next(pid, g_pads.at, &start, &len, &flags)) {
            g_pads.at = 0;
            if (++g_pads.pass == 4) { /* the game may have moved them behind the search's back the first time */
                g_pads.over = 1;
                logmsg("WARN", "the game's button pictures weren't found: they stay as they are");
                return PADS_NONE;
            }
            return PADS_LOOKING;
        }
        if ((flags & PTWALK_CACHED ? 0 : 1) != (g_pads.pass & 1)) {
            g_pads.at = start + len;
            left -= left < 0x1000 ? left : 0x1000; /* looking up the pages takes time too */
            continue;
        }
        for (done = 0; done < len && left; done += PADS_CHUNK) {
            const uint32_t n = len - done < PADS_CHUNK ? (uint32_t)(len - done) : PADS_CHUNK;
            uint32_t i;
            left -= left < n ? left : n;
            if (proc_peek(pid, start + done, (uint8_t *)chunk, n))
                continue;
            for (i = 0; i < n / 4; i++)
                if (chunk[i] == name && (g_pads.root = pads_root(pid, start + done + i * 4)) != 0)
                    return PADS_FOUND;
        }
        g_pads.at = start + (done < len ? done : len);
    }
    return PADS_LOOKING;
}

/* Makes the two ours, or puts back what was there. 0 when the game's memory doesn't take it. */
static int pads_change(uint32_t pid, int ours) {
    static uint8_t now[PADS_BYTES];
    int i, changed = 0;
    pads_draw();
    for (i = 0; i < PADS_ALL; i++) {
        const uint64_t at = g_pads.pixels[i];
        if (!at || proc_read(pid, at, now, sizeof(now)))
            continue;
        const int is_ours = !memcmp(now, g_pads_ours[i], sizeof(now));
        if (is_ours == ours || (!ours && g_pads.kept[i] != at)) /* never put back over something else */
            continue;
        if (ours)
            memcpy(g_pads_old[i], now, sizeof(now)), g_pads.kept[i] = at;
        if (inj_put(pid, at, ours ? g_pads_ours[i] : g_pads_old[i], sizeof(now))) {
            logmsg("WARN", "the button pictures can't be changed");
            return 0;
        }
        changed++;
    }
    if (changed)
        logmsg("INFO", ours ? "%d button pictures are a DualSense's now" : "%d button pictures are the game's own again", changed);
    return 1;
}

/* "B <n>": answers in the core's table, the number last. */
static void pads_ask(uint32_t pid, uint32_t number) {
    const uint64_t table = g_core_at + CORE_TABLE;
    uint32_t found;
    if (!g_core_at)
        return;
    found = pads_look(pid);
    if (found == PADS_FOUND && !pads_change(pid, number & 1))
        found = PADS_NONE;
    if (inj_put(pid, table + offsetof(core_host, pads_found), &found, 4) || inj_put(pid, table + offsetof(core_host, pads_answer), &number, 4))
        logmsg("WARN", "couldn't answer the core");
}

#endif
