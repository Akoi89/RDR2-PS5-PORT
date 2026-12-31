/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * mem8gb_dev.h: the console side of mem8gb.h. The kernel and SDK calls NeoEnabler's headers make, under the
 * names they use there. The Mac test never includes this file: test/core/test_mem8gb.c defines MEM8GB_SIM and
 * mem8gb_sim.h stands in for it. */
#ifndef PORT_MEM8GB_DEV_H
#define PORT_MEM8GB_DEV_H

#ifdef HOST_TEST
/* The payload's own host tests (test/run_tests.py and the others) run the real rdr2-60fps.c on a Mac with
 * -DHOST_TEST and the SDK stand-ins in test/stub. There the 8 GiB setting is always off (settings.ini has no
 * mem8gb= or mem8gb=0, and mem8gb_available() is false), so these are only what the code references: a firmware
 * the tables do not cover, no games, and a short stand-in for the time-stamp counter. The simulated console that
 * does drive the whole path is test/core/test_mem8gb.c (MEM8GB_SIM). */
static pid_t mem8gb_find_proc(const char *name) { (void)name; return -1; }
static int mb_games(void) { return -1; }
static uint32_t mem8gb_fw_raw(void) { return 0; }
static uint64_t mem8gb_cycles(void) { return 4800000000ULL; }
static unsigned mem8gb_usleep(unsigned u) { (void)u; return 0; }
#define usleep mem8gb_usleep
static void mem8gb_pause(void) {}
typedef struct { unsigned long mapbase, mapsize, textsize, eh_frame_hdr; } dynlib_obj_t;
static int kernel_dynlib_obj(pid_t pid, uint32_t handle, dynlib_obj_t *obj)
{
    (void)pid, (void)handle, (void)obj;
    return -1;
}
static intptr_t kernel_copyin(const void *from, intptr_t to, size_t n)
{
    (void)from, (void)to, (void)n;
    return -1;
}
static int32_t kernel_copyout(intptr_t from, void *to, size_t n)
{
    (void)from, (void)to, (void)n;
    return -1;
}
#define KERNEL_ADDRESS_DATA_BASE (intptr_t)0
static int kernel_proc_copyout(pid_t pid, uint64_t addr, void *buf, size_t n)
{
    (void)pid, (void)addr, (void)buf, (void)n;
    return -1;
}
static int kernel_proc_copyin(pid_t pid, const void *buf, uint64_t addr, size_t n)
{
    (void)pid, (void)buf, (void)addr, (void)n;
    return -1;
}
/* the vendored shellcore_suspend.h reads the PS5 SDK's struct kinfo_proc; the Mac's sysctl.h has its own, with
 * other fields. The 8 GiB path never runs here; this gives it the SDK's field names (all zero: no process found) */
struct mem8gb_kinfo_proc { int ki_structsize; pid_t ki_pid; char ki_stat; char ki_comm[20]; };
#define kinfo_proc mem8gb_kinfo_proc
#ifndef KERN_PROC_PROC
#define KERN_PROC_PROC 8
#endif
#else

static pid_t mem8gb_find_proc(const char *name)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    size_t n = 0;
    pid_t found = -1;
    unsigned char *buf;
    if (sysctl(mib, 4, NULL, &n, NULL, 0) || !n || n > 32 * 1024 * 1024)
        return -1;
    if (!(buf = malloc(n)))
        return -1;
    if (!sysctl(mib, 4, buf, &n, NULL, 0)) {
        size_t off;
        for (off = 0; off + sizeof(struct kinfo_proc) <= n;) {
            struct kinfo_proc *k = (struct kinfo_proc *)(buf + off);
            if (k->ki_structsize < (int)sizeof(*k) || (size_t)k->ki_structsize > n - off)
                break;
            if (!strncmp(k->ki_comm, name, sizeof(k->ki_comm)))
                found = k->ki_pid;
            off += (size_t)k->ki_structsize;
        }
    }
    free(buf);
    return found;
}

