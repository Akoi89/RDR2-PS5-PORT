/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * The button pictures: the payload's search and the core's changes, on a made-up dictionary.
 * `test_pads <folder>` also writes before.pam and after.pam. */
#include <stdarg.h>
#include <stddef.h>
#include <sys/mman.h>
#include "fake_pads.h"
#include "../../src/ptwalk.h"
#include "../../core/pads.h"

static int g_bad, g_all;
#define CHECK(ok) (g_all++, (ok) ? (void)0 : (g_bad++, (void)printf("FAIL line %d: %s\n", __LINE__, #ok)))

/* the game's memory: a few areas in the order of their addresses */
enum { CODE, HEAP, VIRTUAL, PIXELS, AREAS };
static uint8_t *g_all_of_it;
static struct {
    uint32_t at, size;
    int flags; /* PTWALK_*, -1 = isn't there */
} g_area[AREAS] = {{0, 0x1000000, PTWALK_CACHED}, {0x1000000, 0x2000000, 3}, {0x3400000, FAKE_VIRTUAL, 3}, {0x3800000, FAKE_PIXELS, PTWALK_WRITABLE}};
#define MEMORY 0x4000000u
static char g_said[4096];
static int g_peeks, g_dead;

static int area_of(uint64_t at)
{
    for (int i = 0; i < AREAS; i++)
        if (g_area[i].flags >= 0 && at - (uint64_t)g_all_of_it - g_area[i].at < g_area[i].size)
            return i;
    return -1;
}
static int proc_next(uint32_t pid, uint64_t from, uint64_t *start, uint64_t *len, int *flags)
{
    CHECK(pid == 7 && !g_dead);
    for (int i = 0; i < AREAS; i++) {
        const uint64_t at = (uint64_t)g_all_of_it + g_area[i].at, end = at + g_area[i].size;
        if (g_area[i].flags < 0 || from >= end)
            continue;
        *start = from > at ? from : at, *len = end - *start, *flags = g_area[i].flags;
        *len = *len > 0x200000 ? 0x200000 : *len;
        return 1;
    }
    return 0;
}
static int proc_peek(uint32_t pid, uint64_t at, uint8_t *out, uint32_t len)
{
    CHECK(pid == 7 && !g_dead), g_peeks++;
    for (uint64_t p = at & ~0xfffull; p < at + len; p += 0x1000)
        if (area_of(p) < 0)
            return memset(out, 0, len), (int)(at >> 16 & 1) - 1; /* a 14.x console says it's fine, and gives zeros */
    return memcpy(out, (void *)at, len), 0;
}
static int proc_read(uint32_t pid, uint64_t at, uint8_t *out, uint32_t len)
{
    return area_of(at) < 0 || area_of(at + len - 1) < 0 ? -1 : proc_peek(pid, at, out, len);
}
static void logmsg(const char *level, const char *fmt, ...)
{
    size_t n = strlen(g_said);
    va_list ap;
    n += (size_t)snprintf(g_said + n, sizeof(g_said) - n, "%s:", level);
    va_start(ap, fmt), n += (size_t)vsnprintf(g_said + n, sizeof(g_said) - n, fmt, ap), va_end(ap);
    snprintf(g_said + n, sizeof(g_said) - n, "\n");
}
static core_host g_table;
static uint64_t g_core_at;
#define CORE_TABLE 0
static int g_puts;
static int inj_put(uint32_t pid, uint64_t at, const void *data, uint32_t len)
{
    CHECK(pid == 7 && at >= (uint64_t)&g_table && at + len <= (uint64_t)(&g_table + 1));
    return g_puts++, memcpy((void *)at, data, len), 0;
}
#include "../../src/pads.h"

/* what the core sends */
static int g_question, g_answers = 1;
static void tell_number(char kind, const char *what, int value)
{
    if (kind == 'B') {
        CHECK(!*what), g_question = value;
        if (g_answers)
            pads_ask(7, (uint32_t)value);
    } else
        logmsg("CORE", "%s%d", what, value);
}
static uint64_t g_now = 1000000;
static int run(int ours, int most) /* frames until nothing more happens */
{
    int n = 0;
    for (; n < most; n++) {
        const uint64_t us = g_pads_us;
        const uint32_t next = g_pads_next, asked = g_pads_asked;
        pads_step(&g_table, ours, g_now += 16667);
        if (us == g_pads_us && next == g_pads_next && asked == g_pads_asked)
            break;
    }
    return n;
}

