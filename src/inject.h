/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * inject.h: ways into the running game, and the core (core/core.c) through one of them. The game's own
 * thread asks for the memory once, as in jamesst20/OpenLeonidaMenu; the payload copies the core there
 * and points GET_PLAYER_PED at it. From then on it only listens for the core's packets and doesn't look
 * into the game again, so nothing of ours is in its way when it closes.
 *
 * Part of rdr2-60fps.c, which has proc_read, proc_write, proc_mapped, all_zero and logmsg. */
#ifndef PORT_INJECT_H
#define PORT_INJECT_H

#include <stddef.h>
#include "../core/host.h"
#include <core_image.h> /* the one of this build: a test has its own */

/* where the game's functions are in the image; find.h makes sure of it */
#ifndef FAKE_GAME /* test/core/test_game.c has places for all of them */
static uint32_t FN_PLACE[F_COUNT] = {
#define FN(name, place, hash) [F_##name] = place,
#include "../core/functions.h"
#undef FN
};
#endif
#include "find.h"

/* How GET_PLAYER_PED begins in 1.32. It reads from a place counted from its own, so another build differs. */
static const uint8_t INJ_START[32] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x56, 0x53, 0x49, 0x89, 0xfe, 0x49, 0x8b, 0x46, 0x10, 0x8b, 0x00,
                                      0x3d, 0xff, 0x00, 0x00, 0x00, 0x75, 0x4a, 0x48, 0x8b, 0x05, 0x2a, 0x15, 0x2e, 0x06, 0x31, 0xdb};
/* In the zero tail of the game's code, after the places GoldHEN's cheats use and before our own
 * graphics settings (GFX_CAVE): room for each way in. +0 the jump, whose target can be changed in one
 * write; +0x10 the start of the game's function, moved; +0x50 the code that asks for memory. */
#define INJ_CAVE 0x7548800u
#define INJ_MOVED 0x10u
#define INJ_ASK 0x50u
#define INJ_LEN 0x180u
#define INJ_PAGE 0x4000u
static uint64_t g_core_at; /* where the core is, once it is in */
#define INJ_PAGES(size) (((size) + INJ_PAGE - 1) / INJ_PAGE * INJ_PAGE)
#define INJ_SIZE INJ_PAGES(CORE_SIZE)

/* A way into the game: one of its functions, whose start we know, and what comes in there. */
typedef struct {
    const char *name;
    uint32_t place, cave;
    const uint8_t *start; /* its first 32 bytes */
    uint64_t size;        /* the memory it asks for */
    int holds;            /* the thread that got the memory waits until ours is in, 3 s at most */
} inj_way;
typedef struct {
    uint64_t at, moved; /* the memory; the function without us */
    uint8_t code[32];
} inj_in;

/* The length of the instruction at `c`, for what a function begins with; 0 = one it doesn't know.
 * `rel`: where it has a distance from its own end, or 0. */
static unsigned inj_length(const uint8_t *c, unsigned *rel) {
    unsigned n = 0, wide = 0, imm = 0;
    *rel = 0;
    if (c[n] == 0xf3 || c[n] == 0xf2 || c[n] == 0x66)
        n++;
    if ((c[n] & 0xf0) == 0x40)
        wide = c[n++] & 8;
    if (c[n] >= 0x50 && c[n] <= 0x5f) /* push, pop */
        return n + 1;
    if (c[n] == 0x90)
        return n + 1;
    if (c[n] >= 0xb8 && c[n] <= 0xbf) /* mov r, number */
        return n + 1 + (wide ? 8 : 4);
    if (c[n] == 0xe8) { /* call */
        *rel = n + 1;
        return n + 5;
    }
    switch (c[n++]) {
    case 0x01: case 0x03: case 0x09: case 0x0b: case 0x21: case 0x23: case 0x29: case 0x2b: case 0x31: case 0x33:
    case 0x39: case 0x3b: case 0x63: case 0x84: case 0x85: case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8d:
        break;
    case 0x80: case 0x83: case 0xc6:
        imm = 1;
        break;
    case 0x81: case 0xc7:
        imm = 4;
        break;
    case 0x0f: /* movups, movaps, cvt.., xorps, movzx, movsx, mov xmm */
        if (!strchr("\x10\x11\x28\x29\x2a\x57\x6e\x7e\xb6\xb7\xbe\xbf\xef", c[n]) || !c[n])
            return 0;
        n++;
        break;
    default:
        return 0;
    }
    const uint8_t modrm = c[n++], mod = modrm >> 6, rm = modrm & 7;
    if (mod != 3 && rm == 4) { /* another byte says how the address is made */
        if (mod == 0 && (c[n] & 7) == 5)
            n += 4;
        n++;
    }
    if (mod == 0 && rm == 5)
        *rel = n, n += 4;
    n += mod == 1 ? 1 : mod == 2 ? 4 : 0;
    return n + imm;
}

