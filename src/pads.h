/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * pads.h: finds the game's pictures of the controller's buttons, for core/pads.h to change.
 *
 * They are in a texture dictionary, gamepad_icons, that stays in memory as long as the game runs. Its
 * layout is the one bt-rs/rdr2-ps4-modding describes for the file: from its start, +0x20 the names'
 * hashes, sorted, +0x30 the textures; a texture is 0x90 bytes. That the game keeps it like that in
 * memory is a guess, so every name has to fit its hash before anything is believed.
 *
 * Only ever looks when the core asks, once a question: the core runs in the game's own thread, so
 * the game can't be closing then.
 *
 * Part of rdr2-60fps.c and test_game.c, which have proc_next, proc_peek, proc_read and logmsg. */
#ifndef PORT_PADS_FIND_H
#define PORT_PADS_FIND_H

#define PADS_SLICE 0x800000u /* looked through for one question */
#define PADS_CHUNK 0x10000u

static struct {
    uint64_t root, at; /* the dictionary, once found; else how far the search is */
    int pass, over;    /* even: the ordinary memory, odd: the kind for the graphics chip; twice each */
    uint32_t said;     /* icons in the last line in the log */
} g_pads;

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

/* "button_38_img" or "ps4_button_38_img": 38, else -1 */
static int pads_number(const char *name) {
    int n = 0, digits = 0;
    if (!strncmp(name, "ps4_", 4))
        name += 4;
    if (strncmp(name, "button_", 7))
        return -1;
    for (name += 7; *name >= '0' && *name <= '9' && digits < 3; name++, digits++)
        n = n * 10 + *name - '0';
    return digits && !strcmp(name, "_img") ? n : -1;
}

/* the whole range can be written by the game itself */
static int pads_writable(uint32_t pid, uint64_t at, uint64_t len) {
    uint64_t start, n;
    int flags;
    while (len) {
        if (!proc_next(pid, at, &start, &n, &flags) || start != at || !(flags & PTWALK_WRITABLE))
            return 0;
        if (n >= len)
            return 1;
        at += n, len -= n;
    }
    return 1;
}

/* Reads the dictionary at `root`. Gives how many icons went into `out`, or -1 when it isn't one. */
static int pads_read(uint32_t pid, uint64_t root, pad_icon out[PAD_ICONS]) {
    static uint8_t hashes[1024 * 4], places[1024 * 8];
    uint8_t head[0x40], t[0x90];
    unsigned count, i, icons = 0, others = 0, closed = 0;
    if (proc_read(pid, root, head, sizeof(head)))
        return -1;
    count = (unsigned)pads_get(head + 0x28, 2);
    if (count < 10 || count > 1024 || pads_get(head + 0x38, 2) != count ||
        proc_read(pid, pads_get(head + 0x20, 8), hashes, count * 4) || proc_read(pid, pads_get(head + 0x30, 8), places, count * 8))
        return -1;
    for (i = 0; i < count; i++) {
        char name[48];
        pad_icon p = {0};
        int number;
        if (proc_read(pid, pads_get(places + i * 8, 8), t, sizeof(t)) ||
            proc_read(pid, pads_get(t + 0x28, 8), (uint8_t *)name, sizeof(name)))
            return -1;
        name[sizeof(name) - 1] = 0;
        if (pads_hash(name) != pads_get(hashes + i * 4, 4))
            return -1;
        number = pads_number(name);
        if (number < 0) {
            others++;
            continue;
        }
        const uint32_t each = (uint32_t)pads_get(t + 0x0c, 4);
        p.blocks = (uint32_t)pads_get(t + 0x08, 4), p.pixels = pads_get(t + 0x38, 8);
        p.wide = (uint16_t)pads_get(t + 0x18, 2), p.high = (uint16_t)pads_get(t + 0x1a, 2);
        p.format = t[0x1f], p.mode = t[0x20], p.levels = t[0x22];
        p.what = number == 38 ? PAD_ICON_OPTIONS : number == 39 ? PAD_ICON_TOUCHPAD : PAD_ICON_ANY;
        if (p.wide < 16 || p.high < 16 || p.wide > 512 || p.high > 512 || each < 4 || each > 16 || p.blocks > 0x100000)
            continue; /* an empty one: 4x4 */
        if (p.pixels & 7 || !p.blocks || !pads_writable(pid, p.pixels, (uint64_t)p.blocks * each)) {
            closed++;
            continue;
        }
        if (icons < PAD_ICONS)
            out[icons++] = p;
    }
    if (icons != g_pads.said) {
        g_pads.said = icons;
        logmsg("INFO", "button pictures: %u of %u at 0x%llx, %ux%u, format %u, mode %u, levels %u; %u other, %u closed", icons, count,
               (unsigned long long)root, icons ? out[0].wide : 0, icons ? out[0].high : 0, icons ? out[0].format : 0,
               icons ? out[0].mode : 0, icons ? out[0].levels : 0, others, closed);
    }
    return (int)icons;
}

