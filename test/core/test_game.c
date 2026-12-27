/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * Runs the real core, as the payload puts it in, in a made-up RDR2: an x86 program (Rosetta runs it on
 * a Mac) with the game's memory layout, a thread that calls the script functions as the game does,
 * and a player who presses buttons. `test_game <folder>` also writes what was on the screen. */
#include <arpa/inet.h>
#include <pthread.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>
#include "fake_pads.h"

/* ---- the console, as far as inject.h needs it ---- */

static int g_bad, g_all;
#define CHECK(ok) (g_all++, (ok) ? (void)0 : (g_bad++, (void)printf("FAIL line %d: %s\n", __LINE__, #ok)))

#define GAME_SIZE 0x9800000u
static uint8_t *g_base;
static uint8_t *g_icons, *g_icon_pixels; /* the pictures of the buttons: fake_pads.h */
static uint64_t g_given; /* the memory the game got for us */
static int g_maps, g_unmaps, g_quiet;

static int in_game(uint64_t at)
{
    const uint64_t base = (uint64_t)g_base;
    if ((g_icons && at - (uint64_t)g_icons < FAKE_VIRTUAL) || (g_icon_pixels && at - (uint64_t)g_icon_pixels < FAKE_PIXELS))
        return 1;
    return (at >= base && at < base + GAME_SIZE) || (g_given && at >= g_given && at < g_given + 0x100000);
}
#include "fake_proc.h"
static int proc_write(uint32_t pid, uint64_t at, const uint8_t *data, uint32_t len)
{
    return proc_mapped(pid, at, len) ? (memcpy((void *)at, data, len), 0) : -1;
}
static void logmsg(const char *level, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (!g_quiet)
        printf("  [%s] ", level), vprintf(fmt, ap), puts("");
    va_end(ap);
}
static int kernel_dynlib_handle(pid_t pid, const char *name, uint32_t *handle)
{
    (void)pid;
    *handle = 1;
    return strcmp(name, "libkernel.sprx") && strcmp(name, "libScePad.sprx") && strcmp(name, "libSceUserService.sprx") && strcmp(name, "libSceVideoOut.sprx");
}
static intptr_t kernel_dynlib_dlsym(pid_t pid, uint32_t handle, const char *name);
static const char *g_missing; /* a system function this console hasn't got */

/* the published places; the functions that aren't known yet get one in a corner nothing else uses */
#define FAKE_GAME
#include "../../core/host.h"
static uint32_t FN_PLACE[F_COUNT] = {
#define FN(name, place, hash) [F_##name] = place,
#include "../../core/functions.h"
#undef FN
};
static const char *const FN_NAME[F_COUNT] = {
#define FN(name, place, hash) [F_##name] = #name,
#include "../../core/functions.h"
#undef FN
};
#include "../../src/inject.h"
#include "../../src/ptwalk.h"

/* the game's memory for the payload's search: the game, and the pictures of the buttons */
static uint8_t g_icons_were[FAKE_PIXELS];
static const struct {
    uint8_t **at;
    uint64_t size;
    int flags;
} g_area[] = {{&g_base, GAME_SIZE, PTWALK_CACHED | PTWALK_WRITABLE}, {&g_icons, FAKE_VIRTUAL, PTWALK_CACHED | PTWALK_WRITABLE},
              {&g_icon_pixels, FAKE_PIXELS, PTWALK_CACHED}};
static int proc_next(uint32_t pid, uint64_t from, uint64_t *start, uint64_t *len, int *flags)
{
    (void)pid, *start = 0;
    for (int i = 0; i < 3; i++) {
        const uint64_t at = (uint64_t)*g_area[i].at, end = at + g_area[i].size, first = from > at ? from : at;
        if (from < end && (!*start || first < *start))
            *start = first, *len = end - first, *flags = g_area[i].flags;
    }
    *len = *len > 0x200000 ? 0x200000 : *len;
    return *start != 0;
}
static int proc_peek(uint32_t pid, uint64_t at, uint8_t *out, uint32_t len)
{
    return in_game(at) && in_game(at + len - 1) ? proc_read(pid, at, out, len) : -1;
}
#include "../../src/pads.h"

/* ---- the game ---- */

typedef union {
    uint64_t u;
    float f;
    int32_t i;
    const char *s;
    void *p;
} arg;
typedef struct {
    arg *ret;
    uint32_t count, pad;
    arg *args;
} context;
typedef struct {
    int calls, frame;
    arg a[30];
} seen;
static seen g_seen[F_COUNT];
static volatile int g_frame, g_run;
static int g_loading, g_paused, g_online, g_mounted, g_dead_ped, g_rounds = 6, g_shooting, g_ready = 1, g_health = 200, g_wanted;
static int g_faces_asked, drank;
static char g_bar_text[2][32]; /* the picture of the honor in the pause menu: its file, its name */
static uint32_t g_weapon = 0x169f59f7;
static int g_driving, g_aimed, g_next_entity = 8000, g_gone[4096], g_full_bag;
static int g_born[4096], g_limp[12096], g_mission; /* when an entity was made; who lies limp */
static int g_locked, g_unhurt, g_in_air; /* what the aiming help holds on to; nothing hurts the player */
static uint32_t g_model = 0x0d7114c9; /* Arthur's */
static uint32_t g_disabled; /* PAD_* the core took this frame */
static float g_at[3] = {100, 200, 40}, g_ground = 55;
static volatile uint32_t g_buttons;
static volatile uint8_t g_r2, g_l2, g_sticks[4] = {128, 128, 128, 128};
static int g_pad_errors;
static struct {
    int calls, frame;
    uint8_t p[120];
} g_trigger;
static uint8_t g_light_bar[3];
static FILE *g_shot;

/* what was drawn in this frame */
static struct {
    char title[80], count[24];
    int rows;
    struct {
        char text[96];
        float x, y, wide; /* pixels; y: the middle; wide: about */
    } text[96];
    float arrow; /* the left one of the lit row's value */
    int texts;
    float bar;
    char sprites[64][40];
    int sprite_count;
    struct {
        float x, y, left, top, right, bottom; /* its middle, and the light sign on it; pixels */
    } button[8];
    int buttons;
} g_screen;
/* a piece of one of the menu's buttons: x, y is the middle of what can be seen of it */
static void button_piece(float x, float y, float w, float h, const arg *c, int round)
{
    if (round && c[0].i == 150 && c[1].i == 149 && c[2].i == 158 && g_screen.buttons < 8) {
        g_screen.button[g_screen.buttons].x = x, g_screen.button[g_screen.buttons].y = y;
        g_screen.button[g_screen.buttons].left = g_screen.button[g_screen.buttons].top = 1e6f, g_screen.buttons++;
    } else if (c[0].i == 236 && c[1].i == 236 && c[2].i == 242 && g_screen.buttons) {
        const int i = g_screen.buttons - 1;
#define WIDEN(side, f, v) g_screen.button[i].side = f(g_screen.button[i].side, v)
        WIDEN(left, fminf, x - w / 2), WIDEN(right, fmaxf, x + w / 2), WIDEN(top, fminf, y - h / 2), WIDEN(bottom, fmaxf, y + h / 2);
#undef WIDEN
    }
}
static uint32_t g_wide; /* the finished picture's width; 0: the payload doesn't know */
static void read_text(float x, float y, const char *html)
{
    const char *size = strstr(html, "SIZE='"), *from = size ? strstr(size, "'>") : NULL, *end = strstr(html, "</FONT>");
    CHECK(size && from && end && end - html < 1000 && !strncmp(html, "<TEXTFORMAT RIGHTMARGIN='", 25));
    if (!from || !end || g_screen.texts == 96)
        return;
    const int real = atoi(size + 6), px = g_wide ? (real * 1920 + (int)g_wide / 2) / (int)g_wide : real, n = (int)(end - from - 2);
    const float edge = 1920 - (float)atoi(html + 25) * 1920 / (g_wide ? (float)g_wide : 1920);
    CHECK(edge > 40 && edge < 2700 && px >= 7 && px < 80); /* the panel slides in from outside */
    if (!(edge > 40 && edge < 2700 && px >= 7 && px < 80) && g_bad < 25)
        printf("  edge %.0f, size %d: %.90s\n", edge, px, html);
    const float middle = (y + (float)px * 0.00055f) * 1080;
    CHECK(x >= -0.2f && x < 1.2f && n < 700);
    char s[96];
    snprintf(s, sizeof(s), "%.*s", n, from + 2);
    if (strstr(html, "$title") && px >= 26 && px <= 43) /* the player can choose the size */
        strcpy(g_screen.title, s);
    snprintf(g_screen.text[g_screen.texts].text, 96, "%s", s);
    g_screen.text[g_screen.texts].wide = (float)(strlen(s) * (unsigned)px) * 0.47f;
    g_screen.text[g_screen.texts].x = x * 1920, g_screen.text[g_screen.texts++].y = middle;
}

/* Particle effects: the game loads one only for a script that has it in its list. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused"
#include "../../core/lists.h"
#pragma clang diagnostic pop
typedef struct {
    uint64_t other;
    const uint32_t *assets;
    uint16_t count;
} effect_names;
typedef struct {
    uint32_t script, pad;
    const effect_names *list;
} effects_of;
static uint32_t g_sparks[32], g_sparks_here[32], g_script[0x800 / 4];
static int g_sparks_count;
static uint32_t name_hash(const char *s, char end)
{
    uint32_t h = 0;
    for (; *s && *s != end; s++)
        h += (uint8_t)*s, h += h << 10, h ^= h >> 6;
    return h += h << 3, h ^= h >> 11, h + (h << 15);
}
static void give_scripts_effects(void)
{
    static effect_names lists[2];
    static effects_of table[4];
    for (int i = 0; i < L_EFFECTS[0].count; i++) {
        const uint32_t h = name_hash(TEXT + ITEMS[L_EFFECTS[0].first + i].more, 1);
        int k = 0;
        while (k < g_sparks_count && g_sparks[k] != h)
            k++;
        g_sparks_count += k == g_sparks_count, g_sparks[k] = h;
    }
    const int half = g_sparks_count / 2;
    lists[0] = (effect_names){0, g_sparks, (uint16_t)half}, lists[1] = (effect_names){0, g_sparks + half, (uint16_t)(g_sparks_count - half)};
    for (int i = 0; i < 4; i++)
        table[i].script = 0x1000u * (uint32_t)(i + 1), table[i].list = i == 1 ? NULL : &lists[i == 3];
    g_script[0x6d8 / 4] = 0x5000; /* the script the core runs in: it has none */
    *(uint64_t *)(g_base + 0x9410488) = (uint64_t)g_script;
    *(uint64_t *)(g_base + 0x8929e50) = (uint64_t)table, *(uint16_t *)(g_base + 0x8929e58) = 4;
}
static void ask_for_effect(uint32_t asset)
{
    const effects_of *table = *(const effects_of **)(g_base + 0x8929e50);
    for (int i = 0; i < *(uint16_t *)(g_base + 0x8929e58); i++)
        for (int k = 0; table[i].script == g_script[0x6d8 / 4] && table[i].list && k < table[i].list->count; k++)
            if (table[i].list->assets[k] == asset)
                for (int n = 0; n < g_sparks_count; n++)
                    if (g_sparks[n] == asset)
                        g_sparks_here[n] = asset;
}
static int effect_is_here(uint32_t asset)
{
    for (int n = 0; asset && n < g_sparks_count; n++)
        if (g_sparks_here[n] == asset)
            return 1;
    return 0;
}

