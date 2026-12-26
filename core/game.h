/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * game.h: what the cheats and pages share: who and where the player is, what the controller does, the
 * things around, and work that has to wait for the game to load something. */
#ifndef PORT_GAME_H
#define PORT_GAME_H

#include "menu.h"

#define SAVED "This ends up in your save"

static struct {
    int player, ped, horse, riding, wagon, driving; /* horse, wagon: the last one, when it still exists */
    vec3 at;
    float heading;
    uint64_t now;
    float dt;
    /* the controller, all let go while the menu is open */
    uint32_t held, press;
    float lx, ly, rx, ry; /* -1..1, right and forward or up */
    int aim, fire, fired; /* fired: R2 went down in this frame */
    int beat;             /* true in one frame a second */
    int aimed;            /* what was aimed at last, and when */
    uint64_t aimed_us;
} g_game;

/* ---- numbers ---- */

static float root(float v)
{
    __asm__("sqrtss %0, %0" : "+x"(v));
    return v;
}
static float sine(float v) /* degrees; good to 0.001 */
{
    v /= 360;
    v -= (float)(int)v;
    v = v > 0.5f ? v - 1 : v < -0.5f ? v + 1 : v; /* -0.5..0.5 of a turn */
    const float s = 8 * v - 16 * v * (v < 0 ? -v : v);
    return 0.225f * (s * (s < 0 ? -s : s) - s) + s;
}
static float cosine(float v) { return sine(v + 90); }
static vec3 add(vec3 a, vec3 b, float times) { return (vec3){a.x + b.x * times, a.y + b.y * times, a.z + b.z * times}; }
static float apart(vec3 a, vec3 b)
{
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return root(x * x + y * y + z * z);
}
static int pick(int n) { return n > 1 ? GET_RANDOM_INT_IN_RANGE(0, n) : 0; }

/* ---- where things are ---- */

static vec3 looking(void) /* the way the camera looks, length 1 */
{
    const vec3 turn = GET_GAMEPLAY_CAM_ROT(2);
    return (vec3){-sine(turn.z) * cosine(turn.x), cosine(turn.z) * cosine(turn.x), sine(turn.x)};
}
static vec3 place_of(int entity) { return GET_ENTITY_COORDS(entity, 1, 0); }
static void put_at(int entity, vec3 at) { SET_ENTITY_COORDS_NO_OFFSET(entity, at.x, at.y, at.z, 1, 1, 1); }
static int mover(void) { return g_game.driving ? g_game.wagon : g_game.riding ? g_game.horse : g_game.ped; }
static int aimed_at(void) /* the thing under the crosshair, or what the aiming help holds on to, or 0 */
{
    int entity = 0;
    if (!GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(g_game.player, &entity) || !entity)
        GET_PLAYER_TARGET_ENTITY(g_game.player, &entity);
    return entity && DOES_ENTITY_EXIST(entity) ? entity : 0;
}
static vec3 in_view(float far) /* that many metres away, on the player's height, where the camera looks */
{
    const float turn = GET_GAMEPLAY_CAM_ROT(2).z;
    return (vec3){g_game.at.x - sine(turn) * far, g_game.at.y + cosine(turn) * far, g_game.at.z};
}
static void push(int entity, vec3 by, int own_way) /* own_way: `by` is as the entity faces */
{
    APPLY_FORCE_TO_ENTITY(entity, 1, by.x, by.y, by.z, 0, 0, 0, 0, own_way, 1, 1, 0, 1);
}
static void remove_entity(int entity)
{
    if (!DOES_ENTITY_EXIST(entity) || entity == g_game.ped)
        return;
    SET_ENTITY_AS_MISSION_ENTITY(entity, 1, 1);
    DELETE_ENTITY(&entity);
}

