/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * core.c: the part that runs inside the game, on its script thread. The payload copies it in and
 * points GET_PLAYER_PED, which the game's scripts call all the time, at core_hook. It has no library
 * and calls nothing but the game's functions and those in its host table. */
#include "feel.h"
#include "pads.h"
#include "pages.h"

void *memcpy(void *to, const void *from, __SIZE_TYPE__ n)
{
    char *t = to;
    const char *f = from;
    while (n--)
        *t++ = *f++;
    return to;
}
void *memset(void *to, int v, __SIZE_TYPE__ n)
{
    char *t = to;
    while (n--)
        *t++ = (char)v;
    return to;
}

core_host core_table; /* filled by the payload; magic comes last */

static struct {
    int started, busy, online, frame, socket, pad, user;
    uint64_t last_us, pad_us;
    feel_state feel;
    feel_in in;
    uint32_t kind_of; /* the weapon in.hold belongs to */
    int rounds, shooting;
    uint32_t light;
    uint64_t light_us;
} g;

/* ---- to the payload ---- */

static void tell(char kind, const char *what, const char *text)
{
    static char s[KEPT + 64];
    struct {
        uint8_t len, family, port[2], ip[4], zero[8];
    } at = {16, 2, {(uint8_t)(g_host->port >> 8), (uint8_t)g_host->port}, {127, 0, 0, 1}, {0}};
    if (g.socket < 0 || !g_host->sendto)
        return;
    s[0] = kind, s[1] = ' ';
    const char *to = put(put(s + 2, s + sizeof(s), what), s + sizeof(s), text);
    g_host->sendto(g.socket, s, (uint64_t)(to - s), 0x80 /* MSG_DONTWAIT */, &at, sizeof(at));
}
static void tell_text(const char *key, const char *value) { tell('S', key, value); }
static void tell_number(char kind, const char *what, int value)
{
    char s[12];
    put_int(s, s + sizeof(s), value), tell(kind, what, s);
}
static void say(const char *what, int value) { tell_number('L', what, value); }
static void say_hex(const char *what, uint32_t value)
{
    char s[12] = "0x";
    put_hex(s + 2, s + sizeof(s), value), tell('L', what, s);
}