/* Moves whole instructions, at least 5 bytes, from `from` to `to`, and a jump to what follows them.
 * Gives how many bytes `out` got, and how many were moved; 0 = can't be done. */
static unsigned inj_move(const uint8_t *code, uint64_t from, uint64_t to, uint8_t out[64], unsigned *moved) {
    unsigned n = 0;
    while (n < 5) {
        unsigned rel, len = inj_length(code + n, &rel);
        if (!len)
            return 0;
        memcpy(out + n, code + n, len);
        if (rel) { /* the same place, seen from the new one */
            int32_t d;
            memcpy(&d, code + n + rel, 4);
            const int64_t far = (int64_t)d + (int64_t)(from - to);
            if (far != (int32_t)far)
                return 0;
            d = (int32_t)far;
            memcpy(out + n + rel, &d, 4);
        }
        n += len;
    }
    const uint64_t rest = from + n;
    *moved = n;
    memcpy(out + n, "\xff\x25\x00\x00\x00\x00", 6); /* jmp [the 8 bytes after this] */
    memcpy(out + n + 6, &rest, 8);
    return n + 14;
}

/* What the function does until the memory is there: mmap(hint, size). At another place than the hint it
 * is given back, so many calls take no more than one. All of it is touched, the first page last: that
 * is where the payload looks. What the function was called with is kept. */