enum { NEAR_PEDS = 1, NEAR_WAGONS = 2, NEAR_OBJECTS = 3 };
/* The entities around the player: into `out`, never the player and their own horse. */
static int around(int kind, float radius, int *out, int room)
{
    const int set = CREATE_ITEMSET(1);
    int n = 0;
    if (!set)
        return 0;
    _GET_ENTITIES_NEAR_POINT(g_game.at.x, g_game.at.y, g_game.at.z, radius, set, kind);
    for (int i = 0, all = GET_ITEMSET_SIZE(set); i < all && n < room; i++) {
        const int e = GET_INDEXED_ITEM_IN_ITEMSET(i, set);
        if (e && e != g_game.ped && e != g_game.horse && e != g_game.wagon)
            out[n++] = e;
    }
    DESTROY_ITEMSET(set);
    return n;
}

/* ---- work that waits: one thing at a time ---- */

enum { WAIT_NOTHING, WAIT_MODEL, WAIT_TRAIN, WAIT_SPARKS, WAIT_SCRIPT, WAIT_FACES, WAIT_DRESSED };
static struct {
    int what, arg;
    uint32_t hash;
    const char *name;
    void (*then)(int arg);
    uint64_t until;
} g_wait;

static int wait_ready(void)
{
    switch (g_wait.what) {
    case WAIT_MODEL: return HAS_MODEL_LOADED(g_wait.hash);
    case WAIT_TRAIN: /* all its cars */
        for (int i = _GET_NUM_CARS_FROM_TRAIN_CONFIG(g_wait.hash); i-- > 0;)
            if (!HAS_MODEL_LOADED(_GET_TRAIN_MODEL_FROM_TRAIN_CONFIG_BY_CAR_INDEX(g_wait.hash, i)))
                return 0;
        return 1;
    case WAIT_SPARKS: return HAS_NAMED_PTFX_ASSET_LOADED(g_wait.hash);
    case WAIT_FACES: return HAS_ANIM_DICT_LOADED(g_wait.name);
    case WAIT_DRESSED: return IS_PED_READY_TO_RENDER((int)g_wait.hash);
    default: return HAS_SCRIPT_LOADED(g_wait.name);
    }
}
/* The game loads an effect only for a script that has it in a list the game came with. So for the time
 * of this one call the script the core runs in goes by the name of one that has it. */
enum { SCRIPT_NAME = 0x6d8 };
typedef struct effects_of {
    uint32_t script, pad;
    const struct {
        uint64_t other;
        const uint32_t *assets;
        uint16_t count;
    } *list;
} effects_of;
static void request_effect(uint32_t asset)
{
    const effects_of *all = g_host->effects ? *g_host->effects : 0;
    const uint64_t script = g_host->script ? *g_host->script : 0;
    volatile uint32_t *name = script ? (volatile uint32_t *)(script + SCRIPT_NAME) : 0;
    const uint32_t was = name ? *name : 0;
    for (int i = all && name ? *(const uint16_t *)(g_host->effects + 1) : 0; i-- > 0;)
        for (int k = all[i].list && all[i].list->assets ? all[i].list->count : 0; k-- > 0;)
            if (all[i].list->assets[k] == asset) {
                *name = all[i].script, REQUEST_NAMED_PTFX_ASSET(asset), *name = was;
                return;
            }
    REQUEST_NAMED_PTFX_ASSET(asset);
}
/* what comes after a wait may itself have to wait */
static void wait_next(int what, uint32_t hash, void (*then)(int), int arg)
{
    g_wait.what = what, g_wait.hash = hash, g_wait.name = 0, g_wait.then = then, g_wait.arg = arg, g_wait.until = g_game.now + 8000000;
}
static void wait_for(int what, uint32_t hash, const char *name, void (*then)(int), int arg)
{
    if (g_wait.what) {
        menu_say("Still busy with the one before");
        return;
    }
    if (what == WAIT_MODEL && !IS_MODEL_IN_CDIMAGE(hash)) {
        menu_say("This version of the game doesn't have that one");
        return;
    }
    wait_next(what, hash, then, arg), g_wait.name = name;
    if (what == WAIT_MODEL)
        REQUEST_MODEL(hash, 0);
    else if (what == WAIT_TRAIN)
        for (int i = _GET_NUM_CARS_FROM_TRAIN_CONFIG(hash); i-- > 0;)
            REQUEST_MODEL(_GET_TRAIN_MODEL_FROM_TRAIN_CONFIG_BY_CAR_INDEX(hash, i), 0);
    else if (what == WAIT_SPARKS)
        request_effect(hash);
    else if (what == WAIT_FACES)
        REQUEST_ANIM_DICT(name);
    else
        REQUEST_SCRIPT(name);
}
static void wait_step(void)
{
    if (!g_wait.what)
        return;
    if (wait_ready()) {
        const int what = g_wait.what;
        const uint32_t hash = g_wait.hash;
        const char *const name = g_wait.name;
        g_wait.what = WAIT_NOTHING, g_wait.then(g_wait.arg);
        if (what == WAIT_MODEL)
            SET_MODEL_AS_NO_LONGER_NEEDED(hash);
        else if (what == WAIT_SCRIPT)
            SET_SCRIPT_AS_NO_LONGER_NEEDED(name);
    } else if (g_game.now > g_wait.until) {
        if (g_wait.what == WAIT_DRESSED)
            remove_entity((int)g_wait.hash);
        g_wait.what = WAIT_NOTHING, menu_say("The game couldn't load that");
    }
}