/* The game's pictures belong to the script that asks for them, and go when it ends or gives them back. The
 * chip draws a frame or two later: a picture that is gone by then stopped 1.32 while travelling. */
static struct {
    uint32_t name;
    int asked, drawn;
} g_pictures[32];
static void picture_rule(int what, const char *dict)
{
    const uint32_t name = name_hash(dict, 0);
    int i = 0;
    while (i < 31 && g_pictures[i].name && g_pictures[i].name != name)
        i++;
    g_pictures[i].name = name;
    if (what == F_REQUEST_STREAMED_TEXTURE_DICT)
        g_pictures[i].asked = g_frame;
    else if (what == F_DRAW_SPRITE)
        CHECK(g_pictures[i].asked == g_frame), g_pictures[i].drawn = g_frame;
    else
        CHECK(g_frame - g_pictures[i].drawn > 9 && g_pictures[i].asked), g_pictures[i].asked = 0;
}

/* what the satchel holds */
static struct {
    uint32_t thing;
    int count;
} g_bag_now[4000];
static int *bag_count(uint32_t thing)
{
    int i = 0;
    while (g_bag_now[i].thing && g_bag_now[i].thing != thing)
        i++;
    return g_bag_now[i].thing = thing, &g_bag_now[i].count;
}
static int new_entity(void) { return g_born[g_next_entity - 8000] = g_frame, g_next_entity++; }
static int is_gone(int e) { return e < 1 || (e >= 8000 && e < 12096 && g_gone[e - 8000]); }

/* what each function of the made-up game does; `i` is F_* */
static void native(context *c, int i)
{
    static char strings[8][1024];
    static int string;
    seen *s = &g_seen[i];
    const arg *a = c->args;
    s->calls++, s->frame = g_frame;
    for (unsigned k = 0; k < c->count && k < 30; k++)
        s->a[k] = a[k];
    c->ret[0].u = 0;
    switch (i) {
    case F_GET_PLAYER_PED: case F_PLAYER_PED_ID: c->ret->i = g_loading ? 0 : g_dead_ped ? 4611 : 4610; break;
    case F_GET_FRAME_COUNT: c->ret->i = g_frame; break;
    case F_GET_GAME_TIMER: c->ret->i = 50000; break;
    case F_REQUEST_ANIM_DICT: g_faces_asked = g_frame; break;
    case F_HAS_ANIM_DICT_LOADED: c->ret->i = g_faces_asked && g_frame > g_faces_asked + 40; break;
    case F__DATABINDING_GET_DATA_CONTAINER_FROM_PATH: c->ret->i = !strcmp(a[0].p, "RPGStatusIcons") ? 900 : 0; break;
    case F_DATABINDING_IS_ENTRY_VALID: c->ret->i = a[0].i >= 900; break;
    case F__DATABINDING_WRITE_DATA_STRING: snprintf(g_bar_text[a[0].i == 931], sizeof(g_bar_text[0]), "%s", (const char *)a[1].p); break;
    case F_IS_PLAYER_CONTROL_ON: c->ret->i = !g_loading; break;
    case F_IS_PAUSE_MENU_ACTIVE: c->ret->i = g_paused; break;
    case F_NETWORK_IS_SESSION_STARTED: c->ret->i = g_online; break;
    case F_DOES_ENTITY_EXIST: c->ret->i = !is_gone(a[0].i); break;
    case F_IS_PED_ON_MOUNT: c->ret->i = g_mounted && a[0].i == 4610; break;
    case F_GET_MOUNT: case F__GET_LAST_MOUNT: c->ret->i = 7001; break;
    case F_IS_PED_IN_ANY_VEHICLE: c->ret->i = g_driving; break;
    case F_GET_VEHICLE_PED_IS_IN: c->ret->i = 7002; break;
    case F_DELETE_ENTITY:
        CHECK(*(int *)a[0].p != 4610 && !is_gone(*(int *)a[0].p));
        if (*(int *)a[0].p >= 8000)
            g_gone[*(int *)a[0].p - 8000] = 1;
        *(int *)a[0].p = 0;
        break;
    case F_CREATE_PED: case F_CREATE_VEHICLE: case F_CREATE_OBJECT: case F_CLONE_PED: case F_CREATE_CAM: case F__CREATE_MISSION_TRAIN:
        if (i == F_CREATE_PED || i == F_CREATE_VEHICLE || i == F_CREATE_OBJECT)
            CHECK(a[0].i != 0x1e47aaca); /* the game has no such model */
        c->ret->i = new_entity();
        break;
    case F_IS_MODEL_IN_CDIMAGE: case F_HAS_MODEL_LOADED: c->ret->i = (uint32_t)a[0].i != name_hash("p_boulder01x", 0); break;
    case F_REQUEST_NAMED_PTFX_ASSET: ask_for_effect((uint32_t)a[0].i); break;
    case F_HAS_NAMED_PTFX_ASSET_LOADED: c->ret->i = effect_is_here((uint32_t)a[0].i); break;
    case F_USE_PARTICLE_FX_ASSET: CHECK(effect_is_here(name_hash(a[0].s, 0))); break;
    case F_GET_MISSION_FLAG: c->ret->i = g_mission; break;
    case F_GET_ENTITY_MODEL: c->ret->u = a[0].i == 4610 ? g_model : 0; break;
    case F_SET_PLAYER_MODEL: CHECK(!g_mission), g_model = (uint32_t)a[1].i; break; /* a mission takes it for the player's death */
    case F_IS_PED_READY_TO_RENDER: CHECK(!is_gone(a[0].i)), c->ret->i = a[0].i < 8000 || g_frame - g_born[a[0].i - 8000] > 9; break;
    case F_CLONE_PED_TO_TARGET: /* what isn't dressed yet can't lend its clothes */
        CHECK(!is_gone(a[0].i) && g_frame - g_born[a[0].i - 8000] > 9);
        break;
    case F_SET_PED_TO_RAGDOLL: g_limp[a[0].i] = g_frame + a[1].i / 17, c->ret->i = 1; break;
    case F_IS_PED_RAGDOLL: c->ret->i = g_limp[a[0].i] > g_frame; break;
    case F_APPLY_FORCE_TO_ENTITY: case F_SET_ENTITY_VELOCITY: /* someone who stands takes no notice */
        CHECK(!is_gone(a[0].i));
        break;
    case F_DOES_CAM_EXIST: case F_HAS_STREAMED_TEXTURE_DICT_LOADED:
    case F_IS_PED_MALE: case F_DOES_ANIM_DICT_EXIST:
    case F_HAS_SCRIPT_LOADED: case F_IS_WEAPON_VALID: case F_CREATE_ITEMSET: case F_IS_PED_ARMED:
    case F__ITEMDATABASE_IS_KEY_VALID: case F__INVENTORY_IS_GUID_VALID: case F_ITEMDATABASE_FILLOUT_ITEM_INFO:
    case F_PLAY_PED_AMBIENT_SPEECH_NATIVE: case F_HAS_ENTITY_CLEAR_LOS_TO_ENTITY: case F_GET_IS_TASK_ACTIVE: case F_IS_PED_JUMPING:
        c->ret->i = 1;
        break;
    case F__INVENTORY_FITS_SLOT_ID: c->ret->i = a[0].i & 3; break;
    case F_GET_CURRENT_PED_WEAPON_ENTITY_INDEX: c->ret->i = 7200; break;
    case F_IS_THIS_MODEL_A_TRAIN: c->ret->i = g_frame >> 5 & 1; break;
    case F_GET_ITEMSET_SIZE: c->ret->i = 5; break;
    case F_GET_INDEXED_ITEM_IN_ITEMSET: c->ret->i = 7100 + a[0].i; break;
    case F__GET_NUM_CARS_FROM_TRAIN_CONFIG: c->ret->i = 4; break;
    case F_GET_NUM_META_PED_OUTFITS: c->ret->i = 3; break;
    case F_GET_MAX_ATTRIBUTE_RANK: c->ret->i = 10; break;
    case F__GET_WEAPON_UNLOCK: c->ret->u = (uint32_t)a[0].i ^ 1; break;
    case F__GET_NUM_DRAFT_VEHICLE_HARNESS_PED: c->ret->i = 2; break;
    case F__IS_THIS_MODEL_A_DRAFT_VEHICLE: c->ret->i = 1; break;
    case F__GET_PED_IN_DRAFT_HARNESS: c->ret->i = a[1].i < 2 ? 7010 + a[1].i : 0; break;
    case F_GET_RANDOM_INT_IN_RANGE: c->ret->i = a[0].i + g_frame % (a[1].i - a[0].i); CHECK(a[1].i > a[0].i); break;
    case F_GET_ENTITY_PLAYER_IS_FREE_AIMING_AT: *(int *)a[1].p = g_aimed, c->ret->i = g_aimed != 0; break;
    case F_IS_ENTITY_A_PED: c->ret->i = a[0].i != 7002 && a[0].i != 7106; break;
    case F_IS_ENTITY_A_VEHICLE: c->ret->i = a[0].i == 7002 || a[0].i == 7106; break;
    case F_IS_PED_HUMAN: c->ret->i = a[0].i != 7101; break;
    case F_IS_PED_IN_COMBAT: c->ret->i = a[0].i == 7103; break;
    case F_GET_MAX_AMMO: *(int *)a[1].p = 150, c->ret->i = 1; break;
    case F_GET_PED_LAST_WEAPON_IMPACT_COORD: { /* the place stays behind the arguments: the caller has to fetch it */
        uint32_t *const places = (uint32_t *)c + 6;
        ((void **)c)[4 + *places] = a[1].p;
        for (int k = 0; k < 3; k++)
            ((float *)c)[16 + 4 * *places + (uint32_t)k] = g_at[k] + 20;
        ++*places, c->ret->i = g_shooting;
        break;
    }
    case F_GET_PLAYER_TARGET_ENTITY: *(int *)a[1].p = g_locked, c->ret->i = g_locked != 0; break;
    case F_ADD_OWNED_EXPLOSION: CHECK(a[1].f != 0 || a[2].f != 0 || a[3].f != 0); break; /* not in the middle of the map */
    case F_SET_PLAYER_INVINCIBLE: g_unhurt = a[1].i; break;
    case F_IS_ENTITY_IN_AIR: c->ret->i = g_in_air; break;
    case F_GET_SCREEN_COORD_FROM_WORLD_COORD: *(float *)a[3].p = 0.4f, *(float *)a[4].p = 0.4f, c->ret->i = 1; break;
    case F_TEST_VERTICAL_PROBE_AGAINST_ALL_WATER: *(float *)a[4].p = g_at[2] + 1, c->ret->i = 1; break;
    case F_GET_ENTITY_SPEED: c->ret->f = 10; break;
    case F__GET_ATTRIBUTE_CORE_VALUE: CHECK(a[1].i >= 0 && a[1].i < 3), c->ret->i = 70 + a[1].i; break;
    case F__MONEY_GET_CASH_BALANCE: c->ret->i = 1234; break;
    case F_GET_CLOCK_HOURS: c->ret->i = 12; break;
    case F_GET_CLOCK_MINUTES: c->ret->i = 34; break;
    case F_GET_CLOCK_DAY_OF_MONTH: c->ret->i = 7; break;
    case F_GET_CLOCK_MONTH: c->ret->i = 4; break;
    case F_GET_CLOCK_YEAR: c->ret->i = 1899; break;
    case F__GET_TEMPERATURE_AT_COORDS: c->ret->f = 21; break;
    case F_GET_STRING_FROM_HASH_KEY: { /* the same place every time */
        static char word[128];
        snprintf(word, sizeof(word), a[0].i & 7 ? "Thing %08x, the game's word" : "NULL", (unsigned)a[0].i);
        c->ret->s = word;
        break;
    }
    case F__INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID: c->ret->i = *bag_count((uint32_t)a[1].i); break;
    case F__INVENTORY_ADD_ITEM_WITH_GUID: *bag_count((uint32_t)a[3].i) += g_full_bag ? 0 : a[5].i, c->ret->i = 1; break;
    case F__INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID:
        *bag_count((uint32_t)a[1].i) -= a[2].i, c->ret->i = 1;
        CHECK(*bag_count((uint32_t)a[1].i) >= 0 && (uint32_t)a[3].i == 0xf77de93d);
        break;
    case F_GET_ENTITY_MAX_HEALTH: c->ret->i = 200; break;
    case F_GET_ENTITY_HEALTH: c->ret->i = g_health; break;
    case F_GET_WANTED_SCORE: c->ret->i = g_wanted; break;
    case F_GET_CURRENT_PED_WEAPON: *(uint32_t *)a[1].p = g_weapon, c->ret->i = 1; break;
    case F_GET_AMMO_IN_CLIP: *(int *)a[1].p = g_rounds, c->ret->i = 1; break;
    case F_IS_PED_SHOOTING: c->ret->i = g_shooting; break;
    case F_IS_PED_WEAPON_READY_TO_SHOOT: c->ret->i = g_ready; break;
    case F__IS_WEAPON_LASSO: c->ret->i = 1; break; /* the last kind it asks for */
    case F_GET_ENTITY_COORDS:
        for (int k = 0; k < 3; k++)
            c->ret[k].u = 0, c->ret[k].f = g_at[k] + (a[0].i >= 7100 ? 4 : 0);
        break;
    case F_GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS: case F_GET_GAMEPLAY_CAM_COORD: case F_GET_PED_BONE_COORDS: case F_GET_CAM_COORD:
        for (int k = 0; k < 3; k++)
            c->ret[k].u = 0, c->ret[k].f = g_at[k] + (i == F_GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS ? a[k + 1].f : 2);
        break;
    case F_SET_ENTITY_COORDS_NO_OFFSET:
        CHECK(!is_gone(a[0].i));
        if (a[0].i == 4610 || (a[0].i == 7001 && g_mounted) || (a[0].i == 7002 && g_driving))
            for (int k = 0; k < 3; k++)
                g_at[k] = a[k + 1].f;
        break;
    case F_IS_WAYPOINT_ACTIVE: c->ret->i = 1; break;
    case F__GET_WAYPOINT_COORDS: c->ret[0].f = -300, c->ret[1].f = 800, c->ret[2].f = 0; break;
    case F_GET_GROUND_Z_FOR_3D_COORD: /* only known close by, as in the game */
        c->ret->i = g_ground > 0 && g_at[2] - g_ground < 200;
        if (c->ret->i)
            *(float *)a[3].p = g_ground;
        break;
    case F_DISABLE_ALL_CONTROL_ACTIONS: g_disabled = ~0u; break;
    case F_ENABLE_CONTROL_ACTION: g_disabled &= (uint32_t)a[1].i == 0xf84fa74f ? ~0x100u : (uint32_t)a[1].i == 0x07ce1e61 ? ~0x200u : ~0u; break;
    case F_DISABLE_CONTROL_ACTION: {
        static const uint32_t action[] = {0x6319db71, 0xdeb34313, 0x05ca7c52, 0xa65ebab4, 0x156f7119, 0xc7b5340a, 0x6db8c62f, 0xe885ef16, 0x17bec168};
        static const uint32_t button[] = {0x10, 0x20, 0x40, 0x80, 0x2000, 0x4000, 0x8000, 0x400, 0x800};
        for (int k = 0; k < 9; k++)
            if ((uint32_t)a[1].i == action[k])
                g_disabled |= button[k];
        break;
    }
    case F_VAR_STRING: {
        const int text = c->count == 4 ? 3 : 2;
        CHECK(!strcmp(a[1].s, text == 3 ? "COLOR_STRING" : "LITERAL_STRING") && a[0].i == (text == 3 ? 42 : 10));
        string = (string + 1) % 8;
        snprintf(strings[string], sizeof(strings[0]), "%s", a[text].s);
        c->ret->s = strings[string];
        break;
    }
    case F__BG_DISPLAY_TEXT:
        read_text(a[1].f, a[2].f, a[0].s);
        if (g_shot)
            fprintf(g_shot, "text %f %f %s\n", a[1].f, a[2].f, a[0].s);
        break;
    case F_DRAW_RECT:
        button_piece(a[0].f * 1920, a[1].f * 1080, a[2].f * 1920, a[3].f * 1080, a + 4, 0);
        if (g_shot)
            fprintf(g_shot, "box %f %f %f %f %d %d %d %d\n", a[0].f, a[1].f, a[2].f, a[3].f, a[4].i, a[5].i, a[6].i, a[7].i);
        break;
    case F_REQUEST_STREAMED_TEXTURE_DICT: case F_SET_STREAMED_TEXTURE_DICT_AS_NO_LONGER_NEEDED: picture_rule(i, a[0].s); break;
    case F_DRAW_SPRITE:
        picture_rule(i, a[0].s);
        CHECK(c->count == 12 && a[4].f > 0 && a[5].f > 0 && a[10].i > 0 && a[10].i <= 255);
        if (!strcmp(a[1].s, "selection_box_bg_1c"))
            g_screen.bar = a[3].f * 1080;
        if (!strcmp(a[1].s, "selection_arrow_left"))
            g_screen.arrow = a[2].f * 1920 + a[4].f * 960;
        if (!strcmp(a[1].s, "selection_arrow_right") && g_screen.arrow) { /* the value fits between its arrows */
            const float room = a[2].f * 1920 - a[4].f * 960 - g_screen.arrow, wide = g_screen.text[g_screen.texts - 1].wide;
            CHECK(wide <= room);
            if (wide > room && g_bad < 25)
                printf("  %s: %.0f wide, room for %.0f\n", g_screen.text[g_screen.texts - 1].text, wide, room);
            g_screen.arrow = 0;
        }
        if (!strcmp(a[1].s, "menu_icon_circle")) { /* 23 of its 32 pixels, from the 5th on */
            const float w = a[4].f * 1920, h = a[5].f * 1080;
            button_piece(a[2].f * 1920 + w / 64, a[3].f * 1080 + h / 64, w * 23 / 32, h * 23 / 32, a + 7, 1);
        }
        if (g_screen.sprite_count < 64)
            snprintf(g_screen.sprites[g_screen.sprite_count++], 40, "%s", a[1].s);
        if (g_shot)
            fprintf(g_shot, "sprite %s %s %f %f %f %f %f %d %d %d %d\n", a[0].s, a[1].s, a[2].f, a[3].f, a[4].f, a[5].f, a[6].f, a[7].i, a[8].i, a[9].i, a[10].i);
        break;
    }
}