static uint8_t *g_virtual, *g_pixels;
static uint8_t g_was[FAKE_PIXELS];
static int colours_in(int n) /* pixels of icon n that aren't grey */
{
    uint8_t px[FAKE_SIDE * FAKE_SIDE][4];
    int c = 0;
    fake_look(g_pixels + 4096 * n, px[0]);
    for (int i = 0; i < FAKE_SIDE * FAKE_SIDE; i++) {
        const int a = px[i][0], b = px[i][1], d = px[i][2];
        c += px[i][3] > 8 && (abs(a - b) > 5 || abs(b - d) > 5 || abs(a - d) > 5);
    }
    return c;
}
static int brightest(int n)
{
    uint8_t px[FAKE_SIDE * FAKE_SIDE][4];
    int c = 0;
    fake_look(g_pixels + 4096 * n, px[0]);
    for (int i = 0; i < FAKE_SIDE * FAKE_SIDE; i++)
        c = px[i][3] > 200 && px[i][0] > c ? px[i][0] : c;
    return c;
}
static void sheet(const char *folder, const char *name)
{
    static const int all[] = {30, 31, 32, 33, 38, 39};
    static uint8_t out[FAKE_SIDE][6 * FAKE_SIDE][4], px[FAKE_SIDE * FAKE_SIDE][4];
    char path[512];
    for (int k = 0; k < 6; k++) {
        fake_look(g_pixels + 4096 * all[k], px[0]);
        for (int y = 0; y < FAKE_SIDE; y++)
            memcpy(out[y][k * FAKE_SIDE], px[y * FAKE_SIDE], FAKE_SIDE * 4);
    }
    snprintf(path, sizeof(path), "%s/%s.pam", folder, name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n", 6 * FAKE_SIDE, FAKE_SIDE);
    fwrite(out, 1, sizeof(out), f), fclose(f);
}
static void forget(void)
{
    memset(&g_pads, 0, sizeof(g_pads)), memset(&g_table, 0, sizeof(g_table)), g_said[0] = 0;
}

static void blocks(void)
{
    /* BC1: which of the two colours is bigger says what the last choice means, so that has to stay */
    srand(5);
    for (int n = 0; n < 200000; n++) {
        const uint64_t v = (uint64_t)(rand() & 0xffff) | (uint64_t)(rand() & 0xffff) << 16 | (uint64_t)((uint32_t)rand() * 2u + (rand() & 1)) << 32;
        for (int three = 0; three < 2; three++) {
            const uint32_t top = n & 1 ? 247 : 128 + (uint32_t)rand() % 128;
            const uint64_t w = pads_grey(v, three, top);
            const uint32_t c[2][2] = {{v & 0xffff, v >> 16 & 0xffff}, {w & 0xffff, w >> 16 & 0xffff}};
            const int four = !three || c[0][0] > c[0][1], four_now = !three || c[1][0] > c[1][1];
            const int flat = c[1][0] == c[1][1];
            if (three && four && !four_now)
                CHECK(flat && !(w >> 32)); /* one colour is left, and nothing is see-through */
            else
                CHECK(four == four_now);
            for (int i = 0; i < 16; i += 5) {
                int light[2];
                for (int k = 0; k < 2; k++) {
                    const uint32_t s = (uint32_t)((k ? w : v) >> (32 + 2 * i)) & 3;
                    const uint32_t a = pads_grey565(c[k][0], k ? 247 : top) >> 11, b = pads_grey565(c[k][1], k ? 247 : top) >> 11;
                    light[k] = (int)(s == 0 ? 6 * a : s == 1 ? 6 * b : (k ? four_now : four) ? s == 2 ? 4 * a + 2 * b : 2 * a + 4 * b : s == 2 ? 3 * a + 3 * b : 999);
                }
                CHECK(abs(light[0] - light[1]) <= 1);
            }
        }
    }
}

int main(int argc, char **argv)
{
    g_all_of_it = mmap(NULL, MEMORY, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (g_all_of_it == MAP_FAILED)
        return 1;
    g_virtual = g_all_of_it + g_area[VIRTUAL].at, g_pixels = g_all_of_it + g_area[PIXELS].at;
    g_core_at = (uint64_t)&g_table;
    blocks();
    for (uint32_t y = 0; y < 16; y++)
        for (uint32_t x = 0; x < 16; x++)
            CHECK(pads_place(x, y, 16) == fake_place(x, y, 16));
    CHECK(pads_number("button_38_img") == 38 && pads_number("ps4_button_7_img") == 7 && pads_number("button_img") == -1 &&
          pads_number("button_1_img2") == -1 && pads_number("mouse_1") == -1 && pads_number("button_1234_img") == -1);

    for (int names = 0; names < 2; names++) {
        fake_dictionary(g_virtual, g_pixels, names ? "ps4_" : "");
        memcpy(g_was, g_pixels, FAKE_PIXELS), forget();
        /* its hashes in other places too: a list with nothing before it, and one in the code */
        memcpy(g_all_of_it + 0x1800000, g_virtual + 0x200, 240), memcpy(g_all_of_it + 0x500004, g_virtual + 0x200, 240);
        if (!names && argc > 1)
            sheet(argv[1], "before");
        CHECK(colours_in(30) > 300 && colours_in(31) > 300);

        run(1, 2000);
        CHECK(g_table.pads_found == PADS_FOUND && g_table.pads_count == FAKE_ICONS && g_pads.root == (uint64_t)g_virtual);
        CHECK(strstr(g_said, "button pictures: 58 of 60") && strstr(g_said, "64x64, format 77, mode 13, levels 1; 1 other, 0 closed"));
        CHECK(!strstr(g_said, "unknown kind") && !strstr(g_said, "WARN"));
        for (int i = 0; i < FAKE_ICONS; i++) {
            CHECK(!colours_in(i) && brightest(i) > (i >= 30 && i <= 33 ? 235 : 190));
            for (int k = 0; k < 256 && i != 38 && i != 39; k++) /* how solid it is stays as it was */
                CHECK(!memcmp(g_pixels + 4096 * i + 16 * k, g_was + 4096 * i + 16 * k, 8) && !memcmp(g_pixels + 4096 * i + 16 * k + 12, g_was + 4096 * i + 16 * k + 12, 4));
        }
        CHECK(memcmp(g_pixels + 4096 * 38, g_was + 4096 * 38, 4096) && memcmp(g_pixels + 4096 * 39, g_was + 4096 * 39, 4096));
        CHECK(!memcmp(g_pixels + 4096 * FAKE_ICONS, g_was + 4096 * FAKE_ICONS, FAKE_PIXELS - 4096 * FAKE_ICONS));
        if (!names && argc > 1)
            sheet(argv[1], "after");

        /* asked again now and then: nothing to do */
        static uint8_t ours[FAKE_PIXELS];
        memcpy(ours, g_pixels, FAKE_PIXELS);
        const int before = g_question;
        g_now += 21000000, run(1, 200);
        CHECK(g_question == before + 1 && !memcmp(ours, g_pixels, FAKE_PIXELS));
        run(1, 200);
        CHECK(g_question == before + 1); /* and not in between */

        /* the game read some of them again */
        memcpy(g_pixels + 4096 * 31, g_was + 4096 * 31, 4096), memcpy(g_pixels + 4096 * 38, g_was + 4096 * 38, 4096);
        g_now += 21000000, run(1, 200);
        CHECK(!memcmp(ours, g_pixels, FAKE_PIXELS));

        /* off: every byte is back, but not over something that isn't ours any more */
        memset(g_pixels + 4096 * 5, 0x5a, 4096), run(0, 200);
        for (int i = 0; i < FAKE_PIXELS; i += 4096)
            CHECK(i == 4096 * 5 ? g_pixels[i] == 0x5a && g_pixels[i + 4095] == 0x5a : !memcmp(g_pixels + i, g_was + i, 4096));
        memcpy(g_pixels, g_was, FAKE_PIXELS), run(1, 200);
        CHECK(!memcmp(ours, g_pixels, FAKE_PIXELS));
        run(0, 200);
        CHECK(!memcmp(g_was, g_pixels, FAKE_PIXELS));
        run(1, 200);

        /* it is gone: nothing is touched, and it is looked for again */
        memset(g_virtual, 0, FAKE_VIRTUAL), memset(g_pixels, 0x33, FAKE_PIXELS);
        g_now += 21000000, run(1, 3);
        CHECK(!g_pads.root && strstr(g_said, "gone from"));
        for (int i = 0; i < FAKE_PIXELS; i++)
            if (g_pixels[i] != 0x33) {
                CHECK(!"left alone");
                break;
            }
        memcpy(g_pixels, g_was, FAKE_PIXELS), fake_dictionary(g_virtual, g_pixels, names ? "ps4_" : ""), run(1, 2000);
        CHECK(!memcmp(ours, g_pixels, FAKE_PIXELS));
        run(0, 200);
        CHECK(!memcmp(g_was, g_pixels, FAKE_PIXELS));
    }

    /* no answer: asks again after 3 seconds, and changes nothing */
    g_answers = 0;
    const int asked = g_question;
    run(1, 1), g_now += 1000000, run(1, 1);
    CHECK(g_question == asked + 1);
    g_now += 3000000, run(1, 1);
    CHECK(g_question == asked + 2 && !memcmp(g_was, g_pixels, FAKE_PIXELS));
    g_answers = 1, g_now += 3000000, run(1, 200);
    CHECK(!colours_in(30)), run(0, 200);

    /* one of the names doesn't fit, a picture that can't be written, pixels outside the game: */
    pad_icon list[PAD_ICONS];
    uint32_t count;
    forget(), g_virtual[0x1000 + 40 * 12] ^= 1;
    CHECK(pads_read(7, (uint64_t)g_virtual, list) == -1);
    g_virtual[0x1000 + 40 * 12] ^= 1;
    CHECK(pads_read(7, (uint64_t)g_virtual, list) == FAKE_ICONS);
    g_area[PIXELS].flags = PTWALK_CACHED;
    CHECK(pads_read(7, (uint64_t)g_virtual, list) == 0 && strstr(g_said, "58 closed"));
    g_area[PIXELS].flags = PTWALK_WRITABLE;
    uint64_t far = 0x10;
    memcpy(g_virtual + 0x4000 + 0x90 * 30 + 0x38, &far, 8);
    CHECK(pads_read(7, (uint64_t)g_virtual, list) == FAKE_ICONS - 1);

    /* kinds it doesn't know: said once, and it leaves them alone */
    fake_dictionary(g_virtual, g_pixels, ""), forget();
    for (int i = 0; i < FAKE_ICONS; i++)
        g_virtual[0x4000 + 0x90 * i + 0x1f] = 98;
    run(1, 2000), g_now += 21000000, run(1, 2000);
    CHECK(strstr(g_said, "unknown kind: 58") && !strstr(strstr(g_said, "unknown kind: 58") + 5, "unknown kind") && !memcmp(g_was, g_pixels, FAKE_PIXELS));

    /* the other kinds, one picture each */
    static uint8_t bytes[0x4000], kept[0x4000];
    static const int formats[] = {71, 28, 74};
    for (int f = 0; f < 3; f++)
        for (int what = 0; what < 2; what++) {
            pad_icon p = {.pixels = (uint64_t)bytes, .blocks = formats[f] == 28 ? 4096 : 256, .wide = 64, .high = 64, .format = (uint8_t)formats[f],
                          .mode = 13, .levels = 1, .what = (uint8_t)(what ? PAD_ICON_OPTIONS : 0)};
            for (unsigned i = 0; i < sizeof(bytes); i++)
                kept[i] = bytes[i] = (uint8_t)rand();
            CHECK(pads_change(&p, 1) && memcmp(bytes, kept, sizeof(bytes)));
            const unsigned size = formats[f] == 71 ? 2048 : formats[f] == 28 ? 16384 : 4096;
            CHECK(!memcmp(bytes + size, kept + size, sizeof(bytes) - size));
            for (unsigned i = 0; formats[f] == 28 && i < size; i += 4)
                CHECK(bytes[i] == bytes[i + 1] && bytes[i] == bytes[i + 2] && bytes[i + 3] == kept[i + 3]);
            CHECK(pads_change(&p, 0) && !memcmp(bytes, kept, sizeof(bytes)));
        }
    /* no room to keep what was there: not touched */
    g_pads_used = PADS_ROOM - 100;
    pad_icon p = {.pixels = (uint64_t)(bytes + 16), .blocks = 64, .wide = 32, .high = 32, .format = 77, .mode = 13, .levels = 1};
    CHECK(!pads_change(&p, 1) && !memcmp(bytes, kept, sizeof(bytes)));

    /* nowhere: gives up, and never reads the game's memory again */
    memset(g_all_of_it, 0, MEMORY), forget();
    uint32_t found = PADS_LOOKING;
    int questions = 0;
    for (; found == PADS_LOOKING && questions < 1000; questions++)
        found = pads_look(7, list, &count);
    CHECK(found == PADS_NONE && questions > 5 && questions < 40 && strstr(g_said, "weren't found"));
    g_dead = 1;
    CHECK(pads_look(7, list, &count) == PADS_NONE && !count);

    printf("%d/%d checks passed\n", g_all - g_bad, g_all);
    return g_bad != 0;
}