/* ---- going somewhere ---- */

static struct {
    int step; /* 0 = not going anywhere */
    vec3 to, back;
    uint64_t next_us;
} g_trip;

static void go_to(vec3 to) { put_at(mover(), to); }
/* A place on the map without its height: the game only knows the ground near the player, so go there,
 * lower and lower, until there is ground below. */
static void go_to_ground(float x, float y)
{
    g_trip.to = (vec3){x, y, 0}, g_trip.back = g_game.at, g_trip.step = 1, g_trip.next_us = 0;
}
static void trip_step(void)
{
    enum { HEIGHTS = 14 };
    if (!g_trip.step || g_game.now < g_trip.next_us)
        return;
    if (g_trip.step > 1) {
        const float from = 700 - (float)(g_trip.step - 2) * 50;
        float ground = 0;
        if (GET_GROUND_Z_FOR_3D_COORD(g_trip.to.x, g_trip.to.y, from, &ground, 0)) {
            go_to((vec3){g_trip.to.x, g_trip.to.y, ground + 1});
            g_trip.step = 0;
            return;
        }
    }
    if (g_trip.step > HEIGHTS) {
        go_to(g_trip.back);
        g_trip.step = 0, menu_say("No ground found there, so you're back");
        return;
    }
    go_to((vec3){g_trip.to.x, g_trip.to.y, 700 - (float)(g_trip.step - 1) * 50});
    g_trip.step++, g_trip.next_us = g_game.now + 120000;
}

/* ---- everything the menu brought into the world ---- */

enum { PERSON, ANIMAL, HORSE, WAGON, THING, TRAIN };
static struct {
    int entity, kind;
    const char *name;
} g_brought[40];
static int g_brought_count;

static void brought(int entity, int kind, const char *name)
{
    if (!entity)
        return;
    if (g_brought_count == COUNT(g_brought)) { /* the oldest stays in the world, but off the list */
        for (int i = 1; i < COUNT(g_brought); i++)
            g_brought[i - 1] = g_brought[i];
        g_brought_count--;
    }
    g_brought[g_brought_count].entity = entity, g_brought[g_brought_count].kind = kind, g_brought[g_brought_count++].name = name;
}
static void brought_tidy(void) /* once in a while: forget those that are gone */
{
    int n = 0;
    for (int i = 0; i < g_brought_count; i++)
        if (DOES_ENTITY_EXIST(g_brought[i].entity))
            g_brought[n++] = g_brought[i];
    g_brought_count = n;
}

static const char *text_at(uint32_t name) { return TEXT + name; }

#endif
