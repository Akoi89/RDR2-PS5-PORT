/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * klock.h with two threads on a stand-in for the SDK, which points one pipe at an address and then uses it. Without
 * the lock the same two threads have to hit each other's places, or this test would prove nothing. */
#include <sched.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <sys/types.h>

/* the SDK's, as <ps5/kernel.h> and <ps5/mdbg.h> have them */
int32_t kernel_copyin(const void *from, intptr_t to, size_t n);
int32_t kernel_copyout(intptr_t from, void *to, size_t n);
int kernel_proc_copyin(pid_t pid, const void *from, intptr_t to, size_t n);
int kernel_proc_copyout(pid_t pid, intptr_t from, void *to, size_t n);
intptr_t kernel_get_proc(pid_t pid);
int kernel_get_vmem_protection(pid_t pid, intptr_t at, size_t n);
int kernel_mprotect(pid_t pid, intptr_t at, size_t n, int prot);
int kernel_dynlib_handle(pid_t pid, const char *name, uint32_t *handle);
intptr_t kernel_dynlib_dlsym(pid_t pid, uint32_t handle, const char *name);
intptr_t kernel_dynlib_mapbase_addr(pid_t pid, uint32_t handle);
int mdbg_copyin(pid_t pid, const void *from, intptr_t to, size_t n);
int mdbg_copyout(pid_t pid, intptr_t from, void *to, size_t n);
#include "../../src/klock.h"

pthread_mutex_t g_klock = PTHREAD_MUTEX_INITIALIZER;
int g_klock_on;
static volatile uintptr_t g_pipe;
static uint64_t g_place[2][2]; /* where each thread writes, and what it reads */
static unsigned g_wrong;

static int through(uintptr_t at, void *mine, size_t n, int write) {
    g_pipe = at;
    sched_yield();
    if (write)
        memcpy((void *)g_pipe, mine, n);
    else
        memcpy(mine, (void *)g_pipe, n);
    return 0;
}
#undef kernel_copyin
#undef kernel_copyout
#undef mdbg_copyin
#undef mdbg_copyout
int32_t kernel_copyin(const void *from, intptr_t to, size_t n) { return through((uintptr_t)to, (void *)(uintptr_t)from, n, 1); }
int32_t kernel_copyout(intptr_t from, void *to, size_t n) { return through((uintptr_t)from, to, n, 0); }
int mdbg_copyin(pid_t pid, const void *from, intptr_t to, size_t n) { return (void)pid, through((uintptr_t)to, (void *)(uintptr_t)from, n, 1); }
int mdbg_copyout(pid_t pid, intptr_t from, void *to, size_t n) { return (void)pid, through((uintptr_t)from, to, n, 0); }

static void *worker(void *arg) {
    const uint64_t me = (uint64_t)(uintptr_t)arg;
    unsigned wrong = 0;
    for (uint64_t i = 1; i <= 50000; i++) {
        uint64_t v = me << 32 | i, back = 0;
        intptr_t at = (intptr_t)&g_place[me][0];
        /* one thread as the game's patches do it, the other as the 8 GiB thread does */
        me ? klocked_mdbg_copyin(1, &v, at, 8) : klocked_kernel_copyin(&v, at, 8);
        me ? klocked_mdbg_copyout(1, at, &back, 8) : klocked_kernel_copyout(at, &back, 8);
        wrong += back != v;
    }
    __atomic_add_fetch(&g_wrong, wrong, __ATOMIC_SEQ_CST);
    return NULL;
}
static unsigned both(int locked) {
    pthread_t t[2];
    g_klock_on = locked, g_wrong = 0;
    for (uintptr_t i = 0; i < 2; i++)
        pthread_create(&t[i], NULL, worker, (void *)i);
    for (int i = 0; i < 2; i++)
        pthread_join(t[i], NULL);
    return g_wrong;
}
int main(void) {
    unsigned without = both(0), with = both(1);
    int good = (without > 0) + (with == 0);
    printf("wrong places: %u without the lock, %u with it\n%d/2 checks passed\n", without, with, good);
    if (good != 2)
        puts("FAIL");
    return good != 2;
}