static unsigned inj_ask(uint8_t out[INJ_LEN - INJ_ASK], uint64_t gate, uint64_t hint, uint64_t size, uint64_t map, uint64_t unmap,
                        uint64_t moved, uint64_t nap) {
    unsigned n = 0, other, again, end[4], ends = 0, i;
#define PUT(...) do { const uint8_t b[] = {__VA_ARGS__}; memcpy(out + n, b, sizeof(b)), n += sizeof(b); } while (0)
#define PUT8(v) do { const uint64_t b = (v); memcpy(out + n, &b, 8), n += 8; } while (0)
    PUT(0x57, 0x56, 0x52, 0x51, 0x41, 0x50, 0x41, 0x51, 0x53); /* push rdi, rsi, rdx, rcx, r8, r9, rbx: the stack is even */
    PUT(0x48, 0xbf); PUT8(hint);                   /* mov rdi, hint */
    PUT(0x48, 0xbe); PUT8(size);                   /* mov rsi, size */
    PUT(0xba, 3, 0, 0, 0);                         /* mov edx, read and write */
    PUT(0xb9, 0x02, 0x10, 0, 0);                   /* mov ecx, private and anonymous */
    PUT(0x49, 0xc7, 0xc0, 0xff, 0xff, 0xff, 0xff); /* mov r8, -1 */
    PUT(0x45, 0x31, 0xc9);                         /* xor r9d, r9d */
    PUT(0x48, 0xb8); PUT8(map); PUT(0xff, 0xd0);   /* call mmap */
    PUT(0x48, 0xb9); PUT8(hint);                   /* mov rcx, hint */
    PUT(0x48, 0xbe); PUT8(size);                   /* mov rsi, size */
    PUT(0x48, 0x39, 0xc8);                         /* cmp rax, rcx */
    PUT(0x75, 0); other = n;                       /* jne other */
    PUT(0x48, 0x8d, 0x14, 0x30);                   /* lea rdx, [rax + rsi] */
    PUT(0x48, 0x81, 0xea, 0, 0x40, 0, 0);          /* page: sub rdx, 0x4000 */
    PUT(0x48, 0x89, 0x02);                         /* mov [rdx], rax */
    PUT(0x48, 0x39, 0xc2);                         /* cmp rdx, rax */
    PUT(0x77, 0xf1);                               /* ja page */
    if (nap) {                                     /* ours changes where the gate leads when it is in */
        PUT(0xbb, 0xb8, 0x0b, 0, 0);               /* mov ebx, 3000 */
        again = n;
        PUT(0xbf, 0xe8, 0x03, 0, 0);               /* again: mov edi, 1000 */
        PUT(0x48, 0xb8); PUT8(nap); PUT(0xff, 0xd0); /* call usleep */
        PUT(0x48, 0xa1); PUT8(gate);               /* mov rax, [gate] */
        PUT(0x48, 0xb9); PUT8(gate - 8 + INJ_ASK); /* mov rcx, this code */
        PUT(0x49, 0x89, 0xc3);                     /* mov r11, rax */
        PUT(0x48, 0x39, 0xc8);                     /* cmp rax, rcx */
        PUT(0x75, 0); end[ends++] = n;             /* jne in */
        PUT(0xff, 0xcb);                           /* dec ebx */
        PUT(0x75, 0); out[n - 1] = (uint8_t)(again - n); /* jnz again */
    }
    PUT(0xeb, 0); i = n;                           /* jmp end */
    out[other - 1] = (uint8_t)(n - other);
    PUT(0x48, 0x3d, 0, 0xf0, 0xff, 0xff);          /* other: cmp rax, -4096 */
    PUT(0x73, 0); again = n;                       /* jae end: it was refused */
    PUT(0x48, 0x89, 0xc7);                         /* mov rdi, rax */
    PUT(0x48, 0xb8); PUT8(unmap); PUT(0xff, 0xd0); /* call munmap */
    out[i - 1] = (uint8_t)(n - i);
    out[again - 1] = (uint8_t)(n - again);
    PUT(0x49, 0xbb); PUT8(moved);                  /* end: mov r11, the function itself */
    while (ends)
        ends--, out[end[ends] - 1] = (uint8_t)(n - end[ends]); /* in: r11 is ours */
    PUT(0x5b, 0x41, 0x59, 0x41, 0x58, 0x59, 0x5a, 0x5e, 0x5f); /* pop them all */
    PUT(0x41, 0xff, 0xe3);                         /* jmp r11 */
#undef PUT
#undef PUT8
    return n;
}

static int inj_put(uint32_t pid, uint64_t at, const void *data, uint32_t len) {
    uint8_t back[256];
    uint32_t done, n;
    for (done = 0; done < len; done += n) {
        n = len - done < sizeof(back) ? len - done : sizeof(back);
        if (proc_write(pid, at + done, (const uint8_t *)data + done, n) || proc_read(pid, at + done, back, n) ||
            memcmp(back, (const uint8_t *)data + done, n))
            return -1;
    }
    return 0;
}

static uint64_t inj_symbol(uint32_t pid, const char *const *libraries, const char *name) {
    uint32_t handle;
    for (; *libraries; libraries++) {
        intptr_t at;
        if (!kernel_dynlib_handle((pid_t)pid, *libraries, &handle) &&
            (at = kernel_dynlib_dlsym((pid_t)pid, handle, name)) > 0)
            return (uint64_t)at;
    }
    logmsg("WARN", "the game has no %s", name);
    return 0;
}

static const char *const INJ_KERNEL[] = {"libkernel.sprx", "libkernel_sys.sprx", "libkernel_web.sprx", NULL};