/* The hash at `hit` may be one of a dictionary's: its start is near, and points at the list. */
static uint64_t pads_root(uint32_t pid, uint64_t hit, pad_icon out[PAD_ICONS], uint32_t *count) {
    static uint8_t near_[PADS_CHUNK];
    const uint64_t page = hit & ~0x3fffull, low = page > 0x40000 ? page - 0x40000 : 0;
    uint64_t at;
    for (at = low; at < page + 0x40000; at += sizeof(near_)) {
        unsigned i;
        if (proc_peek(pid, at, near_, sizeof(near_)))
            continue;
        for (i = 0x20; i + 0x20 <= sizeof(near_); i += 16) { /* a start is on 16 bytes, and never in a chunk's last ones */
            const uint64_t list = pads_get(near_ + i, 8), n = pads_get(near_ + i + 8, 2);
            if (list <= hit && hit < list + n * 4 && n <= 1024) {
                const int icons = pads_read(pid, at + i - 0x20, out);
                if (icons > 0) {
                    *count = (uint32_t)icons;
                    return at + i - 0x20;
                }
            }
        }
    }
    return 0;
}

/* One question of the core's. Gives PADS_*; `count`: the icons in `out`. */
static uint32_t pads_look(uint32_t pid, pad_icon out[PAD_ICONS], uint32_t *count) {
    static uint32_t chunk[PADS_CHUNK / 4];
    static const char *const names[] = {"button_30_img", "ps4_button_30_img"};
    const uint32_t a = pads_hash(names[0]), b = pads_hash(names[1]);
    uint32_t left = PADS_SLICE;
    *count = 0;
    if (g_pads.root) {
        const int n = pads_read(pid, g_pads.root, out);
        if (n > 0) {
            *count = (uint32_t)n;
            return PADS_FOUND;
        }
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
                if ((chunk[i] == a || chunk[i] == b) && (g_pads.root = pads_root(pid, start + done + i * 4, out, count)) != 0)
                    return PADS_FOUND;
        }
        g_pads.at = start + (done < len ? done : len);
    }
    return PADS_LOOKING;
}

/* "B <n>": answers in the core's table, the number last. */
static void pads_ask(uint32_t pid, uint32_t number) {
    static pad_icon icons[PAD_ICONS];
    const uint64_t table = g_core_at + CORE_TABLE;
    uint32_t count, found;
    if (!g_core_at)
        return;
    found = pads_look(pid, icons, &count);
#define TELL(field, from, size) inj_put(pid, table + offsetof(core_host, field), from, size)
    if ((count && TELL(pads, icons, count * (uint32_t)sizeof(icons[0]))) || TELL(pads_count, &count, 4) || TELL(pads_found, &found, 4) ||
        TELL(pads_answer, &number, 4))
        logmsg("WARN", "couldn't answer the core");
#undef TELL
}

#endif