/* A function of the game, which then goes on in the C above. The real ones are as little as 32 bytes
 * apart. GET_PLAYER_PED begins as the real one does. */
static void build(int i)
{
    uint8_t *p = g_base + FN_PLACE[i], *const native_at = g_base + 0x100;
    const uint64_t to = (uint64_t)native;
    memcpy(native_at, &to, 8);
    if (i == F_GET_PLAYER_PED) { /* the real one's first 32 bytes; for player 0 they go on 0x4a further */
        const uint8_t end[] = {0x5b, 0x41, 0x5e, 0x5d}; /* pop rbx, r14, rbp */
        memcpy(p, INJ_START, sizeof(INJ_START));
        memcpy(p + 0x61, end, sizeof(end)), p += 0x61 + sizeof(end);
    }
    *p++ = 0xbe, memcpy(p, &i, 4), p += 4; /* mov esi, i */
    const int32_t far = (int32_t)(native_at - (p + 6));
    *p++ = 0xff, *p++ = 0x25, memcpy(p, &far, 4); /* jmp [native_at] */
}

static uint64_t game(int i, int n, const arg *a)
{
    arg ret[4] = {{0}}, args[32];
    context c = {ret, (uint32_t)n, 0, args};
    memcpy(args, a, sizeof(arg) * (size_t)n);
    ((void (*)(context *))(g_base + FN_PLACE[i]))(&c);
    return ret->u;
}

/* the console's functions inside the game's process */
static uint64_t fake_time(void) { return (uint64_t)g_frame * 16667; }
static int fake_user(int *id) { return *id = 0x1000, 0; }
static int fake_pad(int user, int type, int index) { return user == 0x1000 && !type && !index ? 5 : -1; }
static int fake_read(int handle, void *data)
{
    uint8_t *d = data;
    memset(d, 0, 120);
    memcpy(d, (const void *)&g_buttons, 4), memcpy(d + 4, (const void *)g_sticks, 4), d[8] = g_l2, d[9] = g_r2, d[0x4c] = 1;
    return handle == 5 ? 0 : -1;
}
static int fake_trigger(int handle, const void *e)
{
    if (g_pad_errors)
        return g_pad_errors--, (int)0x80920003;
    g_trigger.calls++, g_trigger.frame = g_frame;
    memcpy(g_trigger.p, e, sizeof(g_trigger.p));
    return handle == 5 ? 0 : -1;
}
static int g_flip = -1, g_flips, g_flip_fails;
static int fake_flip(int handle, int rate) { return handle != 0x51 || g_flip_fails ? (int)0x80290009 : (g_flips++, g_flip = rate, 0); }
static int g_tv_every = 1; /* the TV gets a picture in every so many frames */
static int fake_status(int handle, void *to)
{
    static uint64_t tv[8] = {5000, 0, 7, 7, 7, 7, 7, 7};
    const uint64_t us = (uint64_t)(g_frame / g_tv_every * g_tv_every) * 16667;
    if (tv[1] != us)
        tv[0]++, tv[1] = us;
    return handle != 0x51 ? (int)0x80290009 : (memcpy(to, tv, sizeof(tv)), 0);
}
static int fake_light(int handle, const void *c) { return memcpy(g_light_bar, c, 3), handle == 5 ? 0 : -1; }
static void *fake_mmap(void *hint, size_t size, int prot, int flags, int fd, long off)
{
    CHECK(prot == 3 && flags == 0x1002 && fd == -1 && !off && size == INJ_SIZE);
    g_maps++;
    void *p = mmap(g_given ? NULL : hint, size, prot, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (!g_given && p == hint)
        g_given = (uint64_t)p;
    return p;
}
static int fake_munmap(void *p, size_t size)
{
    CHECK((uint64_t)p != g_given && size == INJ_SIZE);
    return g_unmaps++, munmap(p, size);
}
static intptr_t kernel_dynlib_dlsym(pid_t pid, uint32_t handle, const char *name)
{
    static const struct {
        const char *name;
        void *f;
    } all[] = {{"mmap", fake_mmap}, {"munmap", fake_munmap}, {"sceKernelGetProcessTime", fake_time}, {"socket", socket},
               {"sendto", sendto}, {"sceUserServiceGetInitialUser", fake_user}, {"scePadGetHandle", fake_pad},
               {"scePadReadState", fake_read}, {"scePadSetTriggerEffect", fake_trigger}, {"scePadSetLightBar", fake_light},
               {"sceVideoOutSetFlipRate", fake_flip}, {"sceVideoOutGetFlipStatus", fake_status}};
    (void)pid, (void)handle;
    if (g_missing && !strcmp(name, g_missing))
        return 0;
    for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); i++)
        if (!strcmp(all[i].name, name))
            return (intptr_t)all[i].f;
    return 0;
}