/* The core's table, with the addresses it needs in this process. */
static void inj_table(uint32_t pid, uint64_t base, uint64_t moved, core_host *h) {
    const char *const *const kernel = INJ_KERNEL;
    static const char *const pad[] = {"libScePad.sprx", NULL}, *const user[] = {"libSceUserService.sprx", NULL};
    static const char *const video[] = {"libSceVideoOut.sprx", NULL};
    unsigned i;
    for (i = 0; i < F_COUNT; i++)
        h->fn[i] = FN_PLACE[i] ? base + FN_PLACE[i] : 0;
    h->numbers = base + 0x940f7b8, h->numbers_here = base + 0x940f9b8; /* published in ricardoofnl/cowboy-menu */
    h->script = (const uint64_t *)(uintptr_t)(base + 0x9410488); /* these two: REQUEST_NAMED_PTFX_ASSET reads them */
    h->effects = (const struct effects_of *const *)(uintptr_t)(base + 0x8929e50);
    h->screen = (const int32_t *)(uintptr_t)(base + 0x91c09f0); /* read right before the 60 fps patch's place */
    h->wide = (const uint32_t *)(uintptr_t)(base + 0x83ec41c);  /* RES_SIZES_RVA's final width */
#define SYMBOL(field, libraries, name) (h->field = (__typeof__(h->field))(uintptr_t)inj_symbol(pid, libraries, name))
    h->original = (void (*)(void *))(uintptr_t)moved;
    SYMBOL(time_us, kernel, "sceKernelGetProcessTime");
    SYMBOL(socket, kernel, "socket");
    SYMBOL(sendto, kernel, "sendto");
    SYMBOL(user, user, "sceUserServiceGetInitialUser");
    SYMBOL(pad_handle, pad, "scePadGetHandle");
    SYMBOL(pad_read, pad, "scePadReadState");
    SYMBOL(pad_trigger, pad, "scePadSetTriggerEffect");
    SYMBOL(pad_light, pad, "scePadSetLightBar");
    SYMBOL(flip_rate, video, "sceVideoOutSetFlipRate");
    SYMBOL(flip_status, video, "sceVideoOutGetFlipStatus");
#undef SYMBOL
}

/* A jump at the start of the function to `cave`, and there one on to `target`; the start itself goes
 * to `cave` + INJ_MOVED. */
static int inj_jump(uint32_t pid, uint64_t site, uint64_t cave, uint64_t target) {
    uint8_t jump[5] = {0xe9}, gate[16] = {0xff, 0x25, 2, 0, 0, 0, 0x0f, 0x0b};
    const int32_t d = (int32_t)(cave - (site + 5));
    memcpy(gate + 8, &target, 8);
    memcpy(jump + 1, &d, 4);
    return inj_put(pid, cave, gate, sizeof(gate)) || inj_put(pid, site, jump, sizeof(jump));
}
/* The game as it was: first the way in, then what a thread could still be in. */
static void inj_undo(uint32_t pid, uint64_t base, const inj_way *w, const inj_in *in) {
    uint8_t zero[INJ_LEN] = {0};
    inj_put(pid, base + w->place, in->code, 5);
    usleep(50000);
    inj_put(pid, base + w->cave, zero, sizeof(zero));
}
/* Is the function there, and nobody in it yet? Moves its start into the cave. */
static const char *inj_look(uint32_t pid, uint64_t base, const inj_way *w, inj_in *in) {
    uint8_t out[64], zero[INJ_LEN];
    unsigned n, taken;
    in->moved = base + w->cave + INJ_MOVED;
    if (proc_read(pid, base + w->place, in->code, sizeof(in->code)) || proc_read(pid, base + w->cave, zero, sizeof(zero)))
        return "the game's code can't be read";
    if (in->code[0] == 0xe9 || in->code[0] == 0xff || !all_zero(zero, sizeof(zero)))
        return "another menu is in the game already";
    if (memcmp(in->code, w->start, sizeof(in->code)))
        return "this isn't the 1.32 this port was made for";
    n = inj_move(in->code, base + w->place, in->moved, out, &taken);
    if (!n || n > INJ_ASK - INJ_MOVED)
        return "the start of the function is unknown code";
    if (inj_put(pid, in->moved, out, n)) {
        inj_undo(pid, base, w, in);
        return "the game's code can't be written";
    }
    return NULL;
}
/* Has the game ask for the memory, and waits until it is there. `waiting`: asked now and then while it
 * isn't; 0 = give up, -1 = the game was closed. */
