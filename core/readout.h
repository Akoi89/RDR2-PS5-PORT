/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * readout.h: the numbers in the corner: how fast the pictures come, and how the console is doing. Which numbers,
 * and how the 1% low is worked out, follow PrefBar (GPL-3.0, Copyright (C) 2026 X1NONs); src/stats.h asks the
 * console's sensors.
 *
 * Part of pages.h. */
#ifndef PORT_READOUT_H
#define PORT_READOUT_H

static void ask_stats(void);

enum { READ_OFF, READ_RATE, READ_PLACE, READ_ALL };
static int g_readout;
static const char *const READOUT_NAMES[] = {"Off", "Frame rate", "Frame rate and place", "Performance"};

/* A picture counts when the TV gets it, not when the game's scripts run. */
enum { PICTURES = 600 };
static struct {
    uint64_t frames, count, us, from_count, from_us; /* the last picture; the one the numbers were last worked out at */
    uint32_t took[PICTURES]; /* us */
    int n, next, from_tv;
    int fps, ms, low; /* fps in tenths, ms in tenths, the slowest hundredth as fps in tenths; 0: not known yet */
} g_rate;

static int slowest(void)
{
    uint32_t top[PICTURES / 100] = {0};
    const int k = g_rate.n >= 200 ? g_rate.n / 100 : 1;
    uint64_t all = 0;
    for (int i = 0; i < g_rate.n; i++) {
        uint32_t v = g_rate.took[i];
        for (int j = 0; j < k; j++)
            if (v > top[j]) {
                const uint32_t less = top[j];
                top[j] = v, v = less;
            }
    }
    for (int j = 0; j < k; j++)
        all += top[j];
    return all ? (int)(((uint64_t)k * 10000000 + all / 2) / all) : 0;
}

/* Once a frame. */
static void rate_step(void)
{
    struct {
        uint64_t count, us, rest[22]; /* pictures shown so far, and when the last one was; the rest isn't needed */
    } tv = {0};
    const uint64_t now = g_game.now;
    const int handle = g_host->flip_status && g_host->screen ? *g_host->screen : 0;
    const int from_tv = handle > 0 && !g_host->flip_status(handle, &tv) && tv.count;
    const uint64_t count = from_tv ? tv.count : ++g_rate.frames, us = from_tv && tv.us && tv.us <= now ? tv.us : now;
    if (from_tv == g_rate.from_tv && count == g_rate.count)
        return;
    /* also after a loading screen or the PS menu: neither says how the game runs */
    if (from_tv != g_rate.from_tv || count < g_rate.count || us < g_rate.us || us - g_rate.us > 1000000) {
        g_rate.from_tv = from_tv, g_rate.n = g_rate.next = 0;
        g_rate.from_count = g_rate.count = count, g_rate.from_us = g_rate.us = us;
        return;
    }
    const uint64_t more = count - g_rate.count;
    for (uint64_t i = 0; i < more && i < 8; i++) {
        g_rate.took[g_rate.next] = (uint32_t)((us - g_rate.us) / more);
        g_rate.next = (g_rate.next + 1) % PICTURES, g_rate.n += g_rate.n < PICTURES;
    }
    g_rate.count = count, g_rate.us = us;
    const uint64_t shown = g_rate.count - g_rate.from_count, took = g_rate.us - g_rate.from_us;
    if (took < 500000)
        return;
    g_rate.fps = (int)((shown * 10000000 + took / 2) / took), g_rate.ms = (int)((took / shown + 50) / 100), g_rate.low = slowest();
    g_rate.from_count = g_rate.count, g_rate.from_us = g_rate.us;
}

/* ---- in the corner the menu isn't in ---- */

static int g_pace;
enum { PACE_30, PACE_60, PACE_FREE };
/* green: as fast as it is meant to be */
static const char *rate_hex(void) { return !g_rate.fps ? PAPER_HEX : g_rate.fps >= (g_pace == PACE_60 ? 590 : 295) ? "9FD08A" : "E8B66B"; }