/* settings.ini, report=1: every five seconds, how the game runs and how the player is. */
static void tell_all(const char *what, const char *text) { tell('L', what, text); }
static char *number(char *to, const char *end, const char *what, int v, int digits) { return put_point(put(to, end, what), end, v, digits); }
static void report(uint64_t now)
{
    static uint64_t from_us;
    static int from;
    if (!g_host->report || now - from_us < 5000000)
        return;
    const int tenths = from_us ? (int)(((uint64_t)(g.frame - from) * 10000000 + (now - from_us) / 2) / (now - from_us)) : 0;
    from_us = now, from = g.frame;
    char s[280];
    const char *const end = s + sizeof(s);
    char *to = number(s, end, "", tenths, 1);
    to = number(to, end, " fps, clock ", GET_CLOCK_HOURS() * 100 + GET_CLOCK_MINUTES(), 2);
    if (g_game.ped) {
        to = number(to, end, ", at ", (int)g_game.at.x, 0), to = number(to, end, " ", (int)g_game.at.y, 0), to = number(to, end, " ", (int)g_game.at.z, 0);
        to = number(to, end, ", health ", GET_ENTITY_HEALTH(g_game.ped), 0), to = number(to, end, "/", GET_ENTITY_MAX_HEALTH(g_game.ped, 0), 0);
        for (int core = 0; core < 3; core++) /* health, stamina, Dead Eye */
            to = number(to, end, core ? " " : ", cores ", _GET_ATTRIBUTE_CORE_VALUE(g_game.ped, core), 0);
        to = number(to, end, ", cents ", _MONEY_GET_CASH_BALANCE(), 0), to = number(to, end, ", wanted ", GET_WANTED_SCORE(g_game.player), 0);
        to = number(to, end, ", horse ", g_game.horse, 0), number(to, end, g_game.riding ? " ridden, speed " : ", speed ", (int)(GET_ENTITY_SPEED(mover()) * 10), 1);
    }
    tell('L', "report: ", s);
    const host_stats is = g_host->stats;
    to = number(s, end, "", g_rate.fps, 1), to = number(to, end, " fps on the TV, slowest 1% ", g_rate.low, 1);
    to = number(to, end, ", CPU ", is.cpu_load, 0), to = number(to, end, "% ", is.cpu_mhz, 0), to = number(to, end, " MHz ", is.cpu_temp, 0);
    to = number(to, end, " C, GPU ", is.gpu_mhz, 0), to = number(to, end, " MHz ", is.gpu_temp, 0), to = number(to, end, " C, fan ", is.fan, 0);
    to = number(to, end, "%, ", is.watts, 0), to = number(to, end, " W, pictures ", is.memory, 0), number(to, end, " MB of ", is.memory_all, 0);
    tell('L', "numbers: ", s);
    if (!g_game.ped)
        return;
    /* and what a picture doesn't show for certain */
    static int near[128];
    const uint32_t weapon = in_hand();
    int rounds = 0, people = 0, dead = 0, n = around(NEAR_PEDS, 60, near, COUNT(near));
    for (int i = 0; i < n; i++)
        people += IS_PED_HUMAN(near[i]) != 0, dead += IS_ENTITY_DEAD(near[i]) != 0;
    GET_AMMO_IN_CLIP(g_game.ped, &rounds, weapon);
    to = put_hex(put(s, end, "looks 0x"), end, (uint32_t)GET_ENTITY_MODEL(g_game.ped));
    to = put_hex(put(to, end, ", holds 0x"), end, weapon), to = number(to, end, " with ", rounds, 0);
    to = number(to, end, ", turned ", (int)g_game.heading, 0), to = number(to, end, ", bounty ", GET_BOUNTY(g_game.player), 0);
    to = number(to, end, ", mission ", GET_MISSION_FLAG() != 0, 0), to = number(to, end, ", in control ", IS_PLAYER_CONTROL_ON(g_game.player) != 0, 0);
    to = number(to, end, ", within 60 m: people ", people, 0), to = number(to, end, " animals ", n - people, 0), to = number(to, end, " dead ", dead, 0);
    number(to, end, " wagons ", around(NEAR_WAGONS, 60, near, COUNT(near)), 0);
    tell('L', "more: ", s);
}

static void save_controller(int arg)
{
    (void)arg;
    tell_number('S', "triggers=", g_triggers);
    tell_number('S', "light_bar=", g_light);
    tell_number('S', "dualsense_buttons=", g_buttons);
}

static void save_readout(int arg) { (void)arg, tell_number('S', "stats=", g_readout); }
static void ask_stats(void)
{
    static int number;
    tell_number('P', "", ++number);
}

/* The game sets this once, when it opens the screen. */
static int g_was_pace;
static void set_fps(int arg)
{
    (void)arg;
    const int handle = g_host->flip_rate && g_host->screen ? *g_host->screen : 0;
    const int wrong = handle > 0 ? g_host->flip_rate(handle, g_pace == PACE_30) : -1;
    if (wrong < 0) {
        g_pace = g_was_pace;
        tell_number('L', "the frame rate can't be changed: ", wrong);
        menu_say("The frame rate can't be changed right now");
        return;
    }
    g_was_pace = g_pace;
    tell_number('S', "fps=", g_pace == PACE_FREE ? 0 : g_pace == PACE_60 ? 60 : 30);
}

/* ---- the DualSense ---- */

typedef struct {
    uint32_t buttons;
    uint8_t lx, ly, rx, ry, l2, r2, rest[246];
} pad_data;

