/* core/room.c with a made-up pool and main memory. test/real_room.py runs it in the game's own. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../core/room.c"

static int bad, all;
static void check(int ok, int line, const char *what) { if (all++, !ok) bad++, printf("  FAIL line %d: %s\n", line, what); }
#define CHECK(c) check(!!(c), __LINE__, #c)

struct room room;
u8 game_main[8], game_pool_lock[8];
static struct pool pool;             /* the game's own */
static u64 left, taken[2];    /* of the main memory */
static u64 kind_at, kind_size, next;
static int locked, stopped, wrong;
static _Alignas(8) u8 books[BOOKS];
enum { THERE = 0x10000000 };         /* what the made-up addresses start with */

void game_lock(void *lock) { wrong += lock != game_pool_lock || locked++; }
void game_unlock(void *lock) { wrong += lock != game_pool_lock || --locked; }
u8 game_main_fits(void *main, u64 size) { return wrong += main != game_main, size <= left; }
u64 game_main_alloc(void *main, u64 size, u64 align) {
    wrong += main != game_main || align != PAGE || size % PAGE;
    if (size > left)
        return 0;
    left -= size;
    if (size == BOOKS) {
        memset(books, 0xaa, sizeof(books));
        return taken[0] = (u64)(uintptr_t)books;
    }
    if (taken[1]) /* the second time and on: a piece, behind what is there */
        return next += PAGE * 5, next - PAGE * 5;
    return taken[1] = THERE + PAGE * 3;
}
void game_main_free(void *main, u64 at) { (void)at, wrong++, (void)main; }
void game_main_kind(void *main, u64 at, u64 size, u32 flags) { wrong += main != game_main || flags != 1, kind_at = at, kind_size = size; }

/* a pool that only ever fills up: enough to see where a request goes */
static struct pool *of(void *blocks) { return (struct pool *)((u8 *)blocks - 0x20); }
u32 game_pool_take(void *blocks, u64 size, u64 align) {
    struct pool *p = of(blocks);
    u64 at = (p->used + align - 1) & ~(align - 1);
    wrong += !locked || !size || !align;
    if (at + size > p->bytes)
        return FULL;
    p->used = at + size;
    return (u32)at;
}
u64 game_pool_alloc(void *p, u64 size, u64 align, u64 zero) {
    u32 at;
    wrong += locked || p != (void *)&pool || zero != 7;
    locked = 1, at = game_pool_take((u8 *)p + 0x20, size, align), locked = 0;
    return at == FULL ? (stopped++, 0) : pool.at + at;
}
static void *last;
void game_pool_free(void *p, u64 at) { (void)at, last = p; }
u64 game_pool_size(void *p, u64 at) { return last = p, at; }

static u8 settings[0x200];
static void start(u64 want, u32 fake4k, u32 full, u64 main_left, int height) {
    memset(&room, 0, sizeof(room)), memset(&pool, 0, sizeof(pool)), memset(settings, 0, sizeof(settings));
    room.want = want, room.fake4k = fake4k, room.full = full;
    pool.at = 0x70000000, pool.bytes = 1291 * MB;
    game_main[0] = 1, left = main_left, next = 0x7000000000ull + PAGE, taken[1] = kind_at = kind_size = 0, stopped = 0;
    *(u32 *)(settings + 0x1bc) = height == 1080 ? 1920 : height == 720 ? 1280 : 3840;
    *(u32 *)(settings + 0x1c0) = (u32)height;
    settings[0xe9] = height == 2160, settings[0x1a4] = height == 2160 ? 0 : 2;
}
static int picture(int w, int h, int checkerboard, int msaa) {
    room_picture(settings);
    return *(u32 *)(settings + 0x1bc) == (u32)w && *(u32 *)(settings + 0x1c0) == (u32)h && settings[0xe9] == checkerboard &&
           *(u32 *)(settings + 0x1a4) == (u32)msaa;
}

