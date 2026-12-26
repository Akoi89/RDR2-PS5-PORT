/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * room.c: room for a true 3840x2160 picture. Runs inside the game.
 *
 * The game keeps everything the graphics chip works on in one pool of 1291 MB on a PS4 Pro. That is
 * enough for the checkerboard picture (1920x2160, rebuilt to 4K) with little left over; the full one
 * needs about 455 MB more, and a pool that is full stops the game. Its main memory is 3210 MB, 442 more
 * than on the first PS4, and what isn't in use there holds streamed textures and models, as many as fit.
 *
 * So the game's main memory lends one piece to the pictures, taken the way the game takes it for some of
 * its own targets. A second pool of the game's own kind manages that piece: large requests go there
 * first, smaller ones stay where they were, and each of the two helps out when the other is full. The game
 * keeps all its short-lived targets in one block, 676 MB for the full picture. A large request that neither
 * pool has a gap for gets a piece of the main memory for itself, so graphics settings can't stop the game.
 * That is a way out, not a plan: with the short-lived targets in such a piece a frame took 10 ms longer on a
 * PS5. So the payload asks for enough at the start.
 *
 * Without that piece (or on a TV mode that isn't 4K) nothing changes: the picture stays checkerboard.
 * The "ultra" graphics, which need larger targets too, get such a piece for the checkerboard picture.
 *
 * tools/embed_core.py links this at its place in the game with core/room.ld, which also says where the
 * game's own functions are. There is no address in it, only distances. */
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

/* the game's own; hidden: reached by distance, without a table of addresses */
#pragma GCC visibility push(hidden)
extern u8 game_main[];       /* the main memory: an object, its table of functions first */
extern u8 game_pool_lock[];  /* one lock for every pool of this kind */
void game_lock(void *lock);
void game_unlock(void *lock);
u64 game_main_alloc(void *main, u64 size, u64 align); /* 0: full */
void game_main_free(void *main, u64 at);
u8 game_main_fits(void *main, u64 size);
void game_main_kind(void *main, u64 at, u64 size, u32 flags); /* 1: for the graphics chip, as the pool's */
u32 game_pool_take(void *blocks, u64 size, u64 align); /* the place in the pool, ~0: full */
u64 game_pool_alloc(void *pool, u64 size, u64 align, u64 zero); /* stops the game when full */
void game_pool_free(void *pool, u64 at);
u64 game_pool_size(void *pool, u64 at);

#define MB 0x100000ull
#define LARGE (4 * MB)    /* what goes to the second pool first */
#define PAGE 0x10000ull   /* of the main memory */
#define ALIGNED 0x200000ull /* where the game's own pool starts */
#define FULL 0xffffffffu
#define BOOKS PAGE        /* the second pool's lists: 1024 of 4 bytes, and the blocks, 20 bytes each */
#define BLOCKS ((u32)((BOOKS - 0x1000) / 20))
#define PIECES 8

/* The game's pool object, as its start-up code fills it (0x584ba8d). */
struct pool {
    void *functions;      /* +00: not needed, its three are called by name */
    u64 at;               /* +08 */
    u8 *books;
    u64 size;
    u32 *lists;           /* +20: what game_pool_take gets */
    u32 *blocks;
    u32 first, spare;
    u64 count;
    u64 used, bytes;      /* +40 */
    u64 smallest_align;
    u64 zero[19];         /* +58: what each kind of request uses, and the rest of it */
    u64 last;             /* +f0 */
};

/* One request's own piece of the main memory. Given back, it waits for the next request that fits: the main
 * memory never gets pages back that are still set up for the graphics chip. */
struct piece {
    u64 at;               /* 0: none taken yet */
    u32 pages, busy;
};

/* In the empty end of the game's data (src/room.h knows its form). The payload fills the first three
 * before the game gets here. */
struct room {
    u64 want;             /* bytes to lend */
    u32 fake4k;           /* a 1080p TV gets the 4K picture too */
    u32 full;             /* the whole picture instead of checkerboard */
    u32 state, unused;    /* 0 not asked yet, 1 there, 2 no: the main memory had no room for it */
    u64 large, helped;    /* requests in the second pool, and those the game's own had no room for */
    u64 most;             /* bytes, the most that was used at once */
    struct pool pool;
    struct piece piece[PIECES];
};
extern struct room room;
#pragma GCC visibility pop

static int room_open(void) {
    struct pool *p = &room.pool;
    u64 books, at, i, bytes = room.want;
    if (room.state)
        return room.state == 1;
    room.state = 2;
    if (!bytes || !*(u64 *)game_main || !game_main_fits(game_main, bytes + ALIGNED + BOOKS))
        return 0;
    books = game_main_alloc(game_main, BOOKS, PAGE);
    if (!books)
        return 0;
    at = game_main_alloc(game_main, bytes + ALIGNED, PAGE);
    if (!at) {
        game_main_free(game_main, books);
        return 0;
    }
    game_main_kind(game_main, at, bytes + ALIGNED, 1);
    at = (at + ALIGNED - 1) & ~(ALIGNED - 1);
    for (i = 0; i < BOOKS / 8; i++)
        ((volatile u64 *)books)[i] = 0;
    p->at = at;
    p->books = (u8 *)books;
    p->size = p->bytes = bytes;
    p->lists = (u32 *)books;
    p->blocks = (u32 *)(books + 0x1000);
    p->blocks[1 * 5 + 4] = (u32)bytes; /* the first block is all of it */
    for (i = 2; i < BLOCKS - 1; i++)
        p->blocks[i * 5 + 2] = (u32)(i + 1) << 4; /* the unused ones, each with the next */
    p->first = 1;
    p->spare = 2;
    p->count = BLOCKS;
    p->smallest_align = FULL;
    p->last = 0x4000000;
    __atomic_store_n(&room.state, 1, __ATOMIC_RELEASE);
    return 1;
}

static u64 room_take(void *pool, u64 at, u64 size, u64 align) {
    u32 place;
    game_lock(game_pool_lock);
    place = game_pool_take((u8 *)pool + 0x20, size ? size : 1, align ? align : 16);
    if (room.pool.used > room.most)
        room.most = room.pool.used;
    game_unlock(game_pool_lock);
    return place == FULL ? 0 : at + place;
}

static int room_has(u64 at) {
    return room.state == 1 && at - room.pool.at < room.pool.size;
}

static struct piece *room_piece(u64 at) {
    struct piece *p;
    for (p = room.piece; p < room.piece + PIECES; p++)
        if (at && p->at == at)
            return p;
    return 0;
}

static u64 room_own_piece(u64 size, u64 align) {
    struct piece *p, *best = 0, *none = 0;
    u32 pages = (u32)((size + PAGE - 1) / PAGE);
    u64 at, more = align > PAGE ? align - PAGE : 0;
    game_lock(game_pool_lock);
    for (p = room.piece; p < room.piece + PIECES; p++) {
        if (p->busy)
            continue;
        if (!p->at)
            none = p;
        else if (p->pages >= pages && !(p->at & (align - 1)) && (!best || p->pages < best->pages))
            best = p;
    }
    p = best ? best : none;
    if (p)
        p->busy = 1;
    game_unlock(game_pool_lock);
    if (!p || p->at)
        return p ? p->at : 0;
    size = pages * PAGE + more;
    at = game_main_fits(game_main, size) ? game_main_alloc(game_main, size, PAGE) : 0;
    if (!at) {
        p->busy = 0;
        return 0;
    }
    game_main_kind(game_main, at, size, 1);
    p->pages = pages;
    return p->at = more ? (at + align - 1) & ~(align - 1) : at;
}

/* These three take the places of the pool's own in its table of functions. */
u64 room_alloc(struct pool *pool, u64 size, u64 align, u64 zero) {
    u64 at;
    if (__atomic_load_n(&room.state, __ATOMIC_ACQUIRE) == 1) {
        if (size >= LARGE && (at = room_take(&room.pool, room.pool.at, size, align))) {
            room.large++;
            return at;
        }
        if ((at = room_take(pool, pool->at, size, align)))
            return at;
        if (size < LARGE && (at = room_take(&room.pool, room.pool.at, size, align))) {
            room.helped++;
            return at;
        }
        if (size >= LARGE && (at = room_own_piece(size, align ? align : 16)))
            return at;
    }
    return game_pool_alloc(pool, size, align, zero);
}

void room_free(struct pool *pool, u64 at) {
    struct piece *p = room_piece(at);
    if (p)
        __atomic_store_n(&p->busy, 0, __ATOMIC_RELEASE);
    else
        game_pool_free(room_has(at) ? &room.pool : pool, at);
}

u64 room_size(struct pool *pool, u64 at) {
    struct piece *p = room_piece(at);
    return p ? p->pages * PAGE : game_pool_size(room_has(at) ? &room.pool : pool, at);
}

/* The game's graphics settings, just before it uses them: the size of the picture is in there. */
void room_picture(u8 *settings) {
    u32 *width = (u32 *)(settings + 0x1bc), *height = (u32 *)(settings + 0x1c0), *msaa = (u32 *)(settings + 0x1a4);
    u8 *checkerboard = settings + 0xe9;
    if (room.fake4k && *height == 1080) {
        *width = 3840, *height = 2160;
        *checkerboard = 1;
        *msaa = 0;
    }
    if (*height == 2160 && room_open() && room.full) {
        *checkerboard = 0;
        *msaa = 0;
    }
}
