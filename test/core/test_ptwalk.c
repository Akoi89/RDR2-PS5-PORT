/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * ptwalk_next on made-up page tables: every page that is there, once, in order, with its kind. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/types.h>

#define KERNEL_OFFSET_PROC_P_VMSPACE 0x200
intptr_t kernel_get_proc(pid_t pid);
int kernel_copyout(intptr_t from, void *to, size_t n);
int kernel_copyin(const void *from, intptr_t to, size_t n);
#include "../../src/ptwalk.c"

static int g_bad, g_all;
#define CHECK(ok) (g_all++, (ok) ? (void)0 : (g_bad++, (void)printf("FAIL line %d: %s\n", __LINE__, #ok)))

#define DMAP 0xffff900000000000ull
#define PROC 0xffffffff81000000ull
#define SPACE 0xffffffff82000000ull
enum { TABLES = 256 };
static uint64_t g_table[TABLES][512]; /* the first one is no table: 0 */
static int g_tables, g_reads, g_broken;

intptr_t kernel_get_proc(pid_t pid) { return pid == 7 ? (intptr_t)PROC : 0; }
int kernel_copyout(intptr_t from, void *to, size_t n)
{
    const uint64_t at = (uint64_t)from, space = SPACE, pair[2] = {DMAP + 0x1000, 0x1000};
    g_reads++;
    if (at == PROC + KERNEL_OFFSET_PROC_P_VMSPACE && n == 8)
        return memcpy(to, &space, 8), 0;
    if (at == SPACE + 0x300 && n == 16)
        return memcpy(to, pair, 16), 0;
    if (g_broken || at < DMAP + 0x1000 || at + n > DMAP + (uint64_t)g_tables * 0x1000)
        return -1;
    return memcpy(to, (uint8_t *)g_table + (at - DMAP), n), 0;
}
int kernel_copyin(const void *from, intptr_t to, size_t n) { return (void)from, (void)to, (void)n, -1; }

/* what is there, in order */
static struct {
    uint64_t at, size;
    int kind;
} g_page[200000];
static int g_pages;
static uint64_t chance(uint64_t n) { return (uint64_t)rand() % n; }
static void fill(int table, int level, uint64_t base)
{
    const uint64_t size = 1ull << (39 - 9 * level);
    int run = 0, there = 0;
    uint64_t bits = 0;
    for (int i = 0; i < (level ? 512 : 256); i++) { /* the upper half is the kernel's */
        if (!run--)
            run = (int)chance(level == 3 ? 90 : 200), there = !chance(3), bits = chance(2) << 1 | (chance(8) ? 4 : 0) | chance(4) / 3 << (3 + chance(2));
        const uint64_t at = base + (uint64_t)i * size;
        if (level < 3 && g_tables < TABLES && !chance(level ? 60 : 40)) { /* a table below */
            const int next = g_tables++;
            g_table[table][i] = (uint64_t)next << 12 | 7;
            fill(next, level + 1, at);
            continue;
        }
        if (!there || !level || (level == 1 && chance(9))) {
            g_table[table][i] = chance(2) ? 0 : (uint64_t)rand() << 12 | 6; /* not there, whatever else it says */
            continue;
        }
        const uint64_t pat = chance(20) ? 0 : level == 3 ? 0x80 : 0x1000, large = level < 3 ? 0x80 : 0;
        g_table[table][i] = (chance(0x1000000) << 12 & ~(size - 1) & PTW_PHYS_MASK) | bits | pat | large | 0x61;
        if (!(bits & 4))
            continue; /* the kernel's own */
        g_page[g_pages].at = at, g_page[g_pages].size = size;
        g_page[g_pages++].kind = (bits & 2 ? PTWALK_WRITABLE : 0) | (bits & 0x18 || pat ? 0 : PTWALK_CACHED);
    }
}

int main(void)
{
    uint64_t start, len;
    int flags;
    g_ptw_state = 1, g_ptw_dmap = DMAP, g_ptw_pmap_off = 0x300;
    for (int seed = 1; seed <= 60; seed++) {
        srand((unsigned)seed), memset(g_table, 0, sizeof(g_table)), g_pages = 0, g_tables = 2, g_reads = 0;
        fill(1, 0, 0);
        uint64_t from = 0;
        int k = 0, runs = 0;
        while (ptwalk_next(7, from, &start, &len, &flags)) {
            uint64_t at = start;
            runs++;
            CHECK(start >= from && len && k < g_pages && start == g_page[k].at);
            for (; at < start + len && k < g_pages && g_page[k].at == at && g_page[k].kind == flags; k++)
                at += g_page[k].size;
            CHECK(at == start + len); /* whole pages of one kind */
            CHECK(len < 0x400000 || len == g_page[k - 1].size || len - g_page[k - 1].size < 0x200000);
            if (at != start + len)
                break;
            from = start + len;
        }
        CHECK(k == g_pages);
        CHECK(g_reads < runs * 7 + 1000); /* gaps are free */
        for (int i = 0; i < 200 && g_pages; i++) { /* from the middle of a page */
            const int p = (int)chance((uint64_t)g_pages);
            const uint64_t off = chance(g_page[p].size);
            CHECK(ptwalk_next(7, g_page[p].at + off, &start, &len, &flags) && start == g_page[p].at + off && flags == g_page[p].kind);
            CHECK(len >= g_page[p].size - off);
        }
    }
    CHECK(!ptwalk_next(8, 0, &start, &len, &flags) && !ptwalk_next(0, 0, &start, &len, &flags)); /* no such process */
    g_broken = 1;
    CHECK(!ptwalk_next(7, 0, &start, &len, &flags));
    printf("%d/%d checks passed\n", g_all - g_bad, g_all);
    return g_bad != 0;
}
