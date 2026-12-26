/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * The button pictures: the core's questions, the payload's search and its changes, on a made-up
 * dictionary. `test_pads <folder>` also writes before.pam and after.pam. */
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
} g_area[AREAS] = {{0, 0x1000000, PTWALK_CACHED}, {0x1000000, 0x2000000, 3}, {0x3400000, FAKE_VIRTUAL, 3},
            {0x3800000, FAKE_PIXELS, PTWALK_CACHED}}; /* the game itself can't write to its pictures */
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
static uint8_t *g_virtual, *g_pixels;
static int g_puts, g_refuses;
static int inj_put(uint32_t pid, uint64_t at, const void *data, uint32_t len)
{
    const int answer = at >= (uint64_t)&g_table && at + len <= (uint64_t)(&g_table + 1);
    CHECK(pid == 7 && !g_dead && (answer || at == (uint64_t)g_pixels + 4096 * 38 || at == (uint64_t)g_pixels + 4096 * 39));
    if (!answer && g_refuses)
        return 1;
    return g_puts += !answer, memcpy((void *)at, data, len), 0;
}
#include "../../src/pads.h"

/* what the core sends */
static int g_questions, g_answers = 1;
static void tell_number(char kind, const char *what, int value)
{
    CHECK(kind == 'B' && !*what && value > 1), g_questions++;
    if (g_answers)
        pads_ask(7, (uint32_t)value);
}
static uint64_t g_now = 1000000;
static void run(int ours, int frames)
{
    for (; frames; frames--)
        pads_step(&g_table, ours, g_now += 16667);
}