static const char *inj_memory(uint32_t pid, uint64_t base, const inj_way *w, inj_in *in, int (*waiting)(uint32_t pid)) {
    const uint64_t cave = base + w->cave, target = cave + INJ_ASK;
    const uint64_t map = inj_symbol(pid, INJ_KERNEL, "mmap"), unmap = inj_symbol(pid, INJ_KERNEL, "munmap");
    const uint64_t nap = w->holds ? inj_symbol(pid, INJ_KERNEL, "sceKernelUsleep") : 0;
    uint8_t out[INJ_LEN - INJ_ASK];
    uint64_t hint, got = 0;
    unsigned n, i;
    int go = 1;
    if (!map || !unmap || (w->holds && !nap)) {
        inj_undo(pid, base, w, in);
        return "a system function is missing";
    }
    for (hint = (base + 0x20000000u) & ~0xffffffull, i = 0; i < 1024; i++, hint += 0x1000000u)
        if (!proc_mapped(pid, hint, 1) && !proc_mapped(pid, hint + w->size - 1, 1) && !proc_mapped(pid, hint + w->size / 2, 1))
            break;
    n = inj_ask(out, cave + 8, hint, w->size, map, unmap, in->moved, nap);
    if (inj_put(pid, target, out, n) || inj_jump(pid, base + w->place, cave, target)) {
        inj_undo(pid, base, w, in);
        return "the game's code can't be written";
    }
    while (got != hint) {
        usleep(w->holds ? 1000 : 10000);
        if (!proc_mapped(pid, hint, 8) || proc_read(pid, hint, (uint8_t *)&got, 8))
            got = 0;
        if (got != hint && (go = waiting(pid)) <= 0) {
            if (go < 0) /* its memory is on its way out: hands off */
                return "the game was closed";
            inj_undo(pid, base, w, in);
            return "the game never came by";
        }
    }
    logmsg("OK", "%s: %u bytes at 0x%llx", w->name, (unsigned)w->size, (unsigned long long)hint);
    in->at = hint;
    return NULL;
}
/* Fills the memory. */
static const char *inj_fill(uint32_t pid, uint64_t base, const inj_way *w, const inj_in *in, const uint8_t *image, uint32_t size) {
    const char *wrong = inj_put(pid, in->at, image, size) ? "the game's memory can't be written" : NULL;
    uint64_t page = in->at;
    int i = 0;
    /* the way to it in the kernel's list can change while it is looked for: ask what became of it */
    while (!wrong && page < in->at + w->size) {
        if (kernel_get_vmem_protection((pid_t)pid, (intptr_t)page, 1) == 7)
            page += INJ_PAGE, i = 0;
        else if (i++ == MAP_TRIES)
            wrong = "the game's memory can't be made to run";
        else if (kernel_mprotect((pid_t)pid, (intptr_t)in->at, w->size, 7))
            usleep(50 << i);
    }
    if (wrong)
        inj_undo(pid, base, w, in);
    return wrong;
}
/* Leads the function to `hook` in it. */
static const char *inj_start(uint32_t pid, uint64_t base, const inj_way *w, const inj_in *in, uint32_t hook) {
    const uint64_t target = in->at + hook;
    if (inj_put(pid, base + w->cave + 8, &target, 8)) {
        inj_undo(pid, base, w, in);
        return "the game's code can't be written";
    }
    return NULL;
}