static int weapon_kind(uint32_t w)
{
    static const struct {
        int fn, hold;
    } kinds[] = {{F_IS_WEAPON_REVOLVER, HOLD_REVOLVER}, {F_IS_WEAPON_PISTOL, HOLD_PISTOL},
                 {F_IS_WEAPON_REPEATER, HOLD_REPEATER}, {F_IS_WEAPON_SHOTGUN, HOLD_SHOTGUN},
                 {F_IS_WEAPON_RIFLE, HOLD_RIFLE},       {F__IS_WEAPON_SNIPER, HOLD_RIFLE},
                 {F_IS_WEAPON_BOW, HOLD_BOW},           {F__IS_WEAPON_LASSO, HOLD_LASSO}};
    for (int i = 0; i < COUNT(kinds); i++) {
        slot ret[4];
        if (call_n(ret, kinds[i].fn, 1, (slot[16]){arg_u(w)})->i & 1)
            return kinds[i].hold;
    }
    return HOLD_NOTHING;
}

static void hands(const pad_data *pad, int playing, float dt)
{
    feel_in *in = &g.in;
    const uint32_t weapon = in_hand();
    int rounds = -1;
    if (weapon != g.kind_of) {
        g.kind_of = weapon, in->hold = weapon ? weapon_kind(weapon) : HOLD_NOTHING, g.rounds = -1;
        say_hex("in hand: ", weapon);
    }
    const int counted = weapon && GET_AMMO_IN_CLIP(g_game.ped, &rounds, weapon);
    const int shooting = IS_PED_SHOOTING(g_game.ped);
    in->weapon = weapon;
    in->in_control = playing;
    in->empty = counted && rounds == 0;
    in->uncocked = has(F_IS_PED_WEAPON_READY_TO_SHOOT) && !IS_PED_WEAPON_READY_TO_SHOOT(g_game.ped);
    in->fired = (shooting && !g.shooting) || (shooting && counted && rounds < g.rounds);
    in->strain = pad->r2 > 24 ? feel_unit(in->strain + dt / 0.9f) : 0; /* a bow is drawn in about that time */
    in->strength = (float)g_triggers / 100;
    g.shooting = shooting, g.rounds = counted ? rounds : -1;
}

