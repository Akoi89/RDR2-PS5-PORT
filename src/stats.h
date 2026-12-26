/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * stats.h: how the console is doing, for the numbers on the screen (core/readout.h). Which system functions say
 * it, and in which units, is from PrefBar (GPL-3.0, Copyright (C) 2026 X1NONs), which has the processor's load
 * from etaHEN. Each is looked up as it runs: one that this firmware doesn't have is left out.
 *
 * Part of rdr2-60fps.c, which has logmsg, proc_read and inj_put. */
#ifndef PORT_STATS_H
#define PORT_STATS_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

enum { STATS_THREADS = 3072, STATS_CORES = 16 };
typedef struct {
    int32_t low;
    uint32_t id;
    int64_t user[2], sys[2]; /* s, ns */
} stats_thread;
_Static_assert(sizeof(stats_thread) == 0x28, "as the kernel fills it");

static struct {
    int (*cpu_temp)(int *);
    int (*soc_temp)(int which, int *); /* 0: the graphics chip's side */
    long (*cpu_hz)(void);
    int (*clocks)(uint32_t *mhz); /* 20: the graphics chip's */
    int (*fan)(uint16_t *of_1024, uint64_t *);
    int (*power)(uint32_t *mw); /* eight rails, every third number */
    int (*threads)(stats_thread *, int32_t *count);
    int (*thread_name)(uint32_t id, char *);
    int looked;
    uint32_t idle[STATS_CORES]; /* the threads that run when a core has nothing to do */
    double was[STATS_CORES], was_at;
} g_stats;

static uint64_t stats_symbol(const char *name) {
    static const char *const from[] = {"libkernel_sys.sprx", "libkernel.sprx", "libkernel_web.sprx"};
    uint32_t handle;
    unsigned i;
    for (i = 0; i < 3; i++) {
        intptr_t at;
        if (!kernel_dynlib_handle(getpid(), from[i], &handle) && (at = kernel_dynlib_dlsym(getpid(), handle, name)) > 0)
            return (uint64_t)at;
    }
    logmsg("INFO", "no %s here, so the screen won't show it", name);
    return 0;
}
static void stats_look(void) {
#define SYMBOL(field, name) (g_stats.field = (__typeof__(g_stats.field))(uintptr_t)stats_symbol(name))
    g_stats.looked = 1;
    SYMBOL(cpu_temp, "sceKernelGetCpuTemperature");
    SYMBOL(soc_temp, "sceKernelGetSocSensorTemperature");
    SYMBOL(cpu_hz, "sceKernelGetCpuFrequency");
    SYMBOL(clocks, "sceKernelGetSocClock");
    SYMBOL(fan, "sceKernelGetCurrentFanDuty");
    SYMBOL(power, "sceKernelGetSocPowerConsumption");
    SYMBOL(threads, "sceKernelGetCpuUsage");
    SYMBOL(thread_name, "sceKernelGetThreadName");
#undef SYMBOL
}
static int stats_sane(long v, long low, long high) { return v >= low && v <= high ? (int)v : 0; }

/* All cores together, since the last time: what the idle threads didn't get. 0 the first time. */
static int stats_load(void) {
    static stats_thread all[STATS_THREADS];
    struct timespec t;
    int32_t n = STATS_THREADS, i;
    double now, idle = 0;
    int core, cores = 0, known = 0;
    if (!g_stats.threads || !g_stats.thread_name || g_stats.threads(all, &n) || n <= 0)
        return 0;
    n = n > STATS_THREADS ? STATS_THREADS : n;
    for (core = 0; core < STATS_CORES; core++)
        known += g_stats.idle[core] != 0;
    for (i = 0; !known && i < n; i++) {
        char name[64] = {0}, more;
        if (!g_stats.thread_name(all[i].id, name) && sscanf(name, "SceIdleCpu%d%c", &core, &more) == 1 && core >= 0 && core < STATS_CORES)
            g_stats.idle[core] = all[i].id;
    }
    clock_gettime(CLOCK_MONOTONIC, &t);
    now = (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
    for (core = 0; core < STATS_CORES; core++) {
        for (i = 0; g_stats.idle[core] && i < n && all[i].id != g_stats.idle[core]; i++)
            ;
        if (!g_stats.idle[core] || i == n)
            continue;
        const double spent = (double)(all[i].user[0] + all[i].sys[0]) + (double)(all[i].user[1] + all[i].sys[1]) * 1e-9;
        idle += spent - g_stats.was[core], g_stats.was[core] = spent, cores++;
    }
    const double took = now - g_stats.was_at, share = cores && took > 0 ? idle / cores / took : 1;
    const int first = !g_stats.was_at;
    g_stats.was_at = now;
    return first || !cores ? 0 : share >= 1 ? 1 : share <= 0 ? 100 : (int)((1 - share) * 100 + 0.5);
}

static host_stats stats_read(void) {
    host_stats s = {0};
    uint32_t mhz[64] = {0}, mw[64] = {0};
    uint64_t chassis = 0;
    uint16_t duty = 0;
    int v = 0, i;
    if (!g_stats.looked)
        stats_look();
    if (g_stats.cpu_temp && !g_stats.cpu_temp(&v))
        s.cpu_temp = stats_sane(v, 1, 130);
    if (v = 0, g_stats.soc_temp && !g_stats.soc_temp(0, &v))
        s.gpu_temp = stats_sane(v, 1, 130);
    if (g_stats.cpu_hz)
        s.cpu_mhz = stats_sane((g_stats.cpu_hz() + 500000) / 1000000, 100, 10000);
    if (g_stats.clocks && !g_stats.clocks(mhz))
        s.gpu_mhz = stats_sane((long)mhz[20], 100, 5000);
    if (g_stats.fan && !g_stats.fan(&duty, &chassis))
        s.fan = stats_sane((duty * 100L + 512) / 1024, 1, 100);
    if (g_stats.power && !g_stats.power(mw)) {
        uint64_t all = 0;
        for (i = 0; i < 8; i++)
            all += mw[i * 3];
        s.watts = stats_sane((long)((all + 500) / 1000), 1, 1000);
    }
    s.cpu_load = stats_load();
    return s;
}

#endif
