/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * The console's side of src/proc.h for a game in this process. As on firmware 14.x: memory that isn't
 * there reads as zeros. And the kernel's list of the game's memory changes while it is walked through,
 * so a question about it goes wrong now and then, and so does a change to it. The test has in_game(). */
#ifndef FAKE_PROC_H
#define FAKE_PROC_H

static int in_game(uint64_t at);
static int g_refuse_exec, g_wrong_turns;
static uint64_t g_exec_from, g_exec_size; /* what was made to run */

static int mdbg_copyout(pid_t pid, intptr_t at, void *out, size_t len)
{
    (void)pid;
    if (in_game((uint64_t)at) && in_game((uint64_t)at + len - 1))
        memcpy(out, (void *)at, len);
    else
        memset(out, 0, len);
    return 0;
}
static int kernel_get_vmem_protection(pid_t pid, intptr_t at, size_t len)
{
    static unsigned turn;
    (void)pid, (void)len;
    if (++turn % 23 == 0)
        return g_wrong_turns++, -1;
    return !in_game((uint64_t)at) ? -1 : (uint64_t)at - g_exec_from < g_exec_size ? 7 : 3;
}
static int kernel_mprotect(pid_t pid, intptr_t at, size_t len, int prot)
{
    static unsigned turn;
    (void)pid;
    if (g_refuse_exec || ++turn % 3)
        return g_wrong_turns++, -1;
    return g_exec_from = (uint64_t)at, g_exec_size = len, mprotect((void *)at, len, prot);
}

#include "../../src/proc.h"

#endif
