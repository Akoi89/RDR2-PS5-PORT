/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * test_stats.c: src/stats.h with a made-up console behind it. */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>

static int g_all, g_bad, g_logs, g_has = 1, g_fail, g_names;
#define CHECK(x) (g_all++, (x) ? 0 : (g_bad++, printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x)))
static void logmsg(const char *level, const char *fmt, ...) { (void)level, (void)fmt, g_logs++; }

static int32_t g_cpu = 61, g_gpu = 66;
static uint32_t g_mhz = 2230, g_rail = 20000;
static long g_hz = 3500000000;
static uint16_t g_duty = 420;
static double g_now = 100, g_idle[8]; /* s */
static int g_threads = 12;

static int fake_cpu_temp(int *v) { return *v = g_cpu, g_fail; }
static int fake_soc_temp(int which, int *v) { return *v = which ? 1 : g_gpu, g_fail; }
static long fake_hz(void) { return g_fail ? -1 : g_hz; }
static int fake_clocks(uint32_t *v) { return memset(v, 0, 32 * 4), v[20] = g_mhz, g_fail; }
static int fake_fan(uint16_t *d, uint64_t *c) { return *d = g_duty, *c = 1, g_fail; }
static int fake_power(uint32_t *v)
{
    for (int i = 0; i < 28; i++)
        v[i] = i % 3 || i > 21 ? 999999 : g_rail; /* only eight of them count */
    return g_fail;
}
#include "../../core/host.h"
static int kernel_dynlib_handle(pid_t pid, const char *name, uint32_t *handle);
static intptr_t kernel_dynlib_dlsym(pid_t pid, uint32_t handle, const char *name);
#define clock_gettime(which, t) ((t)->tv_sec = (long)g_now, (t)->tv_nsec = (long)((g_now - (double)(long)g_now) * 1e9), 0)
#include "../../src/stats.h"

static int fake_threads(stats_thread *t, int32_t *n)
{
    CHECK(*n == STATS_THREADS);
    *n = g_threads;
    for (int i = 0; i < g_threads; i++) {
        const double s = i >= 3 && i < 11 ? g_idle[i - 3] : 5;
        t[i] = (stats_thread){0, 1000 + (uint32_t)i, {(int64_t)s, (int64_t)((s - (double)(int64_t)s) * 1e9)}, {0, 0}};
    }
    return g_fail;
}
static int fake_name(uint32_t id, char *s)
{
    g_names++;
    if (id == 1011)
        return strcpy(s, "SceIdleCpu99"), 0; /* not one of ours */
    return id >= 1003 ? (snprintf(s, 32, "SceIdleCpu%u", id - 1003), 0) : id == 1000 ? -1 : (strcpy(s, "eboot"), 0);
}
static int kernel_dynlib_handle(pid_t pid, const char *name, uint32_t *handle)
{
    (void)pid;
    *handle = !strcmp(name, "libkernel_sys.sprx") ? 7 : 1;
    return !strcmp(name, "libkernel_web.sprx");
}
static intptr_t kernel_dynlib_dlsym(pid_t pid, uint32_t handle, const char *name)
{
    static const struct {
        const char *name;
        void *f;
    } all[] = {{"sceKernelGetCpuTemperature", fake_cpu_temp}, {"sceKernelGetSocSensorTemperature", fake_soc_temp},
               {"sceKernelGetCpuFrequency", fake_hz}, {"sceKernelGetSocClock", fake_clocks}, {"sceKernelGetCurrentFanDuty", fake_fan},
               {"sceKernelGetSocPowerConsumption", fake_power}, {"sceKernelGetCpuUsage", fake_threads}, {"sceKernelGetThreadName", fake_name}};
    (void)pid;
    for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]) && g_has; i++)
        if (!strcmp(name, all[i].name) && (handle == 7) == (i != 1)) /* one of them is only in the other library */
            return (intptr_t)all[i].f;
    return 0;
}
static void pass(double s, double idle)
{
    g_now += s;
    for (int i = 0; i < 8; i++)
        g_idle[i] += s * idle;
}

int main(void)
{
    static const host_stats nothing;
    host_stats s;
    g_has = 0, s = stats_read();
    CHECK(!memcmp(&s, &nothing, sizeof(s)) && g_logs == 8); /* a firmware without any of them */
    s = stats_read(), CHECK(g_logs == 8);                   /* said once */
    memset(&g_stats, 0, sizeof(g_stats)), g_has = 1;

    s = stats_read();
    CHECK(s.cpu_temp == 61 && s.gpu_temp == 66 && s.cpu_mhz == 3500 && s.gpu_mhz == 2230 && s.fan == 41 && s.watts == 160 && !s.cpu_load);
    CHECK(!s.memory && !s.memory_all && g_logs == 8);
    const int names = g_names;
    pass(1, 0.38), CHECK(stats_read().cpu_load == 62);
    pass(1.5, 0.9), CHECK(stats_read().cpu_load == 10 && g_names == names); /* the names are looked at once */
    pass(1, 0), CHECK(stats_read().cpu_load == 100);
    pass(1, 1.01), CHECK(stats_read().cpu_load == 1);
    g_idle[0] += 0.8, g_now += 1, CHECK(stats_read().cpu_load == 90); /* one core of eight had a rest */
    g_threads = 0, CHECK(!stats_read().cpu_load), g_threads = 12;

    g_cpu = -5, g_gpu = 9000, g_mhz = 0, g_hz = 12, g_duty = 5000, g_rail = 0; /* nonsense isn't shown */
    s = stats_read(), CHECK(!s.cpu_temp && !s.gpu_temp && !s.gpu_mhz && !s.cpu_mhz && !s.fan && !s.watts);
    g_cpu = 50, g_gpu = 50, g_mhz = 2000, g_hz = 3200000000, g_duty = 300, g_rail = 9000, g_fail = -1;
    s = stats_read(), CHECK(!memcmp(&s, &nothing, sizeof(s))); /* nor what a function that failed left there */
    printf("%d/%d checks passed\n", g_all - g_bad, g_all);
    return g_bad != 0;
}