int main(void) {
    const u64 want = 512 * MB;
    u64 a, b, i;
    CHECK(sizeof(struct pool) == 0xf8 && sizeof(struct room) == 0x1a8);
    CHECK(offsetof(struct pool, lists) == 0x20 && offsetof(struct pool, used) == 0x40 && offsetof(struct pool, last) == 0xf0);
    CHECK(offsetof(struct room, state) == 16 && offsetof(struct room, pool) == 0x30 && offsetof(struct room, piece) == 0x128); /* src/room.h reads these */

    /* the TVs */
    start(want, 1, 1, 3000 * MB, 1080), CHECK(picture(3840, 2160, 0, 0));
    start(want, 0, 1, 3000 * MB, 1080), CHECK(picture(1920, 1080, 0, 2) && !room.state && !taken[1]);
    start(want, 1, 1, 3000 * MB, 720), CHECK(picture(1280, 720, 0, 2) && !room.state);
    start(64 * MB, 1, 0, 3000 * MB, 1080), CHECK(picture(3840, 2160, 1, 0) && room.state == 1); /* ultra at 60 */
    start(want, 1, 1, 3000 * MB, 2160), CHECK(picture(3840, 2160, 0, 0) && room.state == 1);

    /* what it took, and how the second pool starts */
    CHECK(left == 3000 * MB - want - ALIGNED - BOOKS && kind_at == taken[1] && kind_size == want + ALIGNED);
    CHECK(room.pool.at % ALIGNED == 0 && room.pool.at >= taken[1] && room.pool.at + want <= taken[1] + want + ALIGNED);
    CHECK(room.pool.size == want && room.pool.bytes == want && !room.pool.used && room.pool.smallest_align == FULL);
    CHECK(room.pool.lists == (u32 *)books && room.pool.blocks == (u32 *)(books + 0x1000) && room.pool.count == BLOCKS);
    CHECK(room.pool.first == 1 && room.pool.spare == 2 && room.pool.blocks[9] == want);
    for (i = 0; i < 0x1000 && !books[i]; i++) {}
    CHECK(i == 0x1000);
    for (i = 2; i < BLOCKS && room.pool.blocks[i * 5 + 2] == (i + 1 < BLOCKS ? (u32)(i + 1) << 4 : 0); i++) {}
    CHECK(i == BLOCKS && (BLOCKS * 20 + 0x1000) <= BOOKS);
    CHECK(picture(3840, 2160, 0, 0) && left == 3000 * MB - want - ALIGNED - BOOKS); /* asked again: nothing taken again */

    /* where a request goes */
    a = room_alloc(&pool, 32 * MB, PAGE, 7), CHECK(a == room.pool.at && room.large == 1 && !pool.used);
    b = room_alloc(&pool, 1000, 256, 7), CHECK(b == pool.at && pool.used == 1000);
    room_free(&pool, a), CHECK(last == &room.pool);
    room_free(&pool, b), CHECK(last == &pool);
    room_free(&pool, 0), CHECK(last == &pool);
    CHECK(room_size(&pool, room.pool.at + want - 1) == room.pool.at + want - 1 && last == &room.pool);
    CHECK(room_size(&pool, room.pool.at + want) && last == &pool);
    CHECK(room_alloc(&pool, 0, 0, 7) && pool.used == 1009); /* nothing at all: a byte, as the game does it */
    CHECK(room_alloc(&pool, 600 * MB, PAGE, 7) >= pool.at && !stopped); /* larger than the second pool */
    pool.used = pool.bytes;
    CHECK(room_alloc(&pool, MB, PAGE, 7) == room.pool.at + 32 * MB && room.helped == 1); /* the game's is full */
    CHECK(room.most == room.pool.used);

    /* neither has a gap for it: a piece of the main memory for this one request */
    left = 900 * MB, last = 0, room.pool.used = want;
    a = room_alloc(&pool, 676 * MB + 1, PAGE, 7), CHECK(a == 0x7000000000ull + PAGE && !stopped && kind_at == a);
    CHECK(left == 900 * MB - 676 * MB - PAGE && kind_size == 676 * MB + PAGE && room_size(&pool, a) == 676 * MB + PAGE);
    room_free(&pool, a), CHECK(!last && left == 900 * MB - 676 * MB - PAGE);     /* kept for the next one */
    CHECK(room_alloc(&pool, 600 * MB, PAGE, 7) == a && left == 900 * MB - 676 * MB - PAGE);
    b = room_alloc(&pool, 100 * MB, 2 * PAGE, 7), CHECK(b && b != a && b % (2 * PAGE) == 0);
    CHECK(kind_at == a + 5 * PAGE && kind_size == 100 * MB + PAGE && b >= kind_at && b + 100 * MB <= kind_at + kind_size);
    room_free(&pool, b), room_free(&pool, a);
    CHECK(room_alloc(&pool, 90 * MB, 2 * PAGE, 7) == b);                         /* the smallest that will do */
    CHECK(!room_alloc(&pool, 700 * MB, PAGE, 7) && stopped == 1);                /* the main memory is full as well */
    CHECK(room_alloc(&pool, 676 * MB, PAGE, 7) == a && stopped == 1);            /* and that took no place away */
    left = 3000 * MB;
    for (i = 0; i < PIECES - 2; i++)
        CHECK(room_alloc(&pool, 200 * MB, PAGE, 7) != 0);
    stopped = 0, CHECK(!room_alloc(&pool, 200 * MB, PAGE, 7) && stopped == 1);   /* no more than eight */

    /* nothing to take it from */
    start(want, 1, 1, want + ALIGNED, 2160), CHECK(picture(3840, 2160, 1, 0) && room.state == 2 && left == want + ALIGNED);
    CHECK(room_alloc(&pool, 32 * MB, PAGE, 7) == pool.at && room.large == 0);
    room_free(&pool, room.pool.at), CHECK(last == &pool);
    left = 3000 * MB, CHECK(picture(3840, 2160, 1, 0)); /* asked once only: the game has built on the answer */
    start(want, 1, 1, 3000 * MB, 2160), game_main[0] = 0, CHECK(picture(3840, 2160, 1, 0) && room.state == 2);
    start(0, 1, 1, 3000 * MB, 1080), CHECK(picture(3840, 2160, 1, 0) && room.state == 2);
    CHECK(!wrong && !locked);
    printf("%d/%d checks passed\n", all - bad, all);
    return bad != 0;
}
