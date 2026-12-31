/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * klock.h: one kernel call at a time.
 *
 * The SDK reads and writes the kernel through a single pipe: a call first points the pipe at an address, then
 * reads or writes through it. Two threads doing that at once can swap addresses, and then one of them writes to
 * the other one's place in the kernel. mem8gb.h has a thread of its own beside the rest of the payload, so every
 * SDK call that uses the pipe takes this lock. mdbg_* are here too: they change the payload's rights through it.
 * Without that thread there is nothing to wait for, and g_klock_on leaves the lock alone.
 *
 * Include it after <ps5/kernel.h> and <ps5/mdbg.h>. test/core/test_klock.c tests it, and test/run_all.sh looks for
 * SDK calls that aren't here. */
#ifndef PORT_KLOCK_H
#define PORT_KLOCK_H
#ifndef HOST_TEST
#include <pthread.h>
#include <stdint.h>
#include <sys/types.h>

extern pthread_mutex_t g_klock; /* rdr2-60fps.c has both */
extern int g_klock_on;          /* set before the second thread starts, and left on */

#define KLOCKED(type, name, takes, gives)     \
    static inline type klocked_##name takes { \
        type r;                               \
        if (g_klock_on)                       \
            pthread_mutex_lock(&g_klock);     \
        r = name gives;                       \
        if (g_klock_on)                       \
            pthread_mutex_unlock(&g_klock);   \
        return r;                             \
    }
KLOCKED(int32_t, kernel_copyin, (const void *from, intptr_t to, size_t n), (from, to, n))
KLOCKED(int32_t, kernel_copyout, (intptr_t from, void *to, size_t n), (from, to, n))
KLOCKED(int, kernel_proc_copyin, (pid_t pid, const void *from, intptr_t to, size_t n), (pid, from, to, n))
KLOCKED(int, kernel_proc_copyout, (pid_t pid, intptr_t from, void *to, size_t n), (pid, from, to, n))
KLOCKED(intptr_t, kernel_get_proc, (pid_t pid), (pid))
KLOCKED(int, kernel_get_vmem_protection, (pid_t pid, intptr_t at, size_t n), (pid, at, n))
KLOCKED(int, kernel_mprotect, (pid_t pid, intptr_t at, size_t n, int prot), (pid, at, n, prot))
KLOCKED(int, kernel_dynlib_handle, (pid_t pid, const char *name, uint32_t *handle), (pid, name, handle))
KLOCKED(intptr_t, kernel_dynlib_dlsym, (pid_t pid, uint32_t handle, const char *name), (pid, handle, name))
KLOCKED(intptr_t, kernel_dynlib_mapbase_addr, (pid_t pid, uint32_t handle), (pid, handle))
KLOCKED(int, mdbg_copyin, (pid_t pid, const void *from, intptr_t to, size_t n), (pid, from, to, n))
KLOCKED(int, mdbg_copyout, (pid_t pid, intptr_t from, void *to, size_t n), (pid, from, to, n))
#define kernel_copyin klocked_kernel_copyin
#define kernel_copyout klocked_kernel_copyout
#define kernel_proc_copyin klocked_kernel_proc_copyin
#define kernel_proc_copyout klocked_kernel_proc_copyout
#define kernel_get_proc klocked_kernel_get_proc
#define kernel_get_vmem_protection klocked_kernel_get_vmem_protection
#define kernel_mprotect klocked_kernel_mprotect
#define kernel_dynlib_handle klocked_kernel_dynlib_handle
#define kernel_dynlib_dlsym klocked_kernel_dynlib_dlsym
#define kernel_dynlib_mapbase_addr klocked_kernel_dynlib_mapbase_addr
#define mdbg_copyin klocked_mdbg_copyin
#define mdbg_copyout klocked_mdbg_copyout
#endif
#endif
