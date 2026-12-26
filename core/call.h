/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * call.h: calling the game's script functions; natives.h has one C function for each. How 1.32 takes
 * the arguments was published in ricardoofnl/cowboy-menu; the room behind them is the engine's, for
 * results given by pointer. */
#ifndef PORT_CALL_H
#define PORT_CALL_H

#include "host.h"

typedef union {
    uint64_t u;
    int64_t i;
    float f;
    const void *p;
} slot;

typedef struct {
    float x, y, z;
} vec3;
typedef struct { /* one the game writes through a pointer: each number has 8 bytes */
    slot x, y, z;
} game_vec;

/* A place given by pointer isn't written there: the game leaves it in here, and whoever called copies it. */
typedef struct {
    slot *ret;
    uint32_t count, pad;
    slot *args;
    uint32_t places, pad2;
    game_vec *place[4];
    float at[4][4];
    uint64_t more[13];
} call_ctx;
_Static_assert(__builtin_offsetof(call_ctx, place) == 0x20 && __builtin_offsetof(call_ctx, at) == 0x40, "as the game has it");

static core_host *g_host;

static int has(int fn) { return g_host->fn[fn] != 0; }

/* A function this version doesn't have does nothing and gives 0. `args` has 16 slots, for a function
 * that writes into them. */
static slot *call_n(slot ret[4], int fn, uint32_t n, slot *args)
{
    call_ctx ctx = {.ret = ret, .count = n, .args = args};
    for (int i = 0; i < 4; i++)
        ret[i].u = 0;
    if (g_host->fn[fn])
        ((void (*)(call_ctx *))g_host->fn[fn])(&ctx);
    for (uint32_t i = 0; i < ctx.places && i < 4; i++)
        ctx.place[i]->x.f = ctx.at[i][0], ctx.place[i]->y.f = ctx.at[i][1], ctx.place[i]->z.f = ctx.at[i][2];
    return ret;
}

static inline slot arg_i(int64_t v) { return (slot){.i = v}; }
static inline slot arg_u(uint32_t v) { return (slot){.u = v}; }
static inline slot arg_f(float v)
{
    slot s = {0};
    s.f = v;
    return s;
}
static inline slot arg_p(const void *v) { return (slot){.p = v}; }

#define NATIVE static __attribute__((unused, noinline))

#endif