static uint8_t g_was[FAKE_PIXELS];
static int all_as_before(void) { return !memcmp(g_was, g_pixels, FAKE_PIXELS); }
/* only Options and the touchpad are ours, whole pictures, all grey; how much of n is light and how much solid, in % */
static int only_two(void)
{
    static uint8_t px[FAKE_SIDE * FAKE_SIDE][4];
    int ok = 1;
    for (int n = 0; n < FAKE_PIXELS / 4096; n++) {
        const int same = !memcmp(g_pixels + 4096 * n, g_was + 4096 * n, 4096);
        ok &= same == (n != 38 && n != 39);
        if (same)
            continue;
        ok &= fake_look(g_pixels + 4096 * n, px[0]);
        int light = 0, solid = 0;
        for (int i = 0; i < FAKE_SIDE * FAKE_SIDE; i++) {
            ok &= px[i][0] == px[i][1] && px[i][1] == px[i][2];
            solid += px[i][3] > 200, light += px[i][3] > 200 && px[i][0] > 200;
        }
        light = light * 100 / 4096, solid = solid * 100 / 4096;
        ok &= n == 38 ? light > 30 && light < 50 && solid > 45 && solid < 65 : light > 35 && light < 55 && solid > 45 && solid < 65;
        if (!ok)
            printf("picture %d: %d%% light, %d%% solid\n", n, light, solid);
    }
    return ok;
}
static void sheet(const char *folder, const char *name)
{
    static uint8_t out[FAKE_SIDE][2 * FAKE_SIDE][4], px[FAKE_SIDE * FAKE_SIDE][4];
    char path[512];
    for (int k = 0; k < 2; k++) {
        fake_look(g_pixels + 4096 * (38 + k), px[0]);
        for (int y = 0; y < FAKE_SIDE; y++)
            memcpy(out[y][k * FAKE_SIDE], px[y * FAKE_SIDE], FAKE_SIDE * 4);
    }
    snprintf(path, sizeof(path), "%s/%s.pam", folder, name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n", 2 * FAKE_SIDE, FAKE_SIDE);
    fwrite(out, 1, sizeof(out), f), fclose(f);
}
static void forget(void)
{
    memset(&g_pads, 0, sizeof(g_pads)), memset(&g_pads_ask, 0, sizeof(g_pads_ask)), memset(&g_table, 0, sizeof(g_table)), g_said[0] = 0;
}
static uint8_t *texture(int icon) { return g_virtual + 0x4000 + 0x90 * icon; }

int main(int argc, char **argv)
{
    g_all_of_it = mmap(NULL, MEMORY, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (g_all_of_it == MAP_FAILED)
        return 1;
    g_virtual = g_all_of_it + g_area[VIRTUAL].at, g_pixels = g_all_of_it + g_area[PIXELS].at;
    g_core_at = (uint64_t)&g_table;
    for (uint32_t y = 0; y < 16; y++)
        for (uint32_t x = 0; x < 16; x++)
            CHECK(pads_place(x, y) == fake_place(x, y));
    CHECK(pads_hash("button_30_img") == 0x20e6ebdd && pads_hash("button_38_img") == 0xa71512eb); /* as they are in the game */

    fake_dictionary(g_virtual, g_pixels), memcpy(g_was, g_pixels, FAKE_PIXELS), forget();
    /* its hashes in other places too: a list with nothing before it, and one in the code */
    memcpy(g_all_of_it + 0x1800000, g_virtual + 0x230, 248), memcpy(g_all_of_it + 0x500004, g_virtual + 0x230, 248);
    if (argc > 1)
        sheet(argv[1], "before");

    /* switched off from the start: it doesn't even ask */
    run(0, 500);
    CHECK(!g_questions && !g_peeks);

    run(1, 40);
    CHECK(g_table.pads_found == PADS_FOUND && g_pads.root == (uint64_t)g_virtual && only_two() && g_puts == 2);
    CHECK(strstr(g_said, "INFO:button pictures: 62 at 0x") && strstr(g_said, "INFO:2 button pictures are a DualSense's now\n") && !strstr(g_said, "WARN"));
    if (argc > 1)
        sheet(argv[1], "after");

    /* asked again now and then, not in between: nothing to do */
    static uint8_t ours[FAKE_PIXELS];
    memcpy(ours, g_pixels, FAKE_PIXELS);
    int before = g_questions;
    g_now += 21000000, run(1, 200);
    CHECK(g_questions == before + 1 && g_puts == 2 && !memcmp(ours, g_pixels, FAKE_PIXELS));

    /* the game read one of them again */
    memcpy(g_pixels + 4096 * 38, g_was + 4096 * 38, 4096);
    g_now += 21000000, run(1, 200);
    CHECK(!memcmp(ours, g_pixels, FAKE_PIXELS) && g_puts == 3);

    /* off: at once, and every byte is back; but not over something that isn't ours any more */
    run(0, 2);
    CHECK(all_as_before() && strstr(g_said, "INFO:2 button pictures are the game's own again\n"));
    run(1, 2), memset(g_pixels + 4096 * 39, 0x5a, 4096), run(0, 2);
    CHECK(!memcmp(g_pixels, g_was, 4096 * 39) && g_pixels[4096 * 39] == 0x5a && g_pixels[4096 * 40 - 1] == 0x5a);
    memcpy(g_pixels, g_was, FAKE_PIXELS), run(1, 2);
    CHECK(!memcmp(ours, g_pixels, FAKE_PIXELS));

    /* it is gone: nothing is touched, and it is looked for again */
    const int puts = g_puts;
    memset(g_virtual, 0, FAKE_VIRTUAL), memset(g_pixels, 0x33, FAKE_PIXELS);
    g_now += 21000000, run(1, 3);
    CHECK(!g_pads.root && strstr(g_said, "gone from") && g_puts == puts && g_pixels[4096 * 38] == 0x33 && g_pixels[4096 * 39] == 0x33);
    fake_dictionary(g_virtual, g_pixels), run(1, 40);
    CHECK(!memcmp(ours, g_pixels, FAKE_PIXELS));
    run(0, 2);
    CHECK(all_as_before());

    /* no answer: asks again after 3 seconds, and changes nothing. A switch in between isn't lost. */
    g_answers = 0, before = g_questions;
    run(1, 1), g_now += 1000000, run(1, 1);
    CHECK(g_questions == before + 1);
    g_now += 3000000, run(1, 1);
    CHECK(g_questions == before + 2 && all_as_before());
    g_answers = 1, run(1, 1), g_now += 3000000, run(1, 2);
    CHECK(only_two());
    g_now += 21000000, g_answers = 0, run(1, 1); /* asked; before the answer comes, it is switched off */
    pads_ask(7, g_pads_ask.asked), g_answers = 1, run(0, 2);
    CHECK(all_as_before());

    /* one of the names doesn't fit */
    forget(), g_virtual[0x1000 + 40 * 12] ^= 1;
    CHECK(!pads_read(7, (uint64_t)g_virtual));
    g_virtual[0x1000 + 40 * 12] ^= 1;
    CHECK(pads_read(7, (uint64_t)g_virtual) && g_pads.pixels[0] == (uint64_t)g_pixels + 4096 * 38 && g_pads.pixels[1] == (uint64_t)g_pixels + 4096 * 39);

    /* a kind it doesn't draw: said once, that one stays, the other one changes */
    static const int at[] = {0x08, 0x0c, 0x18, 0x1a, 0x1f, 0x20, 0x22};
    for (unsigned i = 0; i < sizeof(at) / sizeof(at[0]); i++) {
        forget(), texture(38)[at[i]] += 3;
        run(1, 40), g_now += 21000000, run(1, 40);
        const char *said = strstr(g_said, "WARN:button_38_img is of another kind");
        CHECK(said && !strstr(said + 40, "another kind") && !memcmp(g_pixels, g_was, 4096 * 39) && !memcmp(g_pixels + 4096 * 39, ours + 4096 * 39, 4096));
        texture(38)[at[i]] -= 3, run(0, 2);
        CHECK(all_as_before());
    }

    /* its pixels aren't there; the memory doesn't take them: said once, and that's the end of it */
    forget(), g_area[PIXELS].flags = -1, run(1, 40);
    CHECK(g_table.pads_found == PADS_FOUND && all_as_before());
    g_area[PIXELS].flags = PTWALK_CACHED, forget(), g_refuses = 1, run(1, 40), before = g_questions, g_now += 21000000, run(1, 40), run(0, 40);
    CHECK(g_table.pads_found == PADS_NONE && g_questions == before && strstr(g_said, "WARN:the button pictures can't be changed") && all_as_before());
    g_refuses = 0;

    /* nowhere: gives up, and never reads the game's memory again */
    memset(g_all_of_it, 0, MEMORY), forget();
    uint32_t found = PADS_LOOKING;
    int questions = 0;
    for (; found == PADS_LOOKING && questions < 1000; questions++)
        found = pads_look(7);
    CHECK(found == PADS_NONE && questions > 5 && questions < 40 && strstr(g_said, "weren't found"));
    g_dead = 1;
    CHECK(pads_look(7) == PADS_NONE);

    printf("%d/%d checks passed\n", g_all - g_bad, g_all);
    return g_bad != 0;
}