static void controller(uint64_t now)
{
    feel_param effect;
    if (g_host->pad_trigger && feel_step(&g.feel, &g.in, now, &effect)) {
        const int rc = g_host->pad_trigger(g.pad, &effect);
        static int said = 1;
        if (rc != said)
            say_hex("trigger effects: ", (uint32_t)rc), said = rc;
        if (rc)
            feel_forget(&g.feel);
    }
    if (!g_light || !g_host->pad_light || !g.in.in_control)
        return;
    const float full = (float)GET_ENTITY_MAX_HEALTH(g_game.ped, 0);
    const uint32_t c = feel_light(has(F_GET_ENTITY_HEALTH) && full > 0
                                      ? (float)GET_ENTITY_HEALTH(g_game.ped) / full : 1,
                                  GET_WANTED_SCORE(g_game.player) > 0,
                                  _IS_SPECIAL_ABILITY_ACTIVE(g_game.player), now);
    if (c == g.light && now - g.light_us < 1000000)
        return;
    g.light = c, g.light_us = now;
    g_host->pad_light(g.pad, (uint8_t[4]){(uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c, 0});
}

/* ---- once a frame ---- */

static float stick(uint8_t v) /* -1..1, 0 around the middle */
{
    const float f = ((float)v - 128) / 127;
    return f > 0.15f ? (f - 0.15f) / 0.85f : f < -0.15f ? (f + 0.15f) / 0.85f : 0;
}

/* `buttons` are ours in this frame. With the menu open the game keeps only the sticks and L2/R2, as in
 * Rampagio: one button has many actions, and the game's own menus and the horse look at others than these. */
static void hide(uint32_t buttons, int menu)
{
    static const uint32_t KEEP[] = {0xa987235f /* INPUT_LOOK_LR */, 0xd2047988 /* LOOK_UD */, 0x4d8fb4c1 /* MOVE_LR */,
                                    0xfda83190 /* MOVE_UD */,       0xf84fa74f /* AIM */,     0x07ce1e61 /* ATTACK */};
    static const uint32_t WAY[] = {0x6319db71 /* INPUT_FRONTEND_UP */,  0x05ca7c52 /* FRONTEND_DOWN */,  0xa65ebab4 /* FRONTEND_LEFT */,
                                   0xdeb34313 /* FRONTEND_RIGHT */,     0x0f39b3d4 /* SELECT_RADAR_MODE */, 0xcf8a4eca /* REVEAL_HUD */,
                                   0xcf0b11de /* EXPAND_RADAR */,       0x580c4473 /* HUD_SPECIAL */,    0x80f28e95 /* PLAYER_MENU */,
                                   0xf3830d8e /* OPEN_JOURNAL */,       0x4cc0e2fe /* OPEN_SATCHEL_MENU */, 0x5966d52a /* OPEN_SATCHEL_HORSE_MENU */,
                                   0x734c6e39 /* OPEN_CRAFTING_MENU */, 0xe2b557a3 /* OPEN_EMOTE_WHEEL */, 0xcc510e59 /* INTERACTION_MENU */,
                                   0x24978a28 /* WHISTLE */,            0xe7eb9185 /* WHISTLE_HORSEBACK */};
    if (menu) {
        DISABLE_ALL_CONTROL_ACTIONS(0);
        for (int i = 0; i < COUNT(KEEP); i++)
            ENABLE_CONTROL_ACTION(0, KEEP[i], 1);
    } else if (buttons & MENU_WAY) { /* R3 is held: the D-pad may be about to open the menu */
        for (int i = 0; i < COUNT(WAY); i++)
            DISABLE_CONTROL_ACTION(0, WAY[i], 1);
    }
}

static void start(void)
{
    g.pad = -1, g.user = -1, g.socket = -1;
    if (g_host->socket)
        g.socket = g_host->socket(2, 2, 0);
    g_triggers = g_host->triggers, g_light = g_host->light, g_buttons = g_host->buttons;
    g_was_pace = g_pace = !g_host->fps ? PACE_FREE : g_host->fps == 60 ? PACE_60 : PACE_30;
    g_readout = g_host->readout;
    feel_forget(&g.feel);
    menu_tell = g_host->report ? tell_all : 0;
    pages_start();
    say("the core runs inside the game, frame ", g.frame);
}

/* Who and what is there now, for the pages and the cheats. */
static void look_around(const pad_data *pad, uint32_t buttons, uint64_t now, float dt)
{
    g_game.now = now, g_game.dt = dt;
    g_game.player = PLAYER_ID();
    const int ped = PLAYER_PED_ID();
    if (ped != g_game.ped)
        cheats_leave(OF_PED, DOES_ENTITY_EXIST(g_game.ped)), g_game.ped = ped;
    g_game.riding = IS_PED_ON_MOUNT(ped), g_game.driving = !g_game.riding && IS_PED_IN_ANY_VEHICLE(ped, 0);
    int horse = g_game.riding ? GET_MOUNT(ped) : _GET_LAST_MOUNT(ped), wagon = GET_VEHICLE_PED_IS_IN(ped, !g_game.driving);
    horse = horse && DOES_ENTITY_EXIST(horse) ? horse : 0, wagon = wagon && DOES_ENTITY_EXIST(wagon) ? wagon : 0;
    if (horse != g_game.horse)
        cheats_leave(OF_HORSE, DOES_ENTITY_EXIST(g_game.horse)), g_game.horse = horse;
    if (wagon != g_game.wagon)
        cheats_leave(OF_WAGON, DOES_ENTITY_EXIST(g_game.wagon)), g_game.wagon = wagon;
    g_game.at = place_of(ped), g_game.heading = GET_ENTITY_HEADING(ped);
    /* what the menu has isn't meant for a cheat */
    const int ours = g_menu.open || !pad;
    const uint32_t held = ours ? 0 : buttons & ~g_menu.eaten;
    g_game.press = held & ~g_game.held, g_game.held = held;
    g_game.lx = ours ? 0 : stick(pad->lx), g_game.ly = ours ? 0 : -stick(pad->ly);
    g_game.rx = ours ? 0 : stick(pad->rx), g_game.ry = ours ? 0 : -stick(pad->ry);
    const int fire = !ours && pad->r2 > 100;
    g_game.aim = !ours && pad->l2 > 60, g_game.fired = fire && !g_game.fire, g_game.fire = fire;
    static uint64_t beat;
    g_game.beat = now >= beat;
    if (g_game.beat)
        beat = now + 1000000;
    const int aimed = g_game.aim ? aimed_at() : 0;
    if (aimed) {
        if (aimed != g_game.aimed && g_host->report)
            say("aiming at ", aimed);
        g_game.aimed = aimed, g_game.aimed_us = now;
    }
}

static void frame(void)
{
    const uint64_t now = g_host->time_us();
    const float dt = now - g.last_us < 100000 ? (float)(now - g.last_us) * 1e-6f : 0.1f;
    g.last_us = now;
    if (!g.started)
        g.started = 1, start();
    /* story mode only: for the rest of this run of the game */
    if (!g.online && NETWORK_IS_SESSION_STARTED()) {
        g.online = 1;
        menu_input(&first_page, 0, now, 0);
        pages_step(0);
        g.in.in_control = 0, controller(now);
        say("an online session started, so the core is off", 0);
    }
    pads_step(&core_table, g_buttons && !g.online, now);
    menu_pictures();
    if (g.online)
        return;

    if (g.pad < 0 && now >= g.pad_us) {
        g.pad_us = now + 1000000;
        if (g_host->user && g_host->user(&g.user) == 0)
            g.pad = g_host->pad_handle(g.user, 0, 0);
        if (g.pad >= 0)
            say("controller ", g.pad);
    }
    static pad_data pad;
    if (g.pad >= 0 && g_host->pad_read(g.pad, &pad) != 0)
        memset(&pad, 0, sizeof(pad)), g.pad = -1;
    const uint32_t buttons = pad.buttons >> 31 ? 0 : pad.buttons; /* the top bit: the PS menu has it */

    look_around(g.pad >= 0 ? &pad : 0, buttons, now, dt);
    const int playing = g_game.ped && IS_PLAYER_CONTROL_ON(g_game.player) && !IS_PAUSE_MENU_ACTIVE() && !IS_SCREEN_FADED_OUT() &&
                        !GET_IS_LOADING_SCREEN_ACTIVE();
    const uint32_t ours = menu_input(&first_page, buttons, now, playing && g_host->menu);
    hide(ours, g_menu.open || g_menu.eaten);
    if (g_host->menu && g_game.ped)
        pages_step(1), draw_speed();
    if (g_game.ped) /* the launcher turns the numbers on too */
        draw_readout();
    menu_draw(dt, now);
    readout_step();
    report(now);
    if (g.pad >= 0)
        hands(&pad, playing, dt), controller(now);
}

/* In GET_PLAYER_PED's place. */
__attribute__((visibility("default"))) void core_hook(void *ctx);
void core_hook(void *ctx)
{
    core_table.original(ctx);
    if (core_table.magic != HOST_MAGIC || __atomic_exchange_n(&g.busy, 1, __ATOMIC_ACQUIRE))
        return;
    g_host = &core_table;
    const int now = GET_FRAME_COUNT();
    if (now != g.frame)
        g.frame = now, frame();
    __atomic_store_n(&g.busy, 0, __ATOMIC_RELEASE);
}