/* SHOOT_SINGLE_BULLET_BETWEEN_COORDS calls the game's own function at the end: the map's edges use it for
 * shooters who aren't there. SuleMareVientu's patch in PS-Game-Patch takes that call out; ours leads it
 * through a look at host.bullets, so the menu can switch it: mov rax, there; cmp dword [rax], 0; je +5;
 * jmp the function; ret. */
#define INJ_BULLETS 0x1f80b4cu
#define INJ_BULLETS_TO 0x1f52460u
#define INJ_BULLETS_CAVE 0x7548980u
static void inj_bullets(uint32_t pid, uint64_t base, uint64_t there) {
    uint8_t want[5] = {0xe8}, was[5], room[32], cave[21] = {0x48, 0xb8, [10] = 0x83, 0x38, 0x00, 0x74, 0x05, 0xe9, [20] = 0xc3};
    int32_t d = (int32_t)(INJ_BULLETS_TO - (INJ_BULLETS + 5));
    memcpy(want + 1, &d, 4);
    if (proc_read(pid, base + INJ_BULLETS, was, 5) || memcmp(was, want, 5) || proc_read(pid, base + INJ_BULLETS_CAVE, room, sizeof(room)) ||
        !all_zero(room, sizeof(room))) {
        logmsg("WARN", "the menu can't switch off invisible snipers");
        return;
    }
    memcpy(cave + 2, &there, 8);
    d = (int32_t)(INJ_BULLETS_TO - (INJ_BULLETS_CAVE + 20));
    memcpy(cave + 16, &d, 4);
    d = (int32_t)(INJ_BULLETS_CAVE - (INJ_BULLETS + 5));
    if (inj_put(pid, base + INJ_BULLETS_CAVE, cave, sizeof(cave)) || inj_put(pid, base + INJ_BULLETS + 1, &d, 4))
        logmsg("WARN", "the menu can't switch off invisible snipers: the game's code can't be written");
}

/* Puts the core in. `waiting` as above, while the game hasn't run a script yet. NULL when it is in, or
 * what went wrong; the game is then as it was. */
static const char *inject(uint32_t pid, uint64_t base, core_host *h, int (*waiting)(uint32_t pid)) {
    static uint8_t image[CORE_SIZE];
    inj_way way = {"core", 0, INJ_CAVE, INJ_START, INJ_SIZE, 0};
    const char *wrong;
    inj_in in;
    unsigned i;
    if ((wrong = find_functions(pid, base)))
        return wrong;
    way.place = FN_PLACE[F_GET_PLAYER_PED];
    if (!way.place || !FN_PLACE[F_GET_FRAME_COUNT] || !FN_PLACE[F_NETWORK_IS_SESSION_STARTED])
        return "this build doesn't know all of the game's functions yet";
    if ((wrong = inj_look(pid, base, &way, &in)))
        return wrong;
    inj_table(pid, base, in.moved, h);
    if (!h->time_us || !h->pad_handle || !h->pad_read) {
        inj_undo(pid, base, &way, &in);
        return "a system function is missing";
    }
    if ((wrong = inj_memory(pid, base, &way, &in, waiting)))
        return wrong;
    memcpy(image, CORE_BYTES, sizeof(CORE_BYTES));
    for (i = 0; i < sizeof(CORE_ADDRESSES) / sizeof(CORE_ADDRESSES[0]); i++) {
        uint64_t v;
        memcpy(&v, image + CORE_ADDRESSES[i], 8);
        v += in.at;
        memcpy(image + CORE_ADDRESSES[i], &v, 8);
    }
    h->magic = HOST_MAGIC, h->bullets = 1;
    memcpy(image + CORE_TABLE, h, sizeof(*h));
    if ((wrong = inj_fill(pid, base, &way, &in, image, sizeof(image))) || (wrong = inj_start(pid, base, &way, &in, CORE_HOOK)))
        return wrong;
    g_core_at = in.at;
    inj_bullets(pid, base, in.at + CORE_TABLE + offsetof(core_host, bullets));
    return NULL;
}

#endif