/* The script thread: every frame many scripts ask for the player. */
static void one_frame(void)
{
    const arg me = {.i = 0};
    g_frame++, g_disabled = 0;
    memset(&g_screen, 0, sizeof(g_screen));
    for (int k = 0; k < 5; k++) {
        const uint64_t ped = game(F_GET_PLAYER_PED, 1, &me);
        if ((int)ped != (g_loading ? 0 : g_dead_ped ? 4611 : 4610))
            CHECK(!"the game gets its own answer");
    }
}
static void *script_thread(void *arg_)
{
    (void)arg_;
    while (g_run)
        one_frame(), usleep(300);
    return NULL;
}

/* ---- the player ---- */

static void frames(int n)
{
    while (n--)
        one_frame();
}
static void tap(uint32_t b)
{
    g_buttons = b, frames(3), g_buttons = 0, frames(3);
}
static void taps(uint32_t b, int n)
{
    while (n--)
        tap(b);
}
static int calls(int f) { return g_seen[f].calls; }
#define LAST(name) (g_seen[F_##name].a)
#define FRESH(name) (g_seen[F_##name].frame >= since)
enum { UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80, CIRCLE = 0x2000, CROSS = 0x4000, SQUARE = 0x8000, L1 = 0x400, R1 = 0x800, L2 = 0x100, R2 = 0x200, R3 = 4 };

static const char *g_folder;
static void picture(const char *name)
{
    if (!g_folder)
        return;
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.txt", g_folder, name);
    frames(40);
    g_shot = fopen(path, "w"), frames(1), fclose(g_shot), g_shot = NULL;
}

static int g_udp, g_stats_asked;
static host_stats g_console;
static int packet(char out[1500])
{
    ssize_t n;
    while ((n = recv(g_udp, out, 1499, MSG_DONTWAIT)) >= 0) {
        out[n] = 0;
        if (!strncmp(out, "B ", 2)) /* both as the payload does */
            pads_ask(1, (uint32_t)strtoul(out + 2, NULL, 10));
        else if (!strncmp(out, "P ", 2))
            g_stats_asked++, inj_put(1, g_core_at + CORE_TABLE + offsetof(core_host, stats), &g_console, sizeof(g_console));
        else
            return 1;
    }
    return 0;
}
/* 1 when the core has sent this since the last look */
static int told(const char *what)
{
    char s[1500];
    int yes = 0;
    for (int late = 0; late < 4; late++) { /* on a busy Mac a packet takes its time */
        struct pollfd wait = {.fd = g_udp, .events = POLLIN};
        while (packet(s))
            yes |= strstr(s, what) != NULL;
        if (yes || !*what || poll(&wait, 1, 40) < 0)
            break;
    }
    return yes;
}

/* the pictures of Options and the touchpad are ours, and only those */
static int icons_ours(void)
{
    int ok = 1;
    for (int i = 0; i < FAKE_PIXELS / 4096; i++)
        ok &= !memcmp(g_icon_pixels + 4096 * i, i == 38 || i == 39 ? g_pads_ours[i - 38] : g_icons_were + 4096 * i, 4096);
    return ok;
}
static int icons_back(void) { return !memcmp(g_icon_pixels, g_icons_were, FAKE_PIXELS); }

/* ---- through the menu by the names on the screen ---- */

static const char *lit(void) /* the name of the lit row, once the bar has come to rest */
{
    float was = -1;
    for (int i = 0; i < 40 && (i < 3 || was - g_screen.bar > 0.3f || g_screen.bar - was > 0.3f); i++)
        was = g_screen.bar, frames(1);
    for (int i = 0; i < g_screen.texts; i++)
        if (g_screen.bar && g_screen.text[i].y > g_screen.bar - 8 && g_screen.text[i].y < g_screen.bar + 8)
            return g_screen.text[i].text;
    CHECK(!g_screen.bar || !"the bar lies on a row");
    return "";
}
static int shows(const char *text)
{
    for (int i = 0; i < g_screen.texts; i++)
        if (strstr(g_screen.text[i].text, text))
            return 1;
    return 0;
}
static int at_row(int *of) /* from "3 / 17" */
{
    int at = 0, n = 0;
    for (int i = 0; i < g_screen.texts; i++)
        if (sscanf(g_screen.text[i].text, "%d / %d", &at, &n) == 2)
            break;
    if (of)
        *of = n;
    return at;
}
static int go(const char *name)
{
    int n;
    char s[96];
    lit(), at_row(&n);
    for (int i = 0; i <= n; i++, tap(DOWN)) {
        snprintf(s, sizeof(s), "%s", lit());
        const size_t most = strlen(s);
        if (!strcmp(s, name) || (most > 3 && !strcmp(s + most - 3, "...") && !strncmp(s, name, most - 3)))
            return 1;
    }
    printf("  no row \"%s\" on \"%s\"\n", name, g_screen.title);
    return 0;
}
static void do_row(const char *name) { CHECK(go(name)), tap(CROSS); }
static void toggle(void)
{
    g_buttons = R3, frames(2), g_buttons = R3 | RIGHT, frames(2), g_buttons = 0, frames(3);
}
/* opens the menu and goes down `path`: names with a / between */
static void open_at(const char *path)
{
    char s[200], *next = s;
    toggle(), snprintf(s, sizeof(s), "%s", path);
    for (char *name; (name = strsep(&next, "/"));)
        do_row(name);
}

/* every row of the page, and of those behind it */
static int g_rows, g_pages;
static int g_part, g_parts = 1; /* PART=k/n: only every nth of the first page's rows, for runs side by side */
static void every_row(int deep)
{
    int n, before = 0, done = 0;
    char title[80];
    lit(), snprintf(title, sizeof(title), "%s", g_screen.title);
    at_row(&n), g_pages++;
    CHECK(*title);
    if (!n)
        CHECK(shows("here") || shows("empty") || shows("first") || shows("brought") || shows("gone"));
    for (int at; n && (at = at_row(NULL)) > before; before = at, tap(DOWN), lit()) {
        char name[96];
        snprintf(name, sizeof(name), "%s", lit());
        CHECK(*name && strcmp(name, "NULL"));
        if (n > 60 && ++done > 3) /* a long list: its first rows, and its last */
            break;
        if (!deep && at % g_parts != g_part)
            continue;
        g_rows++;
        if (!deep && getenv("PAGES"))
            printf("  %s: %d rows so far\n", name, g_rows);
        const int shrinks = !strcmp(title, "Forget a place") || !strcmp(title, "What I brought"); /* its rows go when they are used */
        if (shrinks && ++done > 2)
            break;
        if (!strcmp(name, "Make vanish") || !strcmp(name, "Die") || (deep == 0 && !strcmp(name, "Favourites")))
            continue;
        tap(CROSS), lit();
        int now_n;
        at_row(&now_n);
        if (strcmp(g_screen.title, title) || (!shrinks && now_n != n && strcmp(lit(), name))) {
            if (!strcmp(g_screen.title, title))
                CHECK(!"a page and the one before have different names"), printf("  \"%s\"\n", title);
            if (deep < 6)
                every_row(deep + 1);
            tap(CIRCLE), lit();
            if (strcmp(g_screen.title, title) || (!shrinks && strcmp(lit(), name))) /* back on the row it was opened from */
                CHECK(!"back to the page before"), printf("  from \"%s\" to \"%s\", \"%s\"\n", name, g_screen.title, lit());
        } else
            frames(20), tap(RIGHT), frames(10), tap(LEFT), tap(LEFT), tap(RIGHT);
    }
    if (n > 60)
        tap(UP), tap(R1), tap(L1), tap(CROSS);
}
static uint32_t key_of(const char *path)
{
    uint32_t key = 2166136261u;
    for (; *path; path++)
        if (*path != '/')
            key = (key ^ (uint8_t)*path) * 16777619u;
    return key;
}

static int g_bullets;
static void bullet(void) { g_bullets++; }
static void script_shoots(void) { ((void (*)(void))(g_base + INJ_BULLETS))(); }
static int patient(uint32_t pid) { return (void)pid, 1; }
static int g_patience;
static int impatient(uint32_t pid) { return (void)pid, g_patience-- > 0; }
static int closing(uint32_t pid) { return (void)pid, g_patience-- > 0 ? 1 : -1; }

static void lengths(void)
{
    static const struct {
        const char *code;
        unsigned length, rel;
    } all[] = {{"\x55", 1, 0}, {"\x41\x57", 2, 0}, {"\x48\x89\xe5", 3, 0}, {"\x48\x83\xec\x18", 4, 0}, {"\x48\x81\xec\x18\x01\0\0", 7, 0},
               {"\x48\x8b\x47\x10", 4, 0}, {"\x8b\x38", 2, 0}, {"\x48\x8b\x05\x44\x33\x22\x11", 7, 3}, {"\xe8\1\2\3\4", 5, 1},
               {"\x48\x8b\x04\x24", 4, 0}, {"\x48\x8b\x44\x24\x08", 5, 0}, {"\x48\x8b\x84\x24\x08\1\0\0", 8, 0},
               {"\xf3\x0f\x10\x47\x08", 5, 0}, {"\x0f\x28\xc1", 3, 0}, {"\x31\xc0", 2, 0}, {"\xb8\1\0\0\0", 5, 0},
               {"\x48\xb8\1\2\3\4\5\6\7\x08", 10, 0}, {"\x48\xc7\x07\0\0\0\0", 7, 0}, {"\x4c\x8d\x04\x25\0\0\0\0", 8, 0},
               {"\xc7\x05\1\2\3\4\0\0\0\0", 10, 2}, {"\xeb\x10", 0, 0}, {"\xe9\0\0\0\0", 0, 0}, {"\x74\x10", 0, 0},
               {"\xc3", 0, 0}, {"\xff\x25\0\0\0\0", 0, 0}, {"\x0f\x84\0\0\0\0", 0, 0}, {"\xc5\xf8\x77", 0, 0}};
    for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
        unsigned rel, n = inj_length((const uint8_t *)all[i].code, &rel);
        if (n != all[i].length || rel != all[i].rel)
            printf("  instruction %u: %u, %u\n", i, n, rel);
        CHECK(n == all[i].length && rel == all[i].rel);
    }
}

/* What the game does at its start for each function: mov rcx, hash; lea rdx, [function]. */
static uint32_t g_at_home[F_COUNT];
static void registers(int i, uint32_t at, uint32_t function)
{
    const int32_t far = (int32_t)(function - (at + 17));
    memcpy(g_base + at, "\x48\xb9", 2), memcpy(g_base + at + 2, &FN_HASH[i], 8);
    memcpy(g_base + at + 10, "\x48\x8d\x15", 3), memcpy(g_base + at + 13, &far, 4);
}

