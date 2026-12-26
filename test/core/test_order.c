/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * order.h's code, run as it is in the game: at its place, called from the game's own bytes. The
 * graphics chip is made up: one thread does the drawing's list, one the side work, and they wait for
 * each other through the same numbers in every frame, as in the 1.32 that froze on a console. */
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include "../../src/order.h"

static int g_ok, g_all;
#define CHECK(c) (g_all++, (c) ? (void)g_ok++ : (void)printf("FAIL line %d: %s\n", __LINE__, #c))

enum { IMAGE = 0x754c000, WORDS = 236, FRAMES = 400 };
static uint8_t *g_image;

/* ---- the made-up chip ---- */

static _Atomic uint32_t g_label, g_mark[2], g_drawn, g_dark, g_stuck; /* mark: the number a frame's drawing starts with, two in turn */
static _Atomic int g_lists, g_works, g_end;
static uint32_t *g_list[1024];
static int g_after; /* us the drawing goes on before it takes the answer: longer than a frame at 60 */
static uint64_t now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000 + (uint64_t)t.tv_nsec / 1000;
}
static int until(_Atomic uint32_t *at, uint32_t least) /* the chip waits; here it gives up when all is over */
{
    while (atomic_load(at) < least) {
        if (atomic_load(&g_end))
            return 0;
        usleep(5);
    }
    return 1;
}
static _Atomic int g_drawing; /* the frame that is being drawn */
static void *drawing(void *arg)
{
    (void)arg;
    for (int f = 0; f < FRAMES; f++) {
        while (atomic_load(&g_lists) <= f)
            if (atomic_load(&g_end))
                return 0;
            else
                usleep(5);
        const uint32_t *w = g_list[f];
        atomic_store(&g_drawing, f + 1);
        atomic_store((_Atomic uint32_t *)(uintptr_t)(w[25] | (uint64_t)(w[26] & 0xffff) << 32), w[27]);
        usleep(20);
        atomic_store(&g_label, 1); /* the side work can start */
        usleep((useconds_t)g_after);
        if (!until(&g_label, 2)) {
            atomic_fetch_add(&g_stuck, 1);
            return 0;
        }
        atomic_store(&g_label, 0);
        atomic_fetch_add(&g_drawn, 1);
    }
    return 0;
}
static void *beside(void *arg)
{
    (void)arg;
    for (int f = 0; f < FRAMES; f++) {
        while (atomic_load(&g_works) <= f)
            if (atomic_load(&g_end))
                return 0;
            else
                usleep(5);
        if (!until(&g_label, 1))
            return 0;
        atomic_fetch_add(&g_dark, atomic_load(&g_drawing) != f + 1); /* light for a frame that isn't there yet */
        atomic_store(&g_label, 2);
    }
    return 0;
}

/* ---- what the game's code calls ---- */

static struct {
    uint32_t count;
    const void *lists, *sizes, *a, *b;
} g_asked;
static int g_sleeps;
static _Atomic int g_quiet; /* the chip gets nothing: only what is asked counts */
static int submit(uint32_t count, uint32_t *const *lists, const uint32_t *sizes, const void *a, const void *b)
{
    g_asked.count = count, g_asked.lists = lists, g_asked.sizes = sizes, g_asked.a = a, g_asked.b = b;
    if (!atomic_load(&g_quiet)) {
        g_list[atomic_load(&g_lists)] = lists[0];
        atomic_fetch_add(&g_lists, 1);
    }
    return 7;
}
static uint32_t *g_sleep_writes, g_sleep_value;
static int g_sleep_after;
static int nap(uint32_t us)
{
    CHECK(us == 50);
    if (++g_sleeps == g_sleep_after && g_sleep_writes)
        *g_sleep_writes = g_sleep_value;
    if (!atomic_load(&g_quiet))
        usleep(us);
    return 0;
}

/* ---- the game ---- */