/* how many games are open, as NeoEnabler's mb_games counts them */
static int mb_games(void)
{
    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    size_t n = 0;
    int count = 0;
    unsigned char *buf;
    if (sysctl(mib, 4, NULL, &n, NULL, 0) || !n || n > 32 * 1024 * 1024)
        return -1;
    if (!(buf = malloc(n)))
        return -1;
    if (sysctl(mib, 4, buf, &n, NULL, 0))
        count = -1;
    else {
        size_t off;
        for (off = 0; off + sizeof(struct kinfo_proc) <= n;) {
            struct kinfo_proc *k = (struct kinfo_proc *)(buf + off);
            if (k->ki_structsize < (int)sizeof(*k) || (size_t)k->ki_structsize > n - off) {
                count = -1;
                break;
            }
            if (!strncmp(k->ki_comm, "eboot.bin", sizeof(k->ki_comm)) || !strncmp(k->ki_comm, "eboot2.bin", sizeof(k->ki_comm)))
                count++;
            off += (size_t)k->ki_structsize;
        }
    }
    free(buf);
    return count;
}

/* the raw firmware word the tables are keyed by (machdep.upd_version: 0x14230000), as NeoEnabler's
 * fw_raw_version; kernel_get_fw_version() is different on 14.x and is not used for the tables */
static uint32_t mem8gb_fw_raw(void)
{
    static uint32_t cached;
    if (!cached) {
        uint32_t raw = 0;
        size_t n = sizeof(raw);
        if (!sysctlbyname("machdep.upd_version", &raw, &n, NULL, 0) && n == sizeof(raw) && raw)
            cached = raw;
    }
    return cached;
}

/* the hook's wait budget: 3 s of the time-stamp counter, measured the way NeoEnabler's manager measures it */
static uint64_t mem8gb_cycles(void)
{
    struct timespec a, c;
    uint32_t lo, hi;
    uint64_t t0, t1;
    double sec;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    t0 = ((uint64_t)hi << 32) | lo;
    clock_gettime(CLOCK_MONOTONIC, &a);
    usleep(100000);
    clock_gettime(CLOCK_MONOTONIC, &c);
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    t1 = ((uint64_t)hi << 32) | lo;
    sec = (double)(c.tv_sec - a.tv_sec) + (double)(c.tv_nsec - a.tv_nsec) / 1e9;
    return (uint64_t)((sec > 0.05 && t1 > t0 ? (double)(t1 - t0) / sec : 1600000000.0) * 3.0);
}

static void mem8gb_pause(void)
{
    struct timespec t = {0, 500000000L};
    nanosleep(&t, NULL);
}

/* dynlib_obj: the kernel's module record as the SDK lays it out (NeoEnabler src/dynlib.h; the SDK header has the
 * fields the hook reads: mapbase, mapsize, textsize, eh_frame_hdr). kernel_dynlib_obj is the SDK call the hook uses
 * for it; the same fixed-size kernel object, copied verbatim. */
typedef struct {
    unsigned long next, path, unknown0[2];
    unsigned int refcount;
    unsigned long handle;
    unsigned long mapbase, mapsize, textsize;
    unsigned long database, datasize;
    unsigned long unknown1, unknown1size;
    unsigned long entry, unknown2, vaddrbase;
    unsigned int tlsindex;
    unsigned long tlsinit, tlsinitsize, tlssize, tlsoffset, tlsalign;
    unsigned long pltgot;
    unsigned long unknown3[6];
    unsigned long init, fini;
    unsigned long eh_frame_hdr, eh_frame_hdr_size;
    unsigned long eh_frame, eh_frame_size;
    int status, flags;
    unsigned long unknown4[5];
    unsigned long dynsec;
    unsigned long unknown5[6];
} dynlib_obj_t;
_Static_assert(sizeof(dynlib_obj_t) == 0x180, "dynlib_obj size");
_Static_assert(__builtin_offsetof(dynlib_obj_t, mapbase) == 0x30, "dynlib_obj mapbase");
_Static_assert(__builtin_offsetof(dynlib_obj_t, eh_frame_hdr) == 0xf8, "dynlib_obj eh_frame_hdr");
int kernel_dynlib_obj(pid_t pid, uint32_t handle, dynlib_obj_t *obj);
KLOCKED(int, kernel_dynlib_obj, (pid_t pid, uint32_t handle, dynlib_obj_t *obj), (pid, handle, obj)) /* klock.h */
#define kernel_dynlib_obj klocked_kernel_dynlib_obj
#endif /* HOST_TEST */
#endif