/* the other way: the hash waits in r13 while its neighbour is registered */
static void registers_kept(int i, uint32_t hash_at, uint32_t at, uint32_t function)
{
    const int32_t far = (int32_t)(function - (at + 7)), other = 0x100;
    memcpy(g_base + hash_at, "\x49\xbd", 2), memcpy(g_base + hash_at + 2, &FN_HASH[i], 8);
    memcpy(g_base + at - 21, "\x48\x8d\x15", 3), memcpy(g_base + at - 18, &other, 4);
    memcpy(g_base + at - 14, "\xff\xc3\x49\x8d\x4d\x01\x49\x89\x4c\xc6\x48", 11);
    memcpy(g_base + at, "\x48\x8d\x0d", 3), memcpy(g_base + at + 3, &far, 4);
    memcpy(g_base + at + 7, "\xff\xc3\x4d\x89\x6c\xc6\x48", 7);
}

int main(int argc, char **argv)
{
    pthread_t thread;
    setvbuf(stdout, NULL, _IOLBF, 0);
    core_host host = {.triggers = 100, .light = 1, .menu = !getenv("NO_TRAINER"), .buttons = 1, .fps = 30};
    struct sockaddr_in at = {.sin_len = sizeof(at), .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t size = sizeof(at);
    g_folder = argc > 1 ? argv[1] : NULL;
    if (getenv("PART"))
        sscanf(getenv("PART"), "%d/%d", &g_part, &g_parts);
    host.report = g_part != 3; /* one part without */
    if (g_part) /* every part with another picture */
        g_wide = g_part == 1 ? 3840 : g_part == 2 ? 1920 : 2560;
    g_udp = socket(AF_INET, SOCK_DGRAM, 0);
    setsockopt(g_udp, SOL_SOCKET, SO_RCVBUF, &(int){6 << 20}, sizeof(int)); /* it isn't read all the time, as the payload does */
    bind(g_udp, (struct sockaddr *)&at, sizeof(at)), getsockname(g_udp, (struct sockaddr *)&at, &size);
    host.port = ntohs(at.sin_port);
    snprintf(host.options, KEPT, "%08x:1,%08x:99,12345678:1,", key_of("Player/Endless stamina"), key_of("Player/Swimming"));
    if (!host.menu)
        snprintf(host.options + strlen(host.options), 32, "%08x:1,", key_of("Settings/Quick buttons"));
    snprintf(host.favourites, KEPT, "%08x,0badf00d,", key_of("Player/Endless stamina"));
    strcpy(host.places, "100,200,30,");
    lengths();

    g_base = mmap(NULL, GAME_SIZE, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (g_base == MAP_FAILED) {
        perror("the made-up game's memory");
        return 1;
    }
    *(uint32_t *)(g_base + 0x83ec41c) = g_wide;
    g_icons = mmap(NULL, FAKE_VIRTUAL, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    g_icon_pixels = mmap(NULL, FAKE_PIXELS, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    fake_dictionary(g_icons, g_icon_pixels), memcpy(g_icons_were, g_icon_pixels, FAKE_PIXELS);
    uint32_t *const site = (uint32_t *)(g_base + FN_PLACE[F_GET_PLAYER_PED]), *const cave = (uint32_t *)(g_base + INJ_CAVE);
    const uint32_t online = FN_PLACE[F_NETWORK_IS_SESSION_STARTED];
    CHECK(!online || online > 0x400000); /* when it's known, this test still places the rest */
    for (int i = 1; i < F_COUNT; i++)
        if (!FN_PLACE[i])
            FN_PLACE[i] = 0x1000000 + (uint32_t)i * 0x100;
    for (int i = 1; i < F_COUNT; i++)
        build(i);
    give_scripts_effects();
    uint8_t before[32];
    memcpy(before, site, sizeof(before));

    /* what it refuses, and that the game is then as it was */
    g_quiet = 1;
    uint32_t keep = FN_PLACE[F_NETWORK_IS_SESSION_STARTED];
    FN_PLACE[F_NETWORK_IS_SESSION_STARTED] = 0;
    CHECK(inject(1, (uint64_t)g_base, &host, patient) != NULL); /* can't tell story mode from online */
    FN_PLACE[F_NETWORK_IS_SESSION_STARTED] = keep;
    cave[8] = 1;
    CHECK(inject(1, (uint64_t)g_base, &host, patient) != NULL); /* someone else's code */
    cave[8] = 0;
    *(uint8_t *)site = 0xe9;
    CHECK(inject(1, (uint64_t)g_base, &host, patient) != NULL); /* someone else's hook */
    *(uint8_t *)site = 0xeb;
    CHECK(inject(1, (uint64_t)g_base, &host, patient) != NULL); /* code it doesn't know */
    memcpy(site, before, sizeof(before)), ((uint8_t *)site)[26] ^= 1; /* the same function, of another build */
    CHECK(strstr(inject(1, (uint64_t)g_base, &host, patient), "isn't the 1.32"));
    memcpy(g_base + FN_PLACE[F_GET_PLAYER_PED], before, sizeof(before));
    g_patience = 3;
    CHECK(inject(1, (uint64_t)g_base, &host, impatient) != NULL); /* no script runs */
    CHECK(!memcmp(site, before, sizeof(before)) && all_zero((uint8_t *)cave, INJ_LEN));
    g_patience = 3;
    CHECK(inject(1, (uint64_t)g_base, &host, closing) != NULL); /* the game closes: nothing is written any more */
    CHECK(memcmp(site, before, 5) && !all_zero((uint8_t *)cave, INJ_LEN));
    memcpy(site, before, sizeof(before)), memset(cave, 0, INJ_LEN);
    g_missing = "munmap";
    CHECK(inject(1, (uint64_t)g_base, &host, patient) != NULL);
    CHECK(!memcmp(site, before, sizeof(before)) && all_zero((uint8_t *)cave, INJ_LEN));
    g_missing = NULL;

    /* A copy whose functions lie elsewhere, as an American one could: their hashes lead to them. */
    for (int i = 1; i < F_COUNT; i++) {
        registers(i, 0x2400000 + 32 * (uint32_t)i, FN_PLACE[i]);
        g_at_home[i] = FN_PLACE[i];
        if (i != F_GET_FRAME_COUNT)
            FN_PLACE[i] = 0x1111;
    }
    registers(F_GET_FRAME_COUNT, 0x23fff00, 0x2222); /* registered twice: the place we know counts */
    memset(g_base + 0x2400000 + 32 * F__ENABLE_HUD_CONTEXT, 0, 32);
    registers_kept(F__ENABLE_HUD_CONTEXT, 0x23f0000 - 6, 0x23f0040, g_at_home[F__ENABLE_HUD_CONTEXT]);
    memset(g_base + 0x2400000 + 32 * F_CREATE_PED, 0, 32);
    CHECK(strstr(inject(1, (uint64_t)g_base, &host, patient), "lacks 1 of the")); /* not with one of them missing */
    CHECK(FN_PLACE[F_GET_PLAYER_PED] == 0x1111 && !memcmp(site, before, sizeof(before)) && all_zero((uint8_t *)cave, INJ_LEN));
    registers(F_CREATE_PED, 0x6b00000 - 5, g_at_home[F_CREATE_PED]); /* far from the others: found all the same */
    CHECK(!find_functions(1, (uint64_t)g_base) && !memcmp(FN_PLACE, g_at_home, sizeof(g_at_home)));

    g_run = 1, pthread_create(&thread, NULL, script_thread, NULL);
    g_refuse_exec = 1;
    CHECK(inject(1, (uint64_t)g_base, &host, patient) != NULL);
    CHECK(!memcmp(site, before, sizeof(before)) && all_zero((uint8_t *)cave, INJ_LEN));
    usleep(20000);
    munmap((void *)g_given, INJ_SIZE);
    g_refuse_exec = 0, g_given = 0, g_quiet = 0;

    /* the end of SHOOT_SINGLE_BULLET_BETWEEN_COORDS, and what it calls: mov rax, bullet; jmp rax */
    uint8_t call_it[6] = {0xe8, [5] = 0xc3}, jump_it[12] = {0x48, 0xb8, [10] = 0xff, 0xe0};
    const int32_t way = (int32_t)(INJ_BULLETS_TO - (INJ_BULLETS + 5));
    void (*const hit)(void) = bullet;
    memcpy(call_it + 1, &way, 4), memcpy(g_base + INJ_BULLETS, call_it, 6);
    memcpy(jump_it + 2, &hit, 8), memcpy(g_base + INJ_BULLETS_TO, jump_it, 12);
    const char *wrong = inject(1, (uint64_t)g_base, &host, patient);
    if (wrong)
        printf("  %s\n", wrong);
    CHECK(!wrong);
    usleep(50000);
    g_run = 0, pthread_join(thread, NULL);
    CHECK(g_maps - g_unmaps == 2); /* the refused time's, and this one's: every other was given back */
    CHECK(told("the core runs inside the game"));

    /* the triggers */
    frames(60);
    CHECK(g_trigger.calls >= 1 && g_trigger.p[0] && g_light_bar[0] == 200);
    int since = g_frame, before_calls = g_trigger.calls;
    frames(30);
    CHECK(g_trigger.calls == before_calls); /* nothing changed: nothing sent */
    g_shooting = 1, g_rounds = 5, frames(1);
    CHECK(g_trigger.calls > before_calls && g_trigger.frame == g_frame && g_trigger.p[0] & 2); /* the kick, in the same frame */
    g_shooting = 0, frames(60);
    before_calls = g_trigger.calls, g_weapon = 0x31b7b9fe, frames(20);
    CHECK(g_trigger.calls > before_calls && told("in hand: 0x31b7b9fe"));
    before_calls = g_trigger.calls, g_paused = 1, frames(20);
    CHECK(g_trigger.calls > before_calls && !g_trigger.p[8] && !g_trigger.p[64]); /* let go in the pause menu */
    g_paused = 0, g_pad_errors = 2, frames(60);
    CHECK(told("trigger effects: 0x80920003") && g_trigger.p[64]); /* refused, then sent again */
    g_wanted = 3, frames(80);
    CHECK(g_light_bar[1] == 0 && (g_light_bar[0] == 255 || g_light_bar[2] == 255));
    g_wanted = 0;

    /* the game's own pictures of the buttons */
    for (int i = 0; i < 200 && !g_pads.root; i++)
        frames(1), told("");
    CHECK(g_pads.root == (uint64_t)g_icons), frames(40);
    CHECK(icons_ours());

    /* menu=0, the launcher's Trainer Menu switched off: all of the above, and nothing of the menu */
    if (!host.menu) {
        since = g_frame, told(""), toggle(), frames(20);
        CHECK(!g_screen.sprite_count && !calls(F_DRAW_RECT) && !calls(F_DRAW_SPRITE));
        static const uint32_t PRESSED[] = {R3, R3 | LEFT, R3 | UP, R3 | DOWN, R3 | RIGHT, CROSS, 0};
        for (unsigned i = 0; i < sizeof(PRESSED) / sizeof(PRESSED[0]); i++) { /* the game keeps every button */
            g_buttons = PRESSED[i], frames(2);
            CHECK(!g_disabled);
        }
        frames(300);
        CHECK(!calls(F_SET_PED_RESET_FLAG) && !calls(F_SET_PLAYER_INVINCIBLE) && !calls(F_REQUEST_MODEL));
        CHECK(!told("S options=")); /* what was kept stays as it is in settings.ini */
        printf("%d/%d checks passed\n", g_all - g_bad, g_all);
        return g_bad != 0;
    }

    /* what was kept from the last time */
    CHECK(!calls(F_DRAW_RECT));
    CHECK(calls(F_SET_PED_RESET_FLAG) > 50 && LAST(SET_PED_RESET_FLAG)[1].i == 6); /* Endless stamina */
    CHECK(!calls(F_SET_PLAYER_INVINCIBLE) && !calls(F_REQUEST_MODEL)); /* and nothing else */

    /* opening it */
    g_buttons = R3, frames(2);
    CHECK(g_disabled & RIGHT && !(g_disabled & (CROSS | CIRCLE | L1 | L2 | R2)));
    g_buttons = R3 | RIGHT, frames(2);
    CHECK(g_disabled & RIGHT);
    g_buttons = 0, frames(2);
    const uint32_t ours = CROSS | CIRCLE | SQUARE | L1 | R1 | UP | DOWN | LEFT | RIGHT;
    CHECK(g_screen.sprite_count > 20 && (g_disabled & ours) == ours && !(g_disabled & (L2 | R2)));
    CHECK(!strcmp(lit(), "Favourites") && at_row(NULL) == 1);
    CHECK(g_screen.buttons == 3); /* cross, circle, square: each sign in the middle of its button */
    for (int i = 0; i < g_screen.buttons; i++) {
        CHECK(fabsf(g_screen.button[i].left + g_screen.button[i].right - 2 * g_screen.button[i].x) < 0.1f && g_screen.button[i].right - g_screen.button[i].left > 14);
        CHECK(fabsf(g_screen.button[i].top + g_screen.button[i].bottom - 2 * g_screen.button[i].y) < 0.1f && g_screen.button[i].bottom - g_screen.button[i].top > 14);
    }
    picture("01-main");
    int rows; /* a page with headings: the number is that of the option, the last one is the last */
    do_row("Settings"), lit();
    CHECK(at_row(&rows) == 1 && rows == 8);
    tap(UP), lit();
    CHECK(at_row(NULL) == rows), tap(DOWN), tap(CIRCLE);
    CHECK(go("Favourites"));
    do_row("Favourites");
    CHECK(!strcmp(lit(), "Endless stamina"));
    tap(CIRCLE), do_row("Player");
    CHECK(!strcmp(g_screen.title, "Player") || (frames(1), !strcmp(g_screen.title, "Player")));
    picture("02-player");

    /* the player */
    since = g_frame, g_health = 50, do_row("Fill health and cores");
    CHECK(FRESH(SET_ENTITY_HEALTH) && LAST(SET_ENTITY_HEALTH)[0].i == 4610 && LAST(SET_ENTITY_HEALTH)[1].i == 200);
    CHECK(LAST(_SET_ATTRIBUTE_CORE_VALUE)[1].i == 2 && LAST(_SET_ATTRIBUTE_CORE_VALUE)[2].i == 100);
    since = g_frame, do_row("Can't be hurt");
    CHECK(FRESH(SET_PLAYER_INVINCIBLE) && LAST(SET_PLAYER_INVINCIBLE)[1].i == 1 && LAST(SET_ENTITY_INVINCIBLE)[0].i == 4610);
    before_calls = calls(F_SET_PLAYER_INVINCIBLE), frames(50);
    CHECK(calls(F_SET_PLAYER_INVINCIBLE) == before_calls + 50 * 5 / 5); /* in every frame: missions undo it */
    g_dead_ped = 1, frames(3);
    CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 1 && LAST(SET_ENTITY_INVINCIBLE)[0].i == 4611); /* a new character */
    g_dead_ped = 0, frames(3);
    picture("03-player-on");
    tap(CROSS); /* can be hurt again */
    CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 0);
    /* high jumps, and the end of a flight, land softly */
    before_calls = calls(F_SET_PLAYER_INVINCIBLE), CHECK(go("Jumping")), tap(RIGHT), g_in_air = 1, frames(9), g_in_air = 0, frames(90);
    CHECK(calls(F_SET_PLAYER_INVINCIBLE) == before_calls), tap(RIGHT), frames(9), CHECK(calls(F_SET_PLAYER_INVINCIBLE) == before_calls);
    g_in_air = 1, frames(200), CHECK(calls(F_SET_PLAYER_INVINCIBLE) == before_calls + 1 && LAST(SET_PLAYER_INVINCIBLE)[1].i == 1);
    g_in_air = 0, frames(30), CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 1), frames(40), CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 0);
    taps(LEFT, 2), before_calls = calls(F_SET_PLAYER_INVINCIBLE), CHECK(go("Flying")), tap(RIGHT), frames(80);
    CHECK(calls(F_SET_PLAYER_INVINCIBLE) == before_calls), tap(LEFT), g_in_air = 1, frames(100), CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 1);
    g_in_air = 0, frames(70), CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 0 && calls(F_SET_PLAYER_INVINCIBLE) == before_calls + 2);
    /* drunk: the walk, the camera and the blur once, the drink itself in every frame */
    CHECK(go("Drunk")), tap(RIGHT), frames(3);
    CHECK(!strcmp(LAST(_SET_PED_DESIRED_LOCO_MOTION_TYPE)[1].s, "slightly drunk") && LAST(SHAKE_GAMEPLAY_CAM)[1].f == 0.1f && LAST(SET_PED_IS_DRUNK)[1].i == 1);
    CHECK(!strcmp(LAST(ANIMPOSTFX_PLAY)[0].s, "PlayerDrunk01") && LAST(_ANIMPOSTFX_SET_STRENGTH)[1].f == 0.1f);
    before_calls = calls(F_SHAKE_GAMEPLAY_CAM), drank = calls(F__SET_PED_DRUNKNESS), frames(300);
    CHECK(calls(F_SHAKE_GAMEPLAY_CAM) == before_calls && calls(F__SET_PED_DRUNKNESS) == drank + 300);
    CHECK(LAST(_SET_PED_DRUNKNESS)[2].f == 0.1f && LAST(_SET_PED_MOTIVATION)[1].i == 10 && LAST(_SET_PED_MOTIVATION)[2].f == 0.1f);
    taps(RIGHT, 9), CHECK(!strcmp(LAST(_SET_PED_DESIRED_LOCO_MOTION_TYPE)[1].s, "very_drunk") && LAST(SHAKE_GAMEPLAY_CAM)[1].f == 1);
    since = g_frame, taps(LEFT, 10), CHECK(FRESH(STOP_GAMEPLAY_CAM_SHAKING) && FRESH(_CLEAR_PED_DESIRED_LOCO_MOTION_TYPE) && !LAST(SET_PED_IS_DRUNK)[1].i);
    CHECK(FRESH(ANIMPOSTFX_STOP) && !LAST(_SET_PED_DRUNKNESS)[1].i && LAST(_SET_PED_MOTIVATION)[2].f == 0);
    drank = calls(F__SET_PED_DRUNKNESS), frames(100), CHECK(calls(F__SET_PED_DRUNKNESS) == drank); /* then nothing at all */
    CHECK(go("Invisible"));
    told(""), tap(SQUARE);
    char want[80];
    snprintf(want, sizeof(want), "S favourites=%08x,%08x,", key_of("Player/Endless stamina"), key_of("Player/Invisible"));
    CHECK(told(want));
    tap(SQUARE), tap(CIRCLE);

    /* weapons */
    do_row("Weapons"), picture("04-weapons");
    CHECK(go("Damage"));
    since = g_frame, taps(RIGHT, 2);
    CHECK(FRESH(SET_PLAYER_WEAPON_DAMAGE_MODIFIER) && LAST(SET_PLAYER_WEAPON_DAMAGE_MODIFIER)[1].f == 5);
    before_calls = calls(F_GIVE_WEAPON_TO_PED), do_row("Give every weapon"), frames(90);
    CHECK(calls(F_GIVE_WEAPON_TO_PED) == before_calls + 68 && LAST(GIVE_WEAPON_TO_PED)[2].i == 150);
    CHECK(LAST(GIVE_WEAPON_TO_PED)[7].f == 0.5f && (uint32_t)LAST(GIVE_WEAPON_TO_PED)[9].i == 0x2cd419dc);
    do_row("Give a weapon");
    CHECK(!strcmp(lit(), "Revolvers")), picture("05-weapon-kinds");
    tap(CROSS), CHECK(!strcmp(g_screen.title, "Revolvers") || (lit(), !strcmp(g_screen.title, "Revolvers")));
    taps(DOWN, 3), picture("06-weapon-card");
    since = g_frame, do_row("Cattleman Revolver");
    CHECK(FRESH(GIVE_WEAPON_TO_PED) && (uint32_t)LAST(GIVE_WEAPON_TO_PED)[1].i == 0x169f59f7 && LAST(GIVE_WEAPON_TO_PED)[3].i == 1);
    g_buttons = DOWN, frames(60), g_buttons = 0, frames(2); /* held: it goes on by itself */
    CHECK(strcmp(lit(), "Cattleman Revolver"));
    taps(CIRCLE, 2), do_row("Magic bullets"), do_row("Explosive rounds"), picture("07-magic");
    toggle();
    since = g_frame, g_shooting = 1, frames(2), g_shooting = 0, frames(2);
    CHECK(FRESH(ADD_OWNED_EXPLOSION) && LAST(ADD_OWNED_EXPLOSION)[4].i == 22 && LAST(ADD_OWNED_EXPLOSION)[1].f == g_at[0] + 20);

    /* travel */
    open_at("Travel"), picture("08-travel");
    do_row("Go to the map marker"), frames(200);
    CHECK(g_at[0] == -300 && g_at[1] == 800 && g_at[2] == 56);
    g_ground = 0, tap(CROSS), frames(300);
    CHECK(g_at[0] == -300 && g_at[2] == 56 && calls(F_GET_GROUND_Z_FOR_3D_COORD) > 14); /* none found: back */
    g_mounted = 1, frames(2), told(""), do_row("Keep this place");
    CHECK(told("S places=100,200,30,-300,800,56,"));
    g_at[0] = 5, do_row("My places"), lit(), picture("09-places"), tap(DOWN), tap(CROSS);
    CHECK(g_at[0] == -300 && LAST(SET_ENTITY_COORDS_NO_OFFSET)[0].i == 7001); /* on the horse, it is the horse that moves */
    g_mounted = 0, tap(CIRCLE), do_row("Towns"), lit(), picture("10-towns"), taps(CIRCLE, 2);

    /* money, the satchel, honor */
    do_row("Money, law and honor"), picture("11-money");
    CHECK(go("Amount") && !strcmp(lit(), "Amount")), do_row("Add it");
    CHECK(LAST(_MONEY_INCREMENT_CASH_BALANCE)[0].i == 10000);
    do_row("Highest honor");
    CHECK(shows("Load your save first")); /* the story's numbers aren't there yet */
    static uint64_t block[0x40000];
    ((uint64_t *)(g_base + 0x940f7b8))[0] = (uint64_t)block, g_base[0x940f9b8] = 1;
    tap(CROSS);
    CHECK((int)block[11170] == 240 && LAST(STAT_ID_SET_INT)[1].i == 240);
    block[7898] = 1 << 6, do_row("Lowest honor");
    CHECK((int)block[11170] == -320 && !calls(F__DATABINDING_WRITE_DATA_INT));
    /* the bar on the screen and the picture in the pause menu: where the game keeps their handles */
    static uint64_t eighth[0x40000];
    uint64_t *icons = &eighth[1954819 & 0x3ffff];
    for (int i = 4; i < 50; i++)
        icons[i] = 900 + (uint64_t)i;
    ((uint64_t *)(g_base + 0x940f7b8))[7] = (uint64_t)eighth, g_base[0x940f9b8 + 7] = 1;
    icons[0] = 12, tap(CROSS); /* something else is there: nothing is written */
    CHECK(!calls(F__DATABINDING_WRITE_DATA_INT) && !icons[2]);
    icons[0] = 900, tap(CROSS);
    CHECK(LAST(_DATABINDING_WRITE_DATA_INT)[0].i == 904 && LAST(_DATABINDING_WRITE_DATA_INT)[1].i == 1);
    CHECK((int)icons[1] == 54000 && icons[2] == 1 && LAST(_ENABLE_HUD_CONTEXT)[0].u == 0x074132ef);
    CHECK(!strcmp(g_bar_text[0], "pausemenu_player"));
    static const struct { const char *row; int level; const char *picture; } bars[] = {
        {"In the middle", 9, "HONOR_GOOD_1"}, {"Good", 12, "HONOR_GOOD_4"}, {"Highest honor", 16, "HONOR_GOOD_8"},
        {"Bad", 5, "HONOR_BAD_4"}, {"Lowest honor", 1, "HONOR_BAD_8"}};
    for (unsigned i = 0; i < 5; i++) {
        do_row(bars[i].row);
        CHECK(LAST(_DATABINDING_WRITE_DATA_INT)[1].i == bars[i].level && !strcmp(g_bar_text[1], bars[i].picture));
    }
    icons[2] = 0, do_row("Keep my honor as it is"), *(int *)&block[11170] = 5, frames(3);
    CHECK((int)block[11170] == -320 && !icons[2]), tap(CROSS), tap(CIRCLE); /* kept without showing the bar */
    do_row("Satchel"), do_row("Give something"), do_row("Tonics and medicine"), lit(), tap(DOWN), tap(CROSS), frames(3), picture("12-satchel");
    const uint32_t tonic = (uint32_t)LAST(_INVENTORY_ADD_ITEM_WITH_GUID)[3].i;
    int words_ = 0;
    for (int i = 0; i < g_screen.texts; i++)
        for (int k = strncmp(g_screen.text[i].text, "Thing ", 6) ? 99 : (words_++, 0); k < i; k++)
            CHECK(g_screen.text[i].x != g_screen.text[k].x || strcmp(g_screen.text[i].text, g_screen.text[k].text)); /* every row its own word */
    CHECK(words_ > 5);
    CHECK(*bag_count(tonic) == 5 && shows("x5"));
    g_full_bag = 1, tap(CROSS), CHECK(shows("can't take more")), g_full_bag = 0;
    taps(CIRCLE, 2), do_row("Cross will"), do_row("What you carry"), lit(), picture("13-carried");
    CHECK(at_row(NULL) == 1), tap(CROSS);
    CHECK(*bag_count(tonic) == 0), frames(40), CHECK(shows("Your satchel is empty"));
    tap(CIRCLE), do_row("Cross will"), do_row("What you use comes back"), tap(CIRCLE), toggle();
    *bag_count(tonic) = 5, frames(60), *bag_count(tonic) = 4, frames(60);
    CHECK(*bag_count(tonic) == 5);

    /* people, animals and things */
    open_at("Spawner"), picture("14-spawner");
    CHECK(go("People and animals")), tap(RIGHT), do_row("People"), do_row("Story characters"), lit(), picture("15-people");
    since = g_frame, tap(CROSS), frames(5);
    CHECK(FRESH(CREATE_PED) && FRESH(SET_PED_AS_GROUP_MEMBER) && FRESH(GIVE_DELAYED_WEAPON_TO_PED) && FRESH(SET_MODEL_AS_NO_LONGER_NEEDED));
    const int friend_ = LAST(SET_PED_AS_GROUP_MEMBER)[0].i;
    taps(CIRCLE, 2), do_row("Wagons and boats"), do_row("Wagons"), tap(CROSS), frames(5);
    CHECK(FRESH(CREATE_VEHICLE) && FRESH(SET_PED_INTO_VEHICLE)), taps(CIRCLE, 2);
    do_row("Any clothes"), do_row("Anyone"), frames(5), do_row("Any clothes");
    CHECK(LAST(_EQUIP_META_PED_OUTFIT_PRESET)[0].i == g_next_entity - 1 && LAST(_EQUIP_META_PED_OUTFIT_PRESET)[1].i < 3);
    do_row("What I brought"), lit(), picture("16-brought");
    CHECK(at_row(NULL) == 1), tap(CROSS), lit(), picture("17-orders");
    do_row("Freeze in place");
    CHECK(LAST(FREEZE_ENTITY_POSITION)[0].i == friend_);
    do_row("Make vanish"), frames(80);
    CHECK(is_gone(friend_) && shows("gone")), taps(CIRCLE, 3);
    do_row("Horse"), picture("18-horse"), do_row("Bring a new horse"), lit(), picture("19-breeds"), tap(CROSS), tap(DOWN), lit(), picture("20-horses");
    since = g_frame, tap(CROSS), frames(5);
    CHECK(FRESH(SET_PED_ONTO_MOUNT) && LAST(SET_PED_ONTO_MOUNT)[2].i == -1), taps(CIRCLE, 3);

    g_driving = 1, do_row("Wagons, boats and trains"), do_row("Drive to the map marker by itself"), picture("32-wagon");
    CHECK(LAST(TASK_VEHICLE_DRIVE_TO_COORD)[1].i == 7002 && LAST(TASK_VEHICLE_DRIVE_TO_COORD)[2].f == -300), tap(CIRCLE), g_driving = 0;

    /* the world, and the menu's own page */
    told(""), do_row("World"), CHECK(told("menu page: World") == host.report), CHECK(go("Time of day")), tap(LEFT);
    CHECK(told("menu: Time of day = 11:00") == host.report);
    frames(310), CHECK(told("report: 60.0 fps, clock 12.34, at ") == host.report);
    frames(310), CHECK(told(", in control 1, within 60 m: people ") == host.report);
    CHECK(LAST(SET_CLOCK_TIME)[0].i == 11 && !LAST(SET_CLOCK_TIME)[1].i);
    CHECK(go("Weather")), picture("21-world"), tap(LEFT);
    CHECK((uint32_t)LAST(SET_WEATHER_TYPE)[0].i == 0xb17f6111);
    script_shoots(), CHECK(g_bullets == 1);
    CHECK(go("No invisible snipers")), tap(CROSS), script_shoots(), CHECK(g_bullets == 1);
    tap(CROSS), script_shoots(), CHECK(g_bullets == 2), tap(CIRCLE);
    do_row("Look of the game"), told("");
    CHECK(go("Frame rate") && !g_flips), tap(RIGHT);
    CHECK(shows("can't be changed right now") && shows("30 fps") && !g_flips && !told("S fps=")); /* the screen isn't open yet */
    *(int *)(g_base + 0x91c09f0) = 0x51, tap(RIGHT);
    CHECK(g_flips == 1 && !g_flip && shows("60 fps") && told("S fps=60"));
    tap(RIGHT), CHECK(g_flips == 2 && !g_flip && shows("No limit") && told("S fps=0")), tap(LEFT);
    tap(LEFT), CHECK(g_flips == 4 && g_flip == 1 && told("S fps=30"));
    /* the numbers on the screen: first only what the core knows itself */
    CHECK(go("On the screen")), told(""), g_stats_asked = 0, tap(RIGHT), frames(80);
    CHECK(shows("60 fps") && !shows("1% low") && told("S stats=1") && (host.report || !g_stats_asked)), taps(RIGHT, 2);
    CHECK(shows("Performance") && told("S stats=3")), frames(300), told(""); /* the tests' own clock is fast */
    CHECK(shows("60 fps") && shows("16.7 ms") && shows("1% low 60") && !shows("CPU") && !shows("Fan and power") && g_stats_asked);
    g_console = (host_stats){62, 3500, 61, 2230, 66, 41, 158, 1934, 2187}, told(""), frames(65), told(""), frames(65), told(""), frames(2);
    CHECK(shows("62%") && shows("3.50 GHz") && shows("61 \302\260C") && shows("2.23 GHz") && shows("66 \302\260C"));
    CHECK(shows("Fan and power") && shows("41%") && shows("158 W") && shows("1.88 GB")), picture("22-numbers");
    g_tv_every = 2, frames(100), CHECK(shows("30 fps") && shows("33.3 ms") && shows("1% low 30")); /* what the TV gets counts */
    g_tv_every = 200, frames(400), CHECK(shows("30 fps")); /* a loading screen is no frame rate */
    while (g_frame % 200 != 150)
        frames(1);
    g_tv_every = 1, frames(100), CHECK(shows("60 fps") && shows("1% low 60"));
    CHECK(told("numbers: ") == host.report), g_console = (host_stats){0}, taps(LEFT, 3), frames(2), CHECK(!shows("1% low") && told("S stats=0"));
    CHECK(go("Frame rate"));
    g_flip_fails = 1, tap(RIGHT), CHECK(g_flips == 4 && shows("30 fps") && told("can't be changed: -2144796663")), g_flip_fails = 0;
    frames(200), picture("22-look"), do_row("Light moods"), tap(CROSS);
    CHECK(calls(F_SET_TIMECYCLE_MODIFIER)), taps(CIRCLE, 2);
    do_row("Moves and voice"), do_row("Emotes"), do_row("Dances"), lit(), picture("23-dances"), tap(CROSS);
    CHECK(LAST(TASK_PLAY_EMOTE_WITH_HASH)[1].i == 5), taps(CIRCLE, 3);
    do_row("Moves and voice"), do_row("Face"), since = g_frame, tap(CROSS);
    CHECK(!strcmp(LAST(REQUEST_ANIM_DICT)[0].s, "FACE_HUMAN@GEN_MALE@BASE") && !FRESH(SET_FACIAL_IDLE_ANIM_OVERRIDE)), frames(60);
    CHECK(!strncmp(LAST(SET_FACIAL_IDLE_ANIM_OVERRIDE)[1].s, "mood_", 5) && !strcmp(LAST(SET_FACIAL_IDLE_ANIM_OVERRIDE)[2].s, "FACE_HUMAN@GEN_MALE@BASE"));
    taps(CIRCLE, 2), do_row("Moves and voice"), do_row("Smoke and fire"), tap(DOWN), since = g_frame, tap(CROSS), frames(5);
    CHECK(FRESH(START_PARTICLE_FX_NON_LOOPED_ON_ENTITY) && g_script[0x6d8 / 4] == 0x5000), taps(CIRCLE, 2);
    do_row("Unlocks"), picture("24-unlocks"), tap(CIRCLE);

    /* someone else's looks; and a mission doesn't let the player be swapped */
    since = g_frame, do_row("Be someone else"), do_row("People"), tap(CROSS), tap(CROSS), frames(20);
    CHECK(FRESH(CLONE_PED_TO_TARGET) && LAST(CLONE_PED_TO_TARGET)[1].i == 4610 && is_gone(LAST(CLONE_PED_TO_TARGET)[0].i));
    CHECK(!FRESH(SET_PLAYER_MODEL)), taps(CIRCLE, 2), g_mission = 1, since = g_frame;
    do_row("Back to John"), frames(20), CHECK(!FRESH(SET_PLAYER_MODEL) && FRESH(CLONE_PED_TO_TARGET));
    do_row("The whole body"), do_row("Back to John"), frames(20), CHECK(!FRESH(SET_PLAYER_MODEL) && shows("Not during a mission"));
    g_mission = 0, do_row("Back to John"), frames(20), CHECK(FRESH(SET_PLAYER_MODEL) && g_model == 0x00b69710);
    do_row("Back to Arthur"), frames(20), CHECK(g_model == 0x0d7114c9), do_row("The whole body"), tap(CIRCLE);

    /* what moves the people around: they have to be knocked off their feet first */
    do_row("World");
    for (int i = 0; i < 25; i++) /* the lit row is one that can be seen, all the way down */
        CHECK(strcmp(lit(), "Select")), tap(DOWN); /* that would be the line under the list */
    since = g_frame, do_row("Everyone floats"), frames(5);
    CHECK(g_limp[7100] > g_frame && FRESH(SET_ENTITY_VELOCITY)), tap(CROSS);
    memset(g_limp, 0, sizeof(g_limp)), do_row("Whirlwind"), since = g_frame, frames(5);
    CHECK(g_limp[7100] > g_frame && FRESH(SET_ENTITY_VELOCITY) && FRESH(APPLY_FORCE_TO_ENTITY) == 0), tap(CROSS);
    tap(CIRCLE), do_row("Player"), do_row("Can't be hurt"), CHECK(g_unhurt);
    g_unhurt = 0, frames(2), CHECK(g_unhurt), tap(CROSS), CHECK(!g_unhurt), do_row("Invisible"); /* a mission undoes it */
    since = g_frame + 1, frames(70), CHECK(FRESH(SET_ENTITY_VISIBLE)), tap(CROSS), tap(CIRCLE);
    do_row("Weapons"), do_row("Magic bullets"), do_row("Growing rounds"), g_locked = 7103, g_shooting = 1, frames(3), g_shooting = g_locked = 0;
    CHECK(LAST(_SET_PED_SCALE)[0].i == 7103), do_row("Plain rounds"), tap(CIRCLE);
    /* rapid fire: ten or so a second, to be seen, from in front of the player (the camera is 3.5 m behind) */
    do_row("Rapid fire"), toggle(), g_l2 = g_r2 = 255, frames(3);
    const int before_rapid = calls(F_SHOOT_SINGLE_BULLET_BETWEEN_COORDS);
    frames(60), g_l2 = g_r2 = 0, frames(3);
    const int rounds = calls(F_SHOOT_SINGLE_BULLET_BETWEEN_COORDS) - before_rapid;
    CHECK(rounds >= 9 && rounds <= 13 && !LAST(SHOOT_SINGLE_BULLET_BETWEEN_COORDS)[11].i);
    float start = 0;
    for (int k = 0; k < 3; k++) {
        const float d = LAST(SHOOT_SINGLE_BULLET_BETWEEN_COORDS)[k].f - (g_at[k] + 2);
        start += d * d;
    }
    CHECK(start > 4.4f * 4.4f && start < 4.6f * 4.6f);
    open_at("Weapons/Rapid fire"), CHECK(shows("Rapid fire")), tap(CIRCLE), do_row("World");
    do_row("Meteor shower"), since = g_frame, frames(400), CHECK(FRESH(CREATE_OBJECT) && FRESH(ADD_EXPLOSION)), tap(CROSS), tap(CIRCLE);
    do_row("Controller"), told(""), CHECK(go("Trigger strength")), taps(LEFT, 6); /* down to nothing */
    CHECK(told("S triggers=0")), picture("25-controller");
    CHECK(go("DualSense buttons")), told(""), tap(CROSS), CHECK(told("S dualsense_buttons=0")), frames(40), CHECK(icons_back());
    tap(CROSS), CHECK(told("S dualsense_buttons=1")), frames(40), CHECK(icons_ours());
    CHECK(go("Trigger strength"));
    CHECK(!g_trigger.p[8] && !g_trigger.p[64]), taps(RIGHT, 5), tap(CIRCLE);
    do_row("Settings"), told(""), picture("26-settings"), CHECK(go("Colours")), tap(RIGHT);
    snprintf(want, sizeof(want), "S options=%08x:1,", key_of("Settings/Colours"));
    CHECK(told(want)), picture("27-gunmetal"); /* the look is always kept, the options only when asked */
    tap(RIGHT), picture("28-prairie"), tap(RIGHT), picture("29-midnight"), tap(RIGHT), picture("30-whiskey"), tap(RIGHT);
    CHECK(go("Side of the screen")), tap(RIGHT), picture("31-left"), tap(RIGHT);
    do_row("Keep them for next time"), told(""), taps(CIRCLE, 1), do_row("Player"), do_row("Always clean"), toggle();
    snprintf(want, sizeof(want), "%08x:1,", key_of("Player/Always clean"));
    CHECK(told(want));
    toggle(), g_buttons = CIRCLE, frames(2);
    CHECK(!g_screen.sprite_count && g_disabled & CIRCLE); /* held since it closed the menu: not the game's yet */
    g_buttons = 0, frames(2);

    open_at("People around you"), lit(), picture("33-orders"), toggle();

    /* quick buttons: the first favourite without the menu */
    open_at("Settings/Quick buttons"), taps(CIRCLE, 2);
    before_calls = calls(F_SET_PED_RESET_FLAG), g_buttons = R3 | LEFT, frames(3), g_buttons = 0, frames(3);
    CHECK(shows("Endless stamina") && calls(F_SET_PED_RESET_FLAG) - before_calls < 3);

    /* every row of every page: on, and off again */
    g_ground = 55, g_weapon = 1, g_aimed = 7103; /* a weapon that isn't in the table */
    toggle(), lit(), every_row(0);
    printf("  %d rows on %d pages\n", g_rows, g_pages);
    CHECK(g_rows > 500 / g_parts / 4 && g_pages > 120 / g_parts / 4 && (g_parts > 1 || (g_rows > 3000 && g_pages > 200)));
    taps(CIRCLE, 2), frames(40);

    /* everything on at once, with everything the player can press, on foot, in the saddle and on a wagon */
    static const char *const ALL[] = {"Player", "Weapons", "Horse", "Wagons, boats and trains", "World", "Look of the game", "Satchel"};
    for (int round = 0; round < 2; round++) {
        if (round) {
            open_at("Settings/Turn everything off"), toggle(), frames(5);
            break;
        }
        for (unsigned p = 0; p < sizeof(ALL) / sizeof(ALL[0]); p++) {
            int n, before = 0;
            toggle(), do_row(ALL[p]), lit(), at_row(&n);
            for (int at; (at = at_row(NULL)) > before; before = at, tap(DOWN), lit())
                if (strcmp(lit(), "Camera") && strcmp(lit(), "Flying"))
                    taps(RIGHT, !strcmp(lit(), "Jumping") ? 2 : 1);
            toggle();
        }
        for (int how = 0; how < 3; how++) {
            g_mounted = how == 1, g_driving = how == 2;
            for (int k = 0; k < 40; k++) {
                static const uint32_t PRESS[] = {CROSS, SQUARE, UP, CROSS | SQUARE, 0};
                g_buttons = PRESS[k % 5], g_l2 = k & 8 ? 255 : 0, g_r2 = k & 16 ? 255 : 0, g_shooting = k & 4 && k & 16;
                memset((void *)g_sticks, k & 2 ? 0 : 200, 4), g_aimed = 7100 + k % 7, frames(4);
            }
        }
        g_mounted = g_driving = g_shooting = 0, g_l2 = g_r2 = 0, g_buttons = 0, memset((void *)g_sticks, 128, 4), frames(5);
        for (int v = 0; v < 2; v++) {
            open_at("Player"), go("Flying"), tap(v ? LEFT : RIGHT), toggle(), g_buttons = CROSS, g_sticks[1] = 0, frames(20), g_buttons = 0;
            CHECK(v || LAST(SET_ENTITY_COORDS_NO_OFFSET)[0].i == 4610);
            open_at("Look of the game"), go("Camera"), tap(v ? LEFT : RIGHT), toggle(), frames(20), g_sticks[1] = 128;
        }
        for (int m = 0; m < 20; m++) { /* every kind of round, at a person, an animal and a wagon */
            open_at("Weapons/Magic bullets"), taps(DOWN, m), tap(CROSS), toggle();
            for (int t = 0; t < 3; t++)
                g_aimed = t == 0 ? 7103 : t == 1 ? 7101 : 7106, g_shooting = 1, g_l2 = g_r2 = 255, frames(3), g_shooting = 0, g_l2 = g_r2 = 0, frames(3);
        }
    }
    CHECK(LAST(SET_ENTITY_VISIBLE)[1].i == 1 && !LAST(_MODIFY_INFINITE_TRAIL_VISION)[1].i && !LAST(_SET_LAW_DISABLED)[0].i);
    CHECK(LAST(SET_SWIM_MULTIPLIER_FOR_PLAYER)[1].f == 1 && !LAST(PAUSE_CLOCK)[0].i && !LAST(_SET_WEATHER_TYPE_FROZEN)[0].i);
    CHECK(LAST(SET_PLAYER_WEAPON_DAMAGE_MODIFIER)[1].f == 1 && LAST(SET_TIME_SCALE)[0].f == 1 && !LAST(RENDER_SCRIPT_CAMS)[0].i);
    const int quiet = g_frame;
    frames(20), since = quiet + 1;
    CHECK(!FRESH(SET_PED_RESET_FLAG) && !FRESH(APPLY_FORCE_TO_ENTITY) && !FRESH(SHOOT_SINGLE_BULLET_BETWEEN_COORDS) && !FRESH(DRAW_RECT));

    /* the menu can't be opened while loading, and an online session ends it all */
    frames(250), g_loading = 1, toggle(), g_loading = 0, frames(2);
    CHECK(!g_screen.sprite_count);
    /* the numbers don't need the menu */
    const int32_t no = 0, yes = 1;
    const uint64_t has_menu = g_core_at + CORE_TABLE + offsetof(core_host, menu);
    open_at("Look of the game"), go("On the screen"), tap(RIGHT), toggle(), inj_put(1, has_menu, &no, 4), frames(60);
    CHECK(shows(" fps")), toggle(), CHECK(!g_screen.sprite_count && shows(" fps"));
    inj_put(1, has_menu, &yes, 4), open_at("Look of the game"), go("On the screen"), tap(LEFT), toggle(), frames(5), CHECK(!shows(" fps"));
    open_at("Player/Can't be hurt"), toggle(), frames(40);
    if (icons_back())
        open_at("Controller/DualSense buttons"), toggle(), frames(40);
    CHECK(icons_ours());
    CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 1);
    g_online = 1, frames(3);
    CHECK(LAST(SET_PLAYER_INVINCIBLE)[1].i == 0 && told("the core is off"));
    frames(40), CHECK(icons_back());
    g_online = 0, toggle(), frames(5);
    CHECK(!g_screen.sprite_count);
    for (int i = 1; i < F_COUNT; i++) /* nothing it uses is left untried by accident */
        if (!calls(i)) /* a part can't know: run_all.sh compares them */
            CHECK(g_parts > 1 || !"every function is tried"), printf("  not tried: %s\n", FN_NAME[i]);
    printf("%d/%d checks passed\n", g_all - g_bad, g_all);
    return g_bad != 0;
}