/* One number of a line, up to `right`; nothing at all when the console doesn't say. */
static int number_at(float right, float middle, int v, int digits, const char *unit)
{
    char s[24];
    if (v <= 0)
        return 0;
    put(put_point(s, s + sizeof(s), v, digits), s + sizeof(s), unit), words(s, right - 110, right, middle, 19, PAPER_HEX, RIGHT);
    return 1;
}
static void draw_all(void)
{
    const host_stats is = g_host->stats;
    const struct {
        const char *name;
        struct {
            int v, digits;
            const char *unit;
        } is[3];
    } lines[] = {{"CPU", {{is.cpu_load, 0, "%"}, {is.cpu_mhz / 10, 2, " GHz"}, {is.cpu_temp, 0, " \302\260C"}}},
                 {"GPU", {{0, 0, 0}, {is.gpu_mhz / 10, 2, " GHz"}, {is.gpu_temp, 0, " \302\260C"}}},
                 {"Fan and power", {{0, 0, 0}, {is.fan, 0, "%"}, {is.watts, 0, " W"}}},
                 {"Picture memory", {{0, 0, 0}, {0, 0, 0}, {is.memory * 100 / 1024, 2, " GB"}}}};
    float middle = 58;
    int n = 0;
    for (int i = 0; i < COUNT(lines); i++)
        n += lines[i].is[0].v > 0 || lines[i].is[1].v > 0 || lines[i].is[2].v > 0;
    g_panel.x = g_look.left ? 1920 - 40 - 340 : 40, g_panel.y = 24;
    box(0, 0, 340, n ? 50 + 26 * (float)n : 44, (colour){9, 7, 7, 170});
    char s[24];
    put(put_point(s, s + sizeof(s), (g_rate.fps + 5) / 10, 0), s + sizeof(s), " fps"), words(s, 14, 130, 22, 26, rate_hex(), LEFT);
    number_at(214, 23, g_rate.ms, 1, " ms");
    if (g_rate.low)
        put(put_int(put(s, s + sizeof(s), "1% low "), s + sizeof(s), (g_rate.low + 5) / 10), s + sizeof(s), ""), words(s, 214, 326, 23, 19, PAPER_HEX, RIGHT);
    for (int i = 0; i < COUNT(lines); i++) {
        int any = 0;
        for (int k = 0; k < 3; k++)
            any |= number_at((float[]){140, 240, 326}[k], middle, lines[i].is[k].v, lines[i].is[k].digits, lines[i].is[k].unit);
        if (any)
            words(lines[i].name, 14, 200, middle, 19, DIM_HEX, LEFT), middle += 26;
    }
}
static void draw_readout(void)
{
    char s[80], *to = s;
    const char *const end = s + sizeof(s);
    if (!g_readout)
        return;
    g_panel.size = 1;
    if (g_readout == READ_ALL) {
        draw_all();
        return;
    }
    to = put_int(to, end, (g_rate.fps + 5) / 10), to = put(to, end, " fps");
    if (g_readout == READ_PLACE) {
        const vec3 at = g_game.at;
        to = put(to, end, "    "), to = put_int(to, end, (int)at.x), to = put(to, end, ", "), to = put_int(to, end, (int)at.y), to = put(to, end, ", ");
        to = put_int(to, end, (int)at.z), to = put(to, end, "    "), to = put_int(to, end, (int)_GET_TEMPERATURE_AT_COORDS(at.x, at.y, at.z)), put(to, end, " \302\260C");
    }
    g_panel.x = g_look.left ? 1920 - 40 - 460 : 40, g_panel.y = 24;
    words(s, 0, 460, 16, 22, rate_hex(), g_look.left ? RIGHT : LEFT);
}

/* Once a frame: counts, and asks the payload for the rest once a second. */
static void readout_step(void)
{
    static uint64_t asked;
    if (!g_readout && !g_host->report)
        return;
    rate_step();
    if ((g_readout == READ_ALL || g_host->report) && g_game.now - asked >= 1000000)
        asked = g_game.now, ask_stats();
}
#endif