static void jump(uint32_t at, void *to) /* mov rax, to; jmp rax */
{
    uint8_t *p = g_image + at;
    p[0] = 0x48, p[1] = 0xb8, memcpy(p + 2, &to, 8), p[10] = 0xff, p[11] = 0xe0;
}
static void put_in(void)
{
    uint8_t code[ORDER_LEN], call[ORDER_CALL];
    order_build(code, call);
    memcpy(g_image + ORDER_CAVE, code, sizeof(code)), memcpy(g_image + ORDER_RVA, call, sizeof(call));
}
/* The bytes from "lea rcx" (7 before +32's five instructions) to the call, as the game runs them:
 * r12 is the entry with the list's address at +8 and its size at +16. */
typedef struct {
    uint64_t kind;
    uint32_t *list;
    uint32_t size, pad;
} entry;
static int hand_over(const entry *e)
{
    int got;
    uint64_t rbx = 0x1111, r14 = 0x2222, r15 = 0x3333;
    register const entry *r12 __asm__("r12") = e;
    __asm__ volatile("movq %1, %%rbx\n movq %2, %%r14\n movq %3, %%r15\n call *%4\n movq %%rbx, %1\n movq %%r14, %2\n movq %%r15, %3\n"
                     : "=a"(got), "+m"(rbx), "+m"(r14), "+m"(r15)
                     : "r"(g_image + ORDER_RVA - 25), "r"(r12)
                     : "rbx", "r14", "r15", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "memory", "cc", "xmm0", "xmm1");
    CHECK(rbx == 0x1111 && r14 == 0x2222 && r15 == 0x3333);
    return got;
}
/* the start of the list as the console had it */
static void list_of(uint32_t *w, const void *mark, uint32_t number)
{
    memset(w, 0, WORDS * 4);
    w[0] = 0xc00c1000, w[1] = 0x20474553, w[14] = 0xc0051000, w[21] = 0xc0002a00;
    w[23] = 0xc0044700, w[24] = 0x504, w[25] = (uint32_t)(uintptr_t)mark, w[26] = 0x20000000 | (uint32_t)((uintptr_t)mark >> 32);
    w[27] = number;
}

static uint32_t g_words[FRAMES][WORDS];
/* plays FRAMES frames, frame_us apart (0: each one when the last is done, as at 30 fps); how many the chip got through before nothing moved any more */
static uint32_t play(int frame_us)
{
    pthread_t a, b;
    atomic_store(&g_label, 0), atomic_store(&g_drawn, 0), atomic_store(&g_dark, 0), atomic_store(&g_stuck, 0), atomic_store(&g_lists, 0);
    atomic_store(&g_works, 0), atomic_store(&g_end, 0), atomic_store(&g_mark[0], 0), atomic_store(&g_mark[1], 0), atomic_store(&g_drawing, 0);
    pthread_create(&a, 0, drawing, 0), pthread_create(&b, 0, beside, 0);
    for (int f = 0; f < FRAMES && !atomic_load(&g_end); f++) {
        list_of(g_words[f], &g_mark[f & 1], (uint32_t)f + 1);
        const entry e = {0, g_words[f], WORDS * 4, 0};
        hand_over(&e);
        atomic_fetch_add(&g_works, 1); /* the side work comes right after it */
        while (!frame_us && atomic_load(&g_drawn) <= (uint32_t)f)
            usleep(5);
        usleep((useconds_t)frame_us);
        /* two frames ahead at most: the game waits for the number of the last but one */
        for (const uint64_t from = now_us(); f >= 2 && atomic_load(&g_mark[f & 1]) + 2 < (uint32_t)f + 1;)
            if (now_us() - from > 300000) {
                atomic_store(&g_end, 1);
                break;
            } else
                usleep(20);
    }
    for (uint32_t was = ~0u; !atomic_load(&g_end) && atomic_load(&g_drawn) < FRAMES && was != atomic_load(&g_drawn); usleep(200000))
        was = atomic_load(&g_drawn);
    atomic_store(&g_end, 1);
    pthread_join(a, 0), pthread_join(b, 0);
    return atomic_load(&g_drawn);
}

int main(void)
{
    g_image = mmap(0, IMAGE, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_ANON | MAP_PRIVATE | MAP_JIT, -1, 0);
    if (g_image == MAP_FAILED)
        return perror("mmap"), 1;
    pthread_jit_write_protect_np(0);
    jump(ORDER_SUBMIT, (void *)submit), jump(ORDER_SLEEP, (void *)nap);
    memcpy(g_image + ORDER_RVA - 32, ORDER_CTX, 64);
    g_image[ORDER_RVA + 5] = 0xc3; /* out again after the call */
    CHECK(g_image[ORDER_RVA - 25] == 0x48); /* lea rcx is where we come in */
    CHECK(ORDER_CAVE + ORDER_LEN <= 0x754b000 && ORDER_CAVE % 16 == 0);

    /* without it: every frame's side work is there before the last frame is done. Here the next frame's
     * frees the one before, so it stops only when no more come; the console's stopped at any time. */
    g_after = 900;
    const uint32_t stock = play(300);
    CHECK(stock < FRAMES && atomic_load(&g_stuck));
    CHECK(atomic_load(&g_dark) >= 1);
    printf("as it is: stopped after %u of %d frames, %u of them lit too early\n", stock, FRAMES, atomic_load(&g_dark));
    /* and when each frame is done before the next, as at 30 fps, it doesn't */
    g_after = 100;
    CHECK(play(0) == FRAMES && !atomic_load(&g_dark));

    put_in();
    for (int slow = 100; slow <= 900; slow += 400) {
        g_after = slow, g_sleeps = 0;
        const uint32_t with = play(300);
        CHECK(with == FRAMES && !atomic_load(&g_dark) && !atomic_load(&g_stuck));
        printf("with frame order, drawing %d us: %u of %d frames, %u lit too early, %d naps\n", slow, with, FRAMES, atomic_load(&g_dark), g_sleeps);
    }

    /* the call itself */
    atomic_store(&g_quiet, 1);
    static uint32_t mark, w[WORDS];
    const entry e = {0, w, sizeof(w), 0};
    #define ASK (g_sleeps = 0, hand_over(&e))
    list_of(w, &mark, 1000);
    mark = 998, g_sleep_writes = &mark, g_sleep_value = 1000, g_sleep_after = 5;
    ASK;
    CHECK(g_sleeps == 5 && g_asked.count == 1 && g_asked.lists == &e.list && g_asked.sizes == &e.size && g_asked.a == g_asked.b);
    mark = 1000, ASK, CHECK(!g_sleeps);
    mark = 1002, ASK, CHECK(!g_sleeps); /* already past it */
    mark = 0xfffffffe, list_of(w, &mark, 1), g_sleep_value = 1, ASK, CHECK(g_sleeps == 5); /* over the end */
    g_sleep_writes = 0, mark = 0, list_of(w, &mark, 9), ASK, CHECK(g_sleeps == 20000);     /* a second at most */
    /* lists without such a number at their start: straight on, and nothing outside them is read */
    list_of(w, &mark, 9), w[24] = 0x528, ASK, CHECK(!g_sleeps);
    list_of(w, &mark, 9), w[26] = 0x40000000 | (w[26] & 0xffff), ASK, CHECK(!g_sleeps);
    list_of(w, &mark, 9), w[23] = 0x80000000, ASK, CHECK(!g_sleeps);
    memset(w, 0, sizeof(w)), ASK, CHECK(!g_sleeps);
    for (uint32_t i = 0; i < WORDS; i++)
        w[i] = 0xffff1000; /* a command that says it is longer than the list */
    ASK, CHECK(!g_sleeps);
    const long page = sysconf(_SC_PAGESIZE);
    uint8_t *edge = mmap(0, (size_t)page * 2, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    mprotect(edge + page, (size_t)page, PROT_NONE);
    for (uint32_t n = 0; n <= 40; n++) { /* right before memory that isn't there */
        uint32_t *at = (uint32_t *)(edge + page) - n, full[WORDS];
        list_of(full, &mark, 9), memcpy(at, full, n * 4);
        const entry s = {0, at, n * 4, 0};
        g_sleep_writes = &mark, g_sleep_value = 9, g_sleep_after = 1, mark = 0, g_sleeps = 0, hand_over(&s);
        CHECK(g_sleeps == (n >= 29) || (n == 28 && g_sleeps <= 1));
    }
    printf("%d/%d checks passed\n", g_ok, g_all);
    return g_ok != g_all;
}
