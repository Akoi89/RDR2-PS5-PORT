/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * cheats.h: the menu's switches and what each does to the game. All are off at each start unless the
 * player kept them, and each is undone when it is turned off. Which functions, and with which numbers:
 * mostly from Evasion3356/Rampagio (MIT, THIRD_PARTY_NOTICES.md), rewritten to run once a frame. */
#ifndef PORT_CHEATS_H
#define PORT_CHEATS_H

#include "satchel.h"

enum { REASON_ADD = 0x2cd419dc, REASON_REMOVE = (int)0xf77de93d }; /* without a reason the inventory refuses */

/* ---- the player ---- */

static void set_unhurt(int on) { SET_PLAYER_INVINCIBLE(g_game.player, on), SET_ENTITY_INVINCIBLE(g_game.ped, on); }
static void tick_unhurt(void) { set_unhurt(1); } /* missions make the player vulnerable again */
static void tick_heal(void)
{
    const int full = GET_ENTITY_MAX_HEALTH(g_game.ped, 0);
    if (GET_ENTITY_HEALTH(g_game.ped) < full && !IS_ENTITY_DEAD(g_game.ped))
        SET_ENTITY_HEALTH(g_game.ped, full, 0);
}
static void tick_stamina(void)
{
    SET_PED_RESET_FLAG(g_game.ped, 6, 1); /* endless stamina: a flag the game clears by itself every frame */
    RESTORE_PLAYER_STAMINA(g_game.player, 100);
}
static void fill_cores(int ped, int n)
{
    for (int core = 0; core < n; core++)
        _SET_ATTRIBUTE_CORE_VALUE(ped, core, 100);
}
static void gold_cores(int ped, int n, int sound)
{
    for (int i = 0; i < n; i++)
        ENABLE_ATTRIBUTE_OVERPOWER(ped, i, 900, sound), _ENABLE_ATTRIBUTE_CORE_OVERPOWER(ped, i, 100, sound);
}
static void tick_cores(void) { fill_cores(g_game.ped, 3); }
static void tick_gold(void) { gold_cores(g_game.ped, 3, 0); }
static void set_dead_eye(int on) { _MODIFY_INFINITE_TRAIL_VISION(g_game.player, on); }
static void tick_dead_eye(void) { _SPECIAL_ABILITY_START_RESTORE(g_game.player, -1, 1); }
static void wash(int ped)
{
    CLEAR_PED_BLOOD_DAMAGE(ped);
    _SET_PED_DIRT_CLEANED(ped, 0, -1, 1, 1);
    CLEAR_PED_DAMAGE_DECAL_BY_ZONE(ped, 10, "ALL");
    CLEAR_PED_ENV_DIRT(ped);
    CLEAR_PED_WETNESS(ped);
}
static void tick_clean(void) { wash(g_game.ped); }
static void steady(int ped, int on)
{
    SET_PED_CAN_RAGDOLL(ped, !on);
    SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(ped, !on);
    SET_PED_RAGDOLL_ON_COLLISION(ped, !on, 0);
}
static void set_steady(int on) { steady(g_game.ped, on); }
static void set_seated(int on) { SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(g_game.ped, on ? 1 : 0); }
static void set_hidden(int on) { SET_ENTITY_VISIBLE(g_game.ped, !on); }
static void set_ignored(int on) { SET_EVERYONE_IGNORE_PLAYER(g_game.player, on); }
static void tick_ignored(void)
{
    SUPPRESS_SHOCKING_EVENTS_NEXT_FRAME();
    if (g_game.beat)
        set_ignored(1);
}
static void set_beasts(int on) { _SET_PED_ANIMAL_DETECTION_MODIFIER(g_game.ped, on ? 0.0f : 1.0f); }
static void set_silent(int on)
{
    SET_PLAYER_NOISE_MULTIPLIER(g_game.player, on ? 0.0f : 1.0f);
    SET_PLAYER_SNEAKING_NOISE_MULTIPLIER(g_game.player, on ? 0.0f : 1.0f);
}
static void set_lawless(int on)
{
    _SET_DISABLE_PLAYER_WANTED_LEVEL(g_game.player, on);
    _SET_LAW_DISABLED(on);
    SET_WANTED_LEVEL_MULTIPLIER(on ? 0.0f : 1.0f);
}
static void tick_lawless(void)
{
    CLEAR_WANTED_SCORE(g_game.player);
    if (g_game.beat)
        set_lawless(1);
}

/* ---- getting around ---- */

static int g_run, g_jump, g_swim, g_fly, g_horse_run, g_horse_jump, g_boost;
static const char *const RUN_NAMES[] = {"Normal", "Fast", "Faster", "Fastest"};
static const char *const JUMP_NAMES[] = {"Normal", "High", "Higher", "Sky high"};
static const char *const FLY_NAMES[] = {"Off", "Slow", "Normal", "Fast", "Very fast"};
static void tick_run(void)
{
    static const float PUSH[] = {0, 9, 18, 30};
    if (!g_game.riding && !g_game.driving && g_game.held & PAD_CROSS && !IS_ENTITY_IN_AIR(g_game.ped, 0) && !g_fly)
        push(g_game.ped, (vec3){0, PUSH[g_run], 0}, 1);
}
/* Nobody survives landing from up there: after a high jump, and when flying ends in the air, nothing hurts until
 * a second after the feet are down. Once a frame. */
static int unhurt_wanted(void);
static uint64_t g_soft_until;
static void land_softly(int on)
{
    static int soft;
    if (on && (g_jump > 1 || g_game.now < g_soft_until) && IS_ENTITY_IN_AIR(g_game.ped, 0))
        g_soft_until = g_game.now + 1000000;
    const int now = on && g_game.now < g_soft_until;
    if (now != soft)
        soft = now, set_unhurt(on && (now || unhurt_wanted()));
}
static void tick_jump(void)
{
    if (g_jump && !IS_INTERIOR_SCENE())
        SET_SUPER_JUMP_THIS_FRAME(g_game.player);
    if (g_jump > 1 && g_game.held & PAD_SQUARE && IS_PED_JUMPING(g_game.ped))
        push(g_game.ped, (vec3){0, 0, g_jump > 2 ? 3.0f : 1.2f}, 1);
}
static void set_swim(int on)
{
    static const float SPEED[] = {1, 1.2f, 1.35f, 1.49f}; /* the game takes no more */
    SET_SWIM_MULTIPLIER_FOR_PLAYER(g_game.player, SPEED[on]);
}
static void tick_camp(void)
{
    SET_PED_MAX_MOVE_BLEND_RATIO(g_game.ped, 3);
    if (g_game.riding)
        SET_PED_MAX_MOVE_BLEND_RATIO(g_game.horse, 3);
}
/* Flying: the player, or what they ride, goes where the camera looks; Cross up, Square down. */
static int g_flier;
static void set_fly(int on)
{
    if (g_flier && DOES_ENTITY_EXIST(g_flier) && (!on || g_flier != mover()))
        FREEZE_ENTITY_POSITION(g_flier, 0), SET_ENTITY_COLLISION(g_flier, 1, 1);
    if (!on && g_flier)
        g_soft_until = g_game.now + 1000000;
    g_flier = on ? mover() : 0;
    if (g_flier)
        SET_ENTITY_COLLISION(g_flier, 0, 1), FREEZE_ENTITY_POSITION(g_flier, 1);
}
static void tick_fly(void)
{
    static const float SPEED[] = {0, 8, 22, 60, 160}; /* metres a second */
    if (g_flier != mover())
        set_fly(1);
    const vec3 turn = GET_GAMEPLAY_CAM_ROT(2), ahead = looking(), side = {cosine(turn.z), sine(turn.z), 0};
    const float far = SPEED[g_fly] * g_game.dt;
    const float up = g_game.held & PAD_CROSS ? 1.0f : g_game.held & PAD_SQUARE ? -1.0f : 0.0f;
    vec3 to = add(add(place_of(g_flier), ahead, g_game.ly * far), side, g_game.lx * far);
    to.z += up * far;
    SET_ENTITY_ROTATION(g_flier, 0, 0, turn.z, 2, 1);
    put_at(g_flier, to);
}
static void tick_walls(void) { SET_PED_CAPSULE(g_game.ped, 1.0e-38f); }
static void set_walls(int on)
{
    if (!on)
        SET_PED_CAPSULE(g_game.ped, 1);
}
static void tick_field(void)
{
    int all[24];
    for (int kind = NEAR_PEDS; kind <= NEAR_WAGONS; kind++)
        for (int i = around(kind, 12, all, COUNT(all)); i-- > 0;) {
            const vec3 away = add(place_of(all[i]), g_game.at, -1);
            APPLY_FORCE_TO_ENTITY(all[i], 3, away.x, away.y, away.z, 0, 0, 0, 0, 0, 1, 0, 1, 0);
        }
}
static void tick_skin(void)
{
    if (GET_IS_TASK_ACTIVE(g_game.ped, 628))
        CLEAR_PED_TASKS_IMMEDIATELY(g_game.ped, 1, 1);
}
static void tick_dry(void) { SET_PED_RESET_FLAG(g_game.ped, 364, 1); }

/* An invisible platform goes along under whoever is above water. */
static int g_platform;
static void make_platform(int arg)
{
    (void)arg;
    g_platform = CREATE_OBJECT(0xaf4f05af, g_game.at.x, g_game.at.y, -900, 0, 0, 0, 0, 0);
    if (g_platform)
        FREEZE_ENTITY_POSITION(g_platform, 1), SET_ENTITY_VISIBLE(g_platform, 0);
}
static void set_water(int on)
{
    if (!on && g_platform)
        remove_entity(g_platform), g_platform = 0;
}
static void tick_water(void)
{
    const int me = mover();
    const vec3 at = place_of(me);
    float water = 0;
    if (!g_platform || !DOES_ENTITY_EXIST(g_platform)) {
        if (!g_wait.what)
            wait_for(WAIT_MODEL, 0xaf4f05af, 0, make_platform, 0);
        return;
    }
    if (!TEST_VERTICAL_PROBE_AGAINST_ALL_WATER(at.x, at.y, at.z, 0, &water)) {
        put_at(g_platform, (vec3){at.x, at.y, -900});
        return;
    }
    put_at(g_platform, (vec3){at.x, at.y, water - 0.1f});
    SET_ENTITY_ROTATION(g_platform, 0, 0, GET_ENTITY_HEADING(me), 2, 1);
    if (at.z < water)
        put_at(me, (vec3){at.x, at.y, water + 0.5f});
}

static int g_size, g_seen, g_horse_size;
static const char *const SIZE_NAMES[] = {"Normal", "Tiny", "Small", "Tall", "Huge", "Giant"};
static const float SIZE[] = {1, 0.3f, 0.7f, 1.3f, 1.8f, 2.5f};
static void set_size(int on) { _SET_PED_SCALE(g_game.ped, SIZE[on]); }
static void set_h_size(int on) { _SET_PED_SCALE(g_game.horse, SIZE[on]); }
static const char *const SEEN_NAMES[] = {"Solid", "75%", "50%", "25%"};
static void set_seen(int on)
{
    static const int ALPHA[] = {255, 160, 120, 50};
    SET_ENTITY_ALPHA(g_game.ped, ALPHA[on], 0);
}
static int g_drunk;
/* As the game's own script does it for a real drinker: these two every frame, the voice, the camera and the
 * blur for as long as it lasts. */
static void tick_drunk(void)
{
    const float much = (float)g_drunk / 100;
    _SET_PED_MOTIVATION(g_game.ped, 10, much, 0), _SET_PED_DRUNKNESS(g_game.ped, 1, much);
}
static void set_drunk(int on)
{
    const int who = g_game.ped;
    SET_PED_IS_DRUNK(who, on != 0);
    if (on) {
        _SET_PED_DESIRED_LOCO_FOR_MODEL(who, "DEFAULT"), _SET_PED_DESIRED_LOCO_MOTION_TYPE(who, on < 35 ? "slightly drunk" : on < 70 ? "moderate_drunk" : "very_drunk");
        SHAKE_GAMEPLAY_CAM("DRUNK_SHAKE", (float)on / 100);
        ANIMPOSTFX_PLAY("PlayerDrunk01"), _ANIMPOSTFX_SET_STRENGTH("PlayerDrunk01", (float)on / 100);
    } else {
        _SET_PED_MOTIVATION(who, 10, 0, 0), _SET_PED_DRUNKNESS(who, 0, 0);
        _CLEAR_PED_DESIRED_LOCO_MOTION_TYPE(who), STOP_GAMEPLAY_CAM_SHAKING(1), ANIMPOSTFX_STOP("PlayerDrunk01");
    }
}

/* ---- weapons ---- */

static uint32_t in_hand(void)
{
    uint32_t weapon = 0;
    return GET_CURRENT_PED_WEAPON(g_game.ped, &weapon, 1, 0, 0) ? weapon : 0;
}
static int g_damage, g_punch, g_magic, g_aim_help;
static const float DAMAGE[] = {1, 2, 5, 10, 100};
static const char *const DAMAGE_NAMES[] = {"Normal", "x2", "x5", "x10", "One hit kills"};
static void set_damage(int on) { SET_PLAYER_WEAPON_DAMAGE_MODIFIER(g_game.player, DAMAGE[on]); }
static void set_punch(int on) { SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(g_game.player, DAMAGE[on]); }
static int g_hurt;
static const char *const HURT_NAMES[] = {"Normal", "Half", "A quarter", "Double"};
static void set_hurt(int on)
{
    static const float PART[] = {1, 0.5f, 0.25f, 2};
    SET_PLAYER_WEAPON_DEFENSE_MODIFIER(g_game.player, PART[on]);
}
static const char *const AIM_NAMES[] = {"As in the game", "Wide", "Normal", "Narrow", "Free aim"};
static void set_aim_help(int on) { SET_PLAYER_TARGETING_MODE(on ? on - 1 : 1); }
static void set_reload(int on) { _SET_PED_INFINITE_AMMO_CLIP(g_game.ped, on); }
static void set_ammo(int on)
{
    if (!on)
        SET_PED_INFINITE_AMMO(g_game.ped, 0, in_hand());
}
static void tick_ammo(void)
{
    static uint32_t given;
    const uint32_t weapon = in_hand();
    if (weapon && weapon != given)
        SET_PED_INFINITE_AMMO(g_game.ped, 1, weapon), given = weapon;
}
static void set_dual(int on) { _SET_ALLOW_DUAL_WIELD(g_game.ped, on); }
static void set_wear(int on) { _SET_WEAPON_DEGRADATION_MODIFIER(g_game.player, on ? 0.0f : 1.0f); }
static void tick_cock(void)
{
    if (!IS_PED_RELOADING(g_game.ped))
        _SET_FORCE_CURRENT_WEAPON_INTO_COCKED_STATE(g_game.ped, 0);
}
static void set_no_snipers(int on) { g_host->bullets = !on; } /* src/inject.h, inj_bullets */
static void shoot(vec3 from, vec3 to, int seen)
{
    const int32_t others = g_host->bullets;
    g_host->bullets = 1;
    SHOOT_SINGLE_BULLET_BETWEEN_COORDS(from.x, from.y, from.z, to.x, to.y, to.z, 100, 1, in_hand(), g_game.ped, 1, !seen, -1, 0);
    g_host->bullets = others;
}
static void shoot_head(int target)
{
    const vec3 head = GET_PED_BONE_COORDS(target, 21030 /* SKEL_HEAD */, 0, 0, 0), eye = GET_GAMEPLAY_CAM_COORD();
    shoot(add(head, add(eye, head, -1), 0.05f), head, 0);
}
static int gun_up(void) { return g_game.aim && IS_PED_ARMED(g_game.ped, 4); }
static void tick_rapid(void) /* about ten a second, at 30 pictures a second and at 60 */
{
    static uint64_t next;
    if (!g_game.fire || !gun_up() || g_game.now < next)
        return;
    next = g_game.now + 80000;
    const vec3 way = looking(), eye = GET_GAMEPLAY_CAM_COORD();
    /* from in front of the player: the camera is behind, and what is between them would be hit */
    shoot(add(eye, way, apart(eye, g_game.at) + 1), add(eye, way, 1000), 1);
}
static void tick_heads(void)
{
    const int target = aimed_at();
    if (!target || !IS_ENTITY_A_PED(target) || !IS_PED_SHOOTING(g_game.ped))
        return;
    shoot_head(target);
}
static void tick_seek(void) /* the nearest one who fights the player and can be seen */
{
    int all[48], best = 0;
    float near = 1e9f;
    if (!gun_up() || !IS_PED_SHOOTING(g_game.ped))
        return;
    for (int i = around(NEAR_PEDS, 150, all, COUNT(all)); i-- > 0;) {
        const float d = apart(place_of(all[i]), g_game.at);
        if (d < near && IS_PED_IN_COMBAT(all[i], g_game.ped) && !IS_ENTITY_DEAD(all[i]) && HAS_ENTITY_CLEAR_LOS_TO_ENTITY(g_game.ped, all[i], 17))
            near = d, best = all[i];
    }
    if (best)
        shoot_head(best);
}
static void tick_trigger(void)
{
    static uint64_t next;
    const int target = gun_up() && g_game.now >= next ? aimed_at() : 0;
    if (target && IS_ENTITY_A_PED(target) && IS_PED_HUMAN(target) && !IS_ENTITY_DEAD(target))
        next = g_game.now + 180000, shoot_head(target);
}
static void tick_first_aim(void)
{
    if (!gun_up())
        DISABLE_ON_FOOT_FIRST_PERSON_VIEW_THIS_UPDATE();
}
static void tick_lantern(void) /* runs through the colours of the rainbow */
{
    const int lantern = GET_CURRENT_PED_WEAPON_ENTITY_INDEX(g_game.ped, 0);
    const float turn = (float)(g_game.now / 1000 % 3600) / 10;
    if (lantern)
        _SET_LIGHTS_COLOR_FOR_ENTITY(lantern, (int)(127 + 127 * sine(turn)), (int)(127 + 127 * sine(turn + 120)), (int)(127 + 127 * sine(turn + 240))),
            UPDATE_LIGHTS_ON_ENTITY(lantern);
}
static void set_calm_aim(int on)
{
    if (!on)
        SET_TIME_SCALE(1);
}
static int g_slow; /* the game's speed, see the world */
static const float SLOW[] = {1, 0.75f, 0.5f, 0.25f, 0.1f};
static const char *const SLOW_NAMES[] = {"Normal", "75%", "50%", "25%", "10%"};
static void tick_calm_aim(void)
{
    static int slowed;
    const int now = gun_up();
    if (now != slowed)
        SET_TIME_SCALE(now ? 0.3f : SLOW[g_slow]), slowed = now;
}
static void tick_laser(void)
{
    if (!gun_up())
        return;
    const int gun = GET_CURRENT_PED_WEAPON_ENTITY_INDEX(g_game.ped, 0);
    const vec3 from = place_of(gun ? gun : g_game.ped), to = add(GET_GAMEPLAY_CAM_COORD(), looking(), 60);
    /* the PS4 version has no DRAW_LINE: dots on the screen, closer together near the gun */
    g_panel.x = g_panel.y = 0, g_panel.size = 1;
    for (int i = 1; i <= 24; i++) {
        const float t = (float)(i * i) / (24 * 24), size = 7 - 5 * (float)i / 24;
        slot x = {0}, y = {0};
        if (GET_SCREEN_COORD_FROM_WORLD_COORD(from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t, from.z + (to.z - from.z) * t, &x, &y))
            draw((picture){D_MENU, "menu_icon_circle"}, x.f * 1920 - size / 2, y.f * 1080 - size / 2, size, size, 0, (colour){255, 30, 20, 220});
    }
}
static int g_held_thing;
static void set_grab(int on)
{
    if (!on)
        g_held_thing = 0;
}
static void tick_grab(void)
{
    if (!g_game.aim || (g_held_thing && !DOES_ENTITY_EXIST(g_held_thing))) {
        g_held_thing = 0;
        return;
    }
    if (!g_held_thing && !(g_held_thing = aimed_at()))
        return;
    const vec3 way = looking();
    if (g_game.fired) { /* thrown */
        SET_ENTITY_VELOCITY(g_held_thing, way.x * 60, way.y * 60, way.z * 60 + 6);
        g_held_thing = 0;
        return;
    }
    DISABLE_PLAYER_FIRING(g_game.player, 1);
    if (IS_ENTITY_A_PED(g_held_thing) && !IS_PED_RAGDOLL(g_held_thing))
        SET_PED_TO_RAGDOLL(g_held_thing, 2000, 2000, 0, 1, 1, "DraggedByCart");
    const vec3 by = add(add(GET_GAMEPLAY_CAM_COORD(), way, 9), place_of(g_held_thing), -1);
    SET_ENTITY_VELOCITY(g_held_thing, by.x * 5, by.y * 5, by.z * 5);
}

/* what a shot does besides hitting */
enum { M_NONE, M_EXPLODE, M_FIRE, M_CANNON, M_LIGHTNING, M_TRAVEL, M_PORTAL, M_BEAST, M_FREEZE, M_THAW, M_PUSH, M_PULL, M_GIANT, M_TINY, M_REMOVE, M_REVIVE, M_BLEED, M_RIDE, M_SWAP,
       M_PELT };
static const struct {
    const char *name, *help;
} MAGIC[] = {
    {"Plain rounds", "Bullets as the gunsmith sells them"},
    {"Explosive rounds", 0}, {"Fire rounds", "Whatever you hit burns"}, {"Cannon rounds", "A shell where you hit"},
    {"Lightning rounds", "A bolt from the sky where you hit"}, {"Travel rounds", "Takes you to where you hit"},
    {"Portal rounds", "Two shots make two doors: walk into one, come out of the other"}, {"Animal rounds", "An animal lands where you hit"},
    {"Freezing rounds", "People, animals and wagons stop where they are"}, {"Thawing rounds", "Lets go what you froze"},
    {"Pushing rounds", "Sends people and wagons flying"}, {"Pulling rounds", "Brings people and wagons to you"},
    {"Growing rounds", "Makes people and animals giants"},
    {"Shrinking rounds", "Makes people and animals tiny"}, {"Vanishing rounds", "What you hit is gone"},
    {"Reviving rounds", "Aim at the dead and pull R2"}, {"Bleeding rounds", "What you hit bleeds out slowly"},
    {"Carjack rounds", "Takes you into the saddle or onto the seat of what you hit"},
    {"Swapping rounds", "You and what you hit change places"}, {"Perfect pelt rounds", "Animals you aim at give a perfect pelt"},
};
static void explode_at(vec3 at, int type) { ADD_OWNED_EXPLOSION(g_game.ped, at.x, at.y, at.z, type, 1, 1, 0, 0.4f); }
static struct {
    vec3 at[2];
    int set, next; /* set: how many there are */
    uint64_t rest; /* just came through one */
} g_portal;
static void portals(void)
{
    for (int i = 0; i < g_portal.set; i++) {
        const vec3 p = g_portal.at[i];
        _DRAW_MARKER(0x94fdae17, p.x, p.y, p.z, 0, 0, 0, 0, 0, 0, 1.5f, 1.5f, 2, i ? 255 : 0, i ? 140 : 120, i ? 0 : 255, 160, 0, 0, 2, 0, 0, 0, 0);
        if (g_portal.set == 2 && g_game.now >= g_portal.rest && apart(g_game.at, p) < 1.6f) {
            g_portal.rest = g_game.now + 2000000;
            put_at(mover(), add(g_portal.at[!i], (vec3){0, 0, 1}, 1));
            return;
        }
    }
}
static vec3 g_beast_at;
static void drop_beast(int at)
{
    const int e = CREATE_PED(ITEMS[at].hash, g_beast_at.x, g_beast_at.y, g_beast_at.z + 1, g_game.heading, 0, 0, 0, 0);
    if (e)
        _SET_RANDOM_OUTFIT_VARIATION(e, 1), brought(e, ANIMAL, text_at(ITEMS[at].name));
}
static void set_magic(int on)
{
    if (on != M_PORTAL)
        g_portal.set = g_portal.next = 0;
}
static void tick_magic(void)
{
    if (g_magic == M_PORTAL)
        portals();
    const int shot = IS_PED_SHOOTING(g_game.ped), target = aimed_at(), alive = target && IS_ENTITY_A_PED(target);
    game_vec hit = {{0}, {0}, {0}};
    if (g_magic <= M_BEAST) {
        if (!GET_PED_LAST_WEAPON_IMPACT_COORD(g_game.ped, &hit)) /* true in the frame of the hit */
            return;
        const vec3 at = {hit.x.f, hit.y.f, hit.z.f};
        if (menu_tell) {
            char s[64], *to = put_int(s, s + sizeof(s), (int)at.x);
            to = put_int(put(to, s + sizeof(s), " "), s + sizeof(s), (int)at.y), put_int(put(to, s + sizeof(s), " "), s + sizeof(s), (int)at.z);
            menu_tell("a magic bullet hit at ", s);
        }
        if (g_magic == M_LIGHTNING)
            _FORCE_LIGHTNING_FLASH_AT_COORDS(at.x, at.y, at.z, -1);
        else if (g_magic == M_TRAVEL)
            put_at(mover(), at);
        else if (g_magic == M_PORTAL) {
            g_portal.at[g_portal.next] = at, g_portal.next = !g_portal.next;
            g_portal.set += g_portal.set < 2, g_portal.rest = g_game.now + 1000000;
        } else if (g_magic == M_BEAST) {
            const group *g = &L_ANIMALS[pick(2)]; /* no fish, no dogs */
            const int which = g->first + pick(g->count);
            if (!g_wait.what)
                g_beast_at = at, wait_for(WAIT_MODEL, ITEMS[which].hash, 0, drop_beast, which);
        }
        else
            explode_at(at, g_magic == M_EXPLODE ? 22 : g_magic == M_FIRE ? 30 : 31);
        return;
    }
    if (g_magic == M_PELT) {
        if (alive && !IS_PED_HUMAN(target) && !_IS_THIS_MODEL_A_HORSE(GET_ENTITY_MODEL(target)))
            _SET_PED_QUALITY(target, 2), _SET_PED_DAMAGE_CLEANLINESS(target, 2);
        return;
    }
    if (!target || (!shot && !(g_magic == M_REVIVE && g_game.fired)))
        return;
    const vec3 way = looking(), at = place_of(target);
    switch (g_magic) {
    case M_FREEZE: case M_THAW: FREEZE_ENTITY_POSITION(target, g_magic == M_FREEZE); break;
    case M_PUSH: push(alive && IS_PED_ON_MOUNT(target) ? GET_MOUNT(target) : target, (vec3){way.x * 90, way.y * 90, way.z * 90 + 12}, 0); break;
    case M_PULL: {
        const vec3 by = add(g_game.at, at, -1);
        push(alive && IS_PED_ON_MOUNT(target) ? GET_MOUNT(target) : target, (vec3){by.x * 1.5f, by.y * 1.5f, by.z * 1.5f + 6}, 0);
        break;
    }
    case M_GIANT: case M_TINY:
        if (alive)
            _SET_PED_SCALE(target, g_magic == M_GIANT ? 2.5f : 0.3f);
        break;
    case M_REMOVE: remove_entity(target); break;
    case M_REVIVE:
        if (alive)
            RESURRECT_PED(target), REVIVE_INJURED_PED(target), CLEAR_PED_TASKS_IMMEDIATELY(target, 1, 1);
        break;
    case M_BLEED:
        if (alive)
            _TASK_ANIMAL_BLEED_OUT(target, g_game.ped, 0, in_hand(), 0, 0);
        break;
    case M_RIDE:
        if (alive && _IS_THIS_MODEL_A_HORSE(GET_ENTITY_MODEL(target)))
            SET_PED_ONTO_MOUNT(g_game.ped, target, -1, 1);
        else if (IS_ENTITY_A_VEHICLE(target))
            SET_PED_INTO_VEHICLE(g_game.ped, target, -1);
        break;
    case M_SWAP: put_at(target, g_game.at), put_at(g_game.ped, at); break;
    }
}

/* ---- the horse; every one of these is undone on a horse that is left for another ---- */

static void set_h_unhurt(int on) { SET_ENTITY_INVINCIBLE(g_game.horse, on); }
static void tick_h_stamina(void) { SET_PED_RESET_FLAG(g_game.horse, 6, 1), _RESTORE_PED_STAMINA(g_game.horse, 100); }
static void tick_h_cores(void) { fill_cores(g_game.horse, 2); }
static void set_h_hidden(int on) { SET_ENTITY_VISIBLE(g_game.horse, !on); }
static void set_h_steady(int on) { steady(g_game.horse, on); }
static void set_h_calm(int on) { SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(g_game.horse, on); }
static void tick_h_calm(void) { _SET_PED_MOTIVATION(g_game.horse, 3, 0, 0); }
static void tick_h_clean(void) { CLEAR_PED_ENV_DIRT(g_game.horse); }
static void set_hooves(int on) { SET_PED_CONFIG_FLAG(g_game.horse, 207, on); }
static void tick_h_run(void)
{
    static const float PUSH[] = {0, 12, 22, 35};
    if (g_game.riding && g_game.held & PAD_CROSS && !IS_ENTITY_IN_AIR(g_game.horse, 0) && !g_fly)
        push(g_game.horse, (vec3){0, PUSH[g_horse_run], 0}, 1);
}
static void tick_h_jump(void)
{
    static const float UP[] = {0, 6, 11, 20};
    if (g_game.riding && g_game.press & PAD_SQUARE && !IS_ENTITY_IN_AIR(g_game.horse, 0) && !g_fly) {
        const vec3 v = GET_ENTITY_SPEED_VECTOR(g_game.horse, 0);
        SET_ENTITY_VELOCITY(g_game.horse, v.x, v.y, UP[g_horse_jump]);
    }
}
static void tick_whistle(void)
{
    static uint64_t since; /* D-pad up, held: the whistle on the PS4's controller */
    if (g_game.press & PAD_UP)
        since = g_game.now;
    if (g_game.held & PAD_UP && since && g_game.now - since > 350000 && g_game.horse && !g_game.riding)
        SET_PED_ONTO_MOUNT(g_game.ped, g_game.horse, -1, 0), since = 0;
}

/* ---- the wagon ---- */

static void set_tough(int on)
{
    const int v = g_game.wagon;
    SET_VEHICLE_CAN_BREAK(v, !on);
    SET_VEHICLE_WHEELS_CAN_BREAK(v, !on);
    SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE(v, !on);
    SET_VEHICLE_HAS_STRONG_AXLES(v, on);
    SET_ENTITY_CAN_BE_DAMAGED(v, !on);
    SET_ENTITY_INVINCIBLE(v, on);
}
static void set_hitched(int on)
{
    _SET_DRAFT_VEHICLE_ANIMALS_CAN_DETACH(g_game.wagon, !on);
    _SET_DRAFT_VEHICLE_YOKE_CAN_BREAK(g_game.wagon, !on);
}
static int team(int out[8])
{
    const uint32_t model = GET_ENTITY_MODEL(g_game.wagon);
    int n = 0;
    if (!g_game.wagon || !_IS_THIS_MODEL_A_DRAFT_VEHICLE(model))
        return 0;
    for (int i = 0, all = _GET_NUM_DRAFT_VEHICLE_HARNESS_PED(model); i <= all && n < 8; i++)
        if ((out[n] = _GET_PED_IN_DRAFT_HARNESS(g_game.wagon, i)))
            n++;
    return n;
}
static void set_team(int on)
{
    int horses[8];
    for (int i = team(horses); i-- > 0;)
        SET_ENTITY_INVINCIBLE(horses[i], on), steady(horses[i], on);
}
static void tick_boost(void)
{
    static const float PUSH[] = {0, 0.25f, 0.5f, 0.9f};
    if (!g_game.driving || !(g_game.held & PAD_CROSS) || g_fly)
        return;
    const float speed = GET_ENTITY_SPEED_VECTOR(g_game.wagon, 1).y + PUSH[g_boost];
    if (IS_THIS_MODEL_A_TRAIN(GET_ENTITY_MODEL(g_game.wagon)))
        _SET_TRAIN_MAX_SPEED(g_game.wagon, 200), SET_TRAIN_SPEED(g_game.wagon, speed);
    else
        SET_VEHICLE_FORWARD_SPEED(g_game.wagon, speed);
}

/* ---- the world ---- */

static void set_clock(int on) { PAUSE_CLOCK(on, 0); }
static int g_lapse;
static const char *const LAPSE_NAMES[] = {"Off", "Slow", "Normal", "Fast"};
static void tick_lapse(void)
{
    static uint64_t next;
    static const int EVERY[] = {0, 100000, 30000, 5000};
    if (g_game.now >= next)
        next = g_game.now + (uint64_t)EVERY[g_lapse], ADD_TO_CLOCK_TIME(0, 1, 0);
}
static void set_sky_kept(int on) { _SET_WEATHER_TYPE_FROZEN(on); }
static void set_slow(int on) { SET_TIME_SCALE(SLOW[on]); }
static void set_snow_map(int on)
{
    if (on)
        SET_WEATHER_TYPE(0xefb6eff6 /* SNOW */, 1, 1, 0, 0, 0), _SET_SNOW_COVERAGE_TYPE(3), _SET_SNOW_LEVEL(100);
    else
        _SET_SNOW_LEVEL(0), CLEAR_WEATHER_TYPE_PERSIST(), _SET_SNOW_COVERAGE_TYPE(0);
    _SET_WEATHER_TYPE_FROZEN(on);
}
static void set_guarma(int on) { _SET_GUARMA_WORLDHORIZON_ACTIVE(on); }
static void set_far_lights(int on) { _DISABLE_FAR_ARTIFICIAL_LIGHTS(on); }
static void others(void (*f)(int ped, int on), int on)
{
    int all[64];
    for (int i = around(NEAR_PEDS, 150, all, COUNT(all)); i-- > 0;)
        f(all[i], on);
}
static void giant(int ped, int on) { _SET_PED_SCALE(ped, on ? 2.5f : 1.0f); }
static void floats(int ped, int on) { SET_ENTITY_HAS_GRAVITY(ped, !on); }
static void set_giants(int on) { others(giant, on); }
static void set_floats(int on) { others(floats, on); }
static void tick_giants(void)
{
    static uint64_t next; /* newcomers, once a second */
    if (g_game.now >= next)
        next = g_game.now + 1000000, set_giants(1);
}
/* Someone on their feet doesn't notice a push: down first. */
static void limp(int e)
{
    if (IS_ENTITY_A_PED(e) && !IS_PED_RAGDOLL(e))
        SET_PED_TO_RAGDOLL(e, 6000, 6000, 0, 0, 0, 0);
}
static void tick_floats(void)
{
    static uint64_t next;
    int all[32];
    if (g_game.now >= next)
        next = g_game.now + 1000000, set_floats(1);
    for (int i = around(NEAR_PEDS, 60, all, COUNT(all)); i-- > 0;) {
        const vec3 at = place_of(all[i]);
        const float sway = (float)(g_game.now / 10000 % 3600) / 10 + (float)(all[i] % 360);
        limp(all[i]);
        SET_ENTITY_VELOCITY(all[i], 0.3f * sine(sway), 0.3f * cosine(sway), at.z < g_game.at.z + 3 ? 0.9f : -0.2f);
    }
}
static void tick_empty(void)
{
    SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(0);
    _SET_AMBIENT_PED_DENSITY_MULTIPLIER_THIS_FRAME(0);
    SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0);
}
/* Rocks fall from the sky around the player and blow up where they land. The core moves them itself: most
 * rocks of the game are part of the landscape and don't fall. */
static struct {
    int e;
    vec3 at, by;
    float ground;
} g_rock[8];
static void set_meteors(int on)
{
    for (int i = 0; !on && i < COUNT(g_rock); i++)
        if (g_rock[i].e)
            remove_entity(g_rock[i].e), g_rock[i].e = 0;
}
static void tick_meteors(void)
{
    static const char *const ROCKS[] = {"s_gri_rock_l_03", "s_gri_rock_m_03", "s_gry_rock01x", "s_rock01x", "p_gen_rockcluster01x"};
    static uint64_t next;
    static uint32_t rock;
    for (int i = 0; !rock && i < COUNT(ROCKS); i++)
        if (IS_MODEL_IN_CDIMAGE(hash_of(ROCKS[i])))
            rock = hash_of(ROCKS[i]);
    for (int i = 0; i < COUNT(g_rock); i++) {
        const int e = g_rock[i].e;
        if (e && DOES_ENTITY_EXIST(e)) {
            const vec3 at = g_rock[i].at = add(g_rock[i].at, g_rock[i].by, g_game.dt);
            put_at(e, at), SET_ENTITY_ROTATION(e, at.z * 7, at.z * 4, 0, 2, 1);
            if (at.z <= g_rock[i].ground)
                ADD_EXPLOSION(at.x, at.y, g_rock[i].ground, 17, 1, 1, 0, 1), remove_entity(e), g_rock[i].e = 0;
        } else if (g_rock[i].e = 0, g_game.now >= next) {
            next = g_game.now + 900000, REQUEST_MODEL(rock, 0);
            if (!HAS_MODEL_LOADED(rock))
                continue;
            const float x = g_game.at.x + (float)(pick(91) - 45), y = g_game.at.y + (float)(pick(91) - 45);
            float ground = g_game.at.z;
            if (!GET_GROUND_Z_FOR_3D_COORD(x, y, g_game.at.z + 40, &ground, 0))
                ground = g_game.at.z;
            g_rock[i].by = (vec3){(float)(pick(21) - 10), (float)(pick(21) - 10), -45};
            g_rock[i].at = add((vec3){x, y, ground}, g_rock[i].by, -2.5f), g_rock[i].ground = ground;
            g_rock[i].e = CREATE_OBJECT(rock, g_rock[i].at.x, g_rock[i].at.y, g_rock[i].at.z, 0, 1, 1, 0, 0);
            if (g_rock[i].e)
                SET_ENTITY_LOD_DIST(g_rock[i].e, 500), SET_ENTITY_COLLISION(g_rock[i].e, 0, 0), FREEZE_ENTITY_POSITION(g_rock[i].e, 1);
        }
    }
}
static void set_no_guards(int on)
{
    for (int i = 0; on && i < L_ZONES[0].count; i++)
        _DISABLE_GUARD_ZONE(text_at(ITEMS[L_ZONES[0].first + i].more));
}
static void set_no_music(int on) { SET_AUDIO_FLAG("EnableIdleMusic", !on); }
static void set_no_whistles(int on) { SET_AUDIO_FLAG("SuppressNewAndExistingTrainWhistles", on); }
static vec3 g_storm;
static void set_storm(int on)
{
    if (on)
        g_storm = in_view(15), menu_say("Stand back");
}
static void tick_storm(void)
{
    int all[40];
    for (int kind = NEAR_PEDS; kind <= NEAR_WAGONS; kind++)
        for (int i = around(kind, 60, all, COUNT(all)); i-- > 0;) {
            const vec3 to = add(g_storm, place_of(all[i]), -1);
            const float far = apart(to, (vec3){0, 0, to.z}) + 0.1f, in = far > 5 ? 7 / far : -1 / far, round = 11 / far;
            limp(all[i]);
            SET_ENTITY_VELOCITY(all[i], to.x * in - to.y * round, to.y * in + to.x * round, to.z > -9 ? 3.5f : -2);
        }
}

/* A camera of its own. Free: the left stick moves it, the right one turns it, L2 is slower and R2 faster. */
enum { VIEW_GAME, VIEW_FREE, VIEW_ABOVE };
static int g_view, g_camera;
static const char *const VIEW_NAMES[] = {"The game's", "Free", "From above"};
static void set_view(int on)
{
    static int held; /* what stands still meanwhile */
    if (g_camera && DOES_CAM_EXIST(g_camera))
        SET_CAM_ACTIVE(g_camera, 0), DESTROY_CAM(g_camera, 0);
    g_camera = 0;
    if (held && DOES_ENTITY_EXIST(held))
        FREEZE_ENTITY_POSITION(held, 0);
    held = on == VIEW_FREE ? mover() : 0;
    if (held)
        FREEZE_ENTITY_POSITION(held, 1);
    if (on) {
        const vec3 at = GET_GAMEPLAY_CAM_COORD(), turn = GET_GAMEPLAY_CAM_ROT(2);
        g_camera = CREATE_CAM("DEFAULT_SCRIPTED_CAMERA", 1);
        SET_CAM_COORD(g_camera, at.x, at.y, at.z), SET_CAM_ROT(g_camera, turn.x, 0, turn.z, 2), SET_CAM_FOV(g_camera, 60);
        SET_CAM_ACTIVE(g_camera, 1);
    }
    RENDER_SCRIPT_CAMS(on != 0, on != VIEW_FREE, on == VIEW_FREE ? 0 : 1500, 1, 0, 0);
}
static void tick_view(void)
{
    if (g_view == VIEW_ABOVE) {
        const float up = g_game.riding || g_game.driving ? 24 : 19;
        SET_CAM_COORD(g_camera, g_game.at.x, g_game.at.y, g_game.at.z + up);
        SET_CAM_ROT(g_camera, -90, 0, GET_GAMEPLAY_CAM_ROT(2).z, 2);
        return;
    }
    vec3 turn = GET_CAM_ROT(g_camera, 2), at = GET_CAM_COORD(g_camera);
    const float step = g_game.dt * (g_game.aim ? 3 : g_game.fire ? 60 : 12);
    turn.z -= g_game.rx * 90 * g_game.dt, turn.x += g_game.ry * 70 * g_game.dt;
    turn.x = turn.x > 85 ? 85 : turn.x < -85 ? -85 : turn.x;
    const vec3 ahead = {-sine(turn.z) * cosine(turn.x), cosine(turn.z) * cosine(turn.x), sine(turn.x)}, side = {cosine(turn.z), sine(turn.z), 0};
    const vec3 from = at;
    at = add(add(at, ahead, g_game.ly * step), side, g_game.lx * step);
    if (apart(at, g_game.at) > 250) /* the world is only there around the player */
        at = from;
    SET_CAM_COORD(g_camera, at.x, at.y, at.z), SET_CAM_ROT(g_camera, turn.x, 0, turn.z, 2);
    DISABLE_ALL_CONTROL_ACTIONS(0);
}
static int g_zoom;
static const char *const ZOOM_NAMES[] = {"The game's", "Close", "Far", "Farther", "Very far"};
static void tick_zoom(void)
{
    static const float FAR[] = {0, 1.5f, 8, 14, 28};
    SET_THIRD_PERSON_CAM_ORBIT_DISTANCE_LIMITS_THIS_UPDATE(0, FAR[g_zoom]);
}
static void set_no_hud(int on) { DISPLAY_HUD(!on), DISPLAY_RADAR(!on); }
static void tick_no_blur(void) { SET_GAMEPLAY_CAM_MAX_MOTION_BLUR_STRENGTH_THIS_UPDATE(0); }
static void set_no_shake(int on) { SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE(on ? 0.0f : 1.0f); }

static void tick_crosshair(void)
{
    if (g_menu.open)
        return;
    g_panel.x = g_panel.y = 0, g_panel.size = 1;
    box(956, 536, 8, 8, (colour){0, 0, 0, 150}), box(958, 538, 4, 4, (colour){255, 255, 255, 230});
}
static void tick_scan(void)
{
    int all[24];
    if (g_menu.open)
        return;
    g_panel.x = g_panel.y = 0, g_panel.size = 1;
    for (int i = around(NEAR_PEDS, 120, all, COUNT(all)); i-- > 0;) {
        const vec3 at = place_of(all[i]);
        slot x = {0}, y = {0};
        char s[16];
        if (IS_ENTITY_DEAD(all[i]) || !GET_SCREEN_COORD_FROM_WORLD_COORD(at.x, at.y, at.z + 1, &x, &y))
            continue;
        const int foe = IS_PED_IN_COMBAT(all[i], g_game.ped), beast = !IS_PED_HUMAN(all[i]);
        const colour c = foe ? (colour){236, 74, 60, 255} : beast ? (colour){232, 182, 107, 255} : PAPER;
        draw((picture){D_MENU, "menu_icon_circle"}, x.f * 1920 - 7, y.f * 1080 - 7, 14, 14, 0, c);
        put(put_int(s, s + sizeof(s), (int)apart(at, g_game.at)), s + sizeof(s), " m");
        words(s, x.f * 1920 - 80, x.f * 1920 + 80, y.f * 1080 + 18, 18, foe ? "EC4A3C" : beast ? "E8B66B" : PAPER_HEX, CENTRE);
    }
}

/* Honor is a number in the game's own memory, and a statistic that follows it (cowboy-menu). */
enum { HONOR = 11170, HONOR_WIDE = 7898 };
static int *story_number(int index)
{
    const int block = index >> 18;
    if (!g_host->numbers || !g_host->numbers_here || !((const volatile uint8_t *)g_host->numbers_here)[block])
        return 0;
    const uint64_t at = ((const volatile uint64_t *)g_host->numbers)[block];
    return at ? (int *)(at + (uint64_t)(index & 0x3ffff) * 8) : 0;
}
static int honor_most(void)
{
    const int *wide = story_number(HONOR_WIDE);
    return wide && *wide >> 6 & 1 ? 320 : 240;
}
/* The bar on the screen and the picture in the pause menu have a level of their own, 1 (worst) to 16, which the
 * game writes when an event takes the honor to another level. The same writes here, or they'd stay as they are.
 * The game keeps their handles next to each other in its memory; asking for the first one by name shows
 * whether that is still the place. How often you reached the highest level isn't touched, a trophy hangs on it. */
enum { ICONS = 1954819, BAR_UNTIL = ICONS + 1, BAR_SHOWN, BAR_LEVEL = ICONS + 4, PAUSE_ROW = ICONS + 8 };
static int honor_level(int honor)
{
    const int far = (honor < 0 ? -honor : honor) / 40, level = far < 1 ? 1 : far > 8 ? 8 : far;
    return honor < 0 ? 9 - level : 8 + level;
}
static void honor_bar(int honor, int show)
{
    int *icons = story_number(ICONS), *last = story_number(PAUSE_ROW + 35);
    if (!icons || !last || !*icons || *icons != _DATABINDING_GET_DATA_CONTAINER_FROM_PATH("RPGStatusIcons"))
        return;
    const int level = honor_level(honor);
#define HANDLE(at) (*story_number(at))
    if (DATABINDING_IS_ENTRY_VALID((uint32_t)HANDLE(BAR_LEVEL)))
        _DATABINDING_WRITE_DATA_INT(HANDLE(BAR_LEVEL), level);
    const int off = HANDLE(PAUSE_ROW + 19), name = HANDLE(PAUSE_ROW + 23), file = HANDLE(PAUSE_ROW + 27), on = HANDLE(PAUSE_ROW + 35);
    if (DATABINDING_IS_ENTRY_VALID((uint32_t)off) && DATABINDING_IS_ENTRY_VALID((uint32_t)name) &&
        DATABINDING_IS_ENTRY_VALID((uint32_t)file) && DATABINDING_IS_ENTRY_VALID((uint32_t)on)) {
        char picture_name[16];
        char *end = put(picture_name, picture_name + sizeof(picture_name), level > 8 ? "HONOR_GOOD_" : "HONOR_BAD_");
        put_int(end, picture_name + sizeof(picture_name), level > 8 ? level - 8 : 9 - level);
        _DATABINDING_WRITE_DATA_BOOL(off, 0), _DATABINDING_WRITE_DATA_BOOL(on, 1);
        _DATABINDING_WRITE_DATA_STRING(name, picture_name), _DATABINDING_WRITE_DATA_STRING(file, "pausemenu_player");
    }
    if (show) { /* the game takes the bar away again itself */
        HANDLE(BAR_UNTIL) = GET_GAME_TIMER() + 4000, HANDLE(BAR_SHOWN) = 1;
        _ENABLE_HUD_CONTEXT(0x074132ef /* HUD_CTX_HONOR_SHOW */);
    }
#undef HANDLE
}
static void honor_write(int to, int show)
{
    int *honor = story_number(HONOR);
    const uint64_t stat[2] = {0x89587b4e /* HONOR_CURRENT */, 0};
    if (!honor) {
        menu_say("Load your save first");
        return;
    }
    *honor = to, STAT_ID_SET_INT(stat, to, 1);
    honor_bar(to, show);
}
static void honor_set(int to) { honor_write(to, 1); }
static int g_honor_kept;
static void set_honor_lock(int on)
{
    const int *honor = story_number(HONOR);
    if (on && honor)
        g_honor_kept = *honor;
}
static void tick_honor_lock(void)
{
    const int *honor = story_number(HONOR);
    if (honor && *honor != g_honor_kept)
        honor_write(g_honor_kept, 0);
}

/* ---- all of them ---- */

enum { OF_WORLD, OF_PED, OF_HORSE, OF_WAGON }; /* told again when there is another one */

/* X(what, name, help, the function it needs, of whom, when it changes, every frame). Without something for
 * every frame the change is made again once a second, because the game's missions undo some of them. */
static void tick_nothing(void) {}
#define BODY(X) \
    X(unhurt, "Can't be hurt", "Nothing takes your health", SET_PLAYER_INVINCIBLE, OF_PED, set_unhurt, tick_unhurt) \
    X(heal, "Heal by yourself", "Your health comes back at once", SET_ENTITY_HEALTH, OF_PED, 0, tick_heal) \
    X(stamina, "Endless stamina", "Swimming too", SET_PED_RESET_FLAG, OF_PED, 0, tick_stamina) \
    X(dead_eye, "Endless Dead Eye", "Eagle Eye too", _MODIFY_INFINITE_TRAIL_VISION, OF_PED, set_dead_eye, tick_dead_eye) \
    X(cores, "Cores never drain", 0, _SET_ATTRIBUTE_CORE_VALUE, OF_PED, 0, tick_cores) \
    X(gold, "Golden cores", "Fortified for as long as this is on", ENABLE_ATTRIBUTE_OVERPOWER, OF_PED, 0, tick_gold) \
    X(steady, "Never fall over", "Hits and crashes don't knock you down", SET_PED_CAN_RAGDOLL, OF_PED, set_steady, 0) \
    X(clean, "Always clean", 0, CLEAR_PED_ENV_DIRT, OF_PED, 0, tick_clean) \
    X(dry, "Never drown", 0, SET_PED_RESET_FLAG, OF_PED, 0, tick_dry)
#define EYES(X) \
    X(ignored, "Ignored by everyone", 0, SET_EVERYONE_IGNORE_PLAYER, OF_PED, set_ignored, tick_ignored) \
    X(beasts, "Ignored by animals", "Walk right up to them", _SET_PED_ANIMAL_DETECTION_MODIFIER, OF_PED, set_beasts, 0) \
    X(silent, "Make no noise", 0, SET_PLAYER_NOISE_MULTIPLIER, OF_PED, set_silent, 0) \
    X(hidden, "Invisible", 0, SET_ENTITY_VISIBLE, OF_PED, set_hidden, 0)
#define LAWLESS(X) \
    X(lawless, "Never wanted", "Lawmen leave you alone", _SET_LAW_DISABLED, OF_PED, set_lawless, tick_lawless)
#define MOVING(X) \
    X(camp, "Run in camp", "No forced walk in camps and towns", SET_PED_MAX_MOVE_BLEND_RATIO, OF_PED, 0, tick_camp) \
    X(water, "Walk and ride on water", 0, TEST_VERTICAL_PROBE_AGAINST_ALL_WATER, OF_PED, set_water, tick_water) \
    X(walls, "Walk through things", "Doors, fences and people", SET_PED_CAPSULE, OF_PED, set_walls, tick_walls) \
    X(field, "Push everything away", "People and wagons keep their distance", _GET_ENTITIES_NEAR_POINT, OF_PED, 0, tick_field) \
    X(skin, "Skin animals at once", 0, GET_IS_TASK_ACTIVE, OF_PED, 0, tick_skin)
#define GUNS(X) \
    X(ammo, "Endless ammunition", 0, SET_PED_INFINITE_AMMO, OF_PED, set_ammo, tick_ammo) \
    X(reload, "Never reload", 0, _SET_PED_INFINITE_AMMO_CLIP, OF_PED, set_reload, 0) \
    X(cock, "Cocks by itself", "Every pull of R2 fires", _SET_FORCE_CURRENT_WEAPON_INTO_COCKED_STATE, OF_PED, 0, tick_cock) \
    X(rapid, "Rapid fire", "Hold L2 and R2", SHOOT_SINGLE_BULLET_BETWEEN_COORDS, OF_PED, 0, tick_rapid) \
    X(heads, "Every shot hits the head", 0, GET_PED_BONE_COORDS, OF_PED, 0, tick_heads) \
    X(dual, "Two guns at once", "Carry two and pick both in the weapon wheel. No second holster needed", _SET_ALLOW_DUAL_WIELD, OF_PED, set_dual, 0) \
    X(wear, "Weapons stay clean", "They don't wear down", _SET_WEAPON_DEGRADATION_MODIFIER, OF_PED, set_wear, 0) \
    X(seek, "Shots find who fights you", "Aim anywhere: the nearest one is hit", IS_PED_IN_COMBAT, OF_PED, 0, tick_seek) \
    X(trigger, "Fires by itself", "As soon as someone is under the crosshair", GET_ENTITY_PLAYER_IS_FREE_AIMING_AT, OF_PED, 0, tick_trigger) \
    X(first_aim, "First person only while aiming", "Choose first person in the game first", DISABLE_ON_FOOT_FIRST_PERSON_VIEW_THIS_UPDATE, OF_PED, 0, tick_first_aim) \
    X(lantern, "Rainbow lantern", "With a lantern in your hand", _SET_LIGHTS_COLOR_FOR_ENTITY, OF_PED, 0, tick_lantern) \
    X(calm_aim, "Slow motion while aiming", 0, SET_TIME_SCALE, OF_WORLD, set_calm_aim, tick_calm_aim) \
    X(laser, "Laser sight", 0, GET_SCREEN_COORD_FROM_WORLD_COORD, OF_PED, 0, tick_laser) \
    X(grab, "Lift things by aiming", "L2 lifts what you aim at, R2 throws it", GET_ENTITY_PLAYER_IS_FREE_AIMING_AT, OF_PED, set_grab, tick_grab)
#define RIDING(X) \
    X(h_unhurt, "Can't be hurt", 0, SET_ENTITY_INVINCIBLE, OF_HORSE, set_h_unhurt, 0) \
    X(h_stamina, "Endless stamina", 0, _RESTORE_PED_STAMINA, OF_HORSE, 0, tick_h_stamina) \
    X(h_cores, "Cores never drain", 0, _SET_ATTRIBUTE_CORE_VALUE, OF_HORSE, 0, tick_h_cores) \
    X(h_steady, "Never falls over", 0, SET_PED_CAN_RAGDOLL, OF_HORSE, set_h_steady, 0) \
    X(h_calm, "Always calm", "Snakes, wolves and gunfire don't scare it", _SET_PED_MOTIVATION, OF_HORSE, set_h_calm, tick_h_calm) \
    X(h_clean, "Always clean", 0, CLEAR_PED_ENV_DIRT, OF_HORSE, 0, tick_h_clean) \
    X(h_hidden, "Invisible", 0, SET_ENTITY_VISIBLE, OF_HORSE, set_h_hidden, 0) \
    X(seated, "Never thrown off", "Horses and wagons", SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE, OF_PED, set_seated, 0) \
    X(whistle, "Whistle brings you into the saddle", "Hold D-pad up", SET_PED_ONTO_MOUNT, OF_PED, 0, tick_whistle) \
    X(hooves, "Burning hooves", 0, SET_PED_CONFIG_FLAG, OF_HORSE, set_hooves, 0)
#define DRIVING(X) \
    X(tough, "Unbreakable", "Wheels and axles hold", SET_VEHICLE_CAN_BREAK, OF_WAGON, set_tough, 0) \
    X(team, "Horses can't be hurt", 0, _GET_PED_IN_DRAFT_HARNESS, OF_WAGON, set_team, 0) \
    X(hitched, "Horses stay hitched", 0, _SET_DRAFT_VEHICLE_ANIMALS_CAN_DETACH, OF_WAGON, set_hitched, 0)
#define TIME(X) \
    X(clock, "Stop the clock", 0, PAUSE_CLOCK, OF_WORLD, set_clock, 0)
#define SKY(X) \
    X(sky_kept, "Keep this weather", 0, _SET_WEATHER_TYPE_FROZEN, OF_WORLD, set_sky_kept, 0) \
    X(snow_map, "Snow everywhere", "Covers the whole map", _SET_SNOW_COVERAGE_TYPE, OF_WORLD, set_snow_map, tick_nothing) \
    X(guarma, "Guarma's horizon", 0, _SET_GUARMA_WORLDHORIZON_ACTIVE, OF_WORLD, set_guarma, 0)
#define PLACES(X) \
    X(empty, "Nobody around", "People and wagons stop coming", _SET_AMBIENT_PED_DENSITY_MULTIPLIER_THIS_FRAME, OF_WORLD, 0, tick_empty) \
    X(giants, "Everyone is a giant", 0, _SET_PED_SCALE, OF_WORLD, set_giants, tick_giants) \
    X(floats, "Everyone floats", 0, SET_PED_TO_RAGDOLL, OF_WORLD, set_floats, tick_floats) \
    X(storm, "Whirlwind", "Pulls in people, animals and wagons, 15 metres ahead of you", SET_ENTITY_VELOCITY, OF_WORLD, set_storm, tick_storm) \
    X(meteors, "Meteor shower", "Keep moving", ADD_EXPLOSION, OF_WORLD, set_meteors, tick_meteors) \
    X(no_snipers, "No invisible snipers", "In Guarma and New Austin nobody shoots you from nowhere", SHOOT_SINGLE_BULLET_BETWEEN_COORDS, OF_WORLD, set_no_snipers, 0) \
    X(no_guards, "No guarded places", "Walk into forts and camps; lasts until the next start", _DISABLE_GUARD_ZONE, OF_WORLD, set_no_guards, 0) \
    X(far_lights, "No lights far away", 0, _DISABLE_FAR_ARTIFICIAL_LIGHTS, OF_WORLD, set_far_lights, 0)
#define SOUNDS(X) \
    X(no_music, "No music while you wander", 0, SET_AUDIO_FLAG, OF_WORLD, set_no_music, 0) \
    X(no_whistles, "No train whistles", 0, SET_AUDIO_FLAG, OF_WORLD, set_no_whistles, 0)
#define SCREEN(X) \
    X(no_hud, "Hide the map and the cores", "For pictures and videos", DISPLAY_HUD, OF_WORLD, set_no_hud, 0) \
    X(no_blur, "No motion blur", 0, SET_GAMEPLAY_CAM_MAX_MOTION_BLUR_STRENGTH_THIS_UPDATE, OF_WORLD, 0, tick_no_blur) \
    X(crosshair, "Crosshair", "A small dot, also when you don't aim", DRAW_RECT, OF_WORLD, 0, tick_crosshair) \
    X(scan, "See everyone through walls", "People white, those who fight you red, animals gold", GET_SCREEN_COORD_FROM_WORLD_COORD, OF_WORLD, 0, tick_scan) \
    X(no_shake, "No camera shake", 0, SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE, OF_WORLD, set_no_shake, 0)
#define FAME(X) \
    X(honor_lock, "Keep my honor as it is", 0, STAT_ID_SET_INT, OF_WORLD, set_honor_lock, tick_honor_lock)
#define SUPPLIES(X) \
    X(supplies, "What you use comes back", "Food, tonics, herbs and tobacco", _INVENTORY_ADD_ITEM_WITH_GUID, OF_PED, set_supplies, tick_supplies)
#define SWITCHES(X) BODY(X) EYES(X) LAWLESS(X) MOVING(X) GUNS(X) RIDING(X) DRIVING(X) TIME(X) SKY(X) PLACES(X) SOUNDS(X) SCREEN(X) FAME(X) SUPPLIES(X)

/* choices that work like switches: X(value, the function it needs, of whom, when it changes, every frame) */
#define LEVELS(X) \
    X(g_run, APPLY_FORCE_TO_ENTITY, OF_PED, 0, tick_run) \
    X(g_jump, SET_SUPER_JUMP_THIS_FRAME, OF_PED, 0, tick_jump) \
    X(g_swim, SET_SWIM_MULTIPLIER_FOR_PLAYER, OF_PED, set_swim, 0) \
    X(g_size, _SET_PED_SCALE, OF_PED, set_size, 0) \
    X(g_horse_size, _SET_PED_SCALE, OF_HORSE, set_h_size, 0) \
    X(g_seen, SET_ENTITY_ALPHA, OF_PED, set_seen, 0) \
    X(g_drunk, _SET_PED_DRUNKNESS, OF_PED, set_drunk, tick_drunk) \
    X(g_damage, SET_PLAYER_WEAPON_DAMAGE_MODIFIER, OF_PED, set_damage, 0) \
    X(g_punch, SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER, OF_PED, set_punch, 0) \
    X(g_aim_help, SET_PLAYER_TARGETING_MODE, OF_PED, set_aim_help, 0) \
    X(g_hurt, SET_PLAYER_WEAPON_DEFENSE_MODIFIER, OF_PED, set_hurt, 0) \
    X(g_magic, IS_PED_SHOOTING, OF_PED, set_magic, tick_magic) \
    X(g_horse_run, APPLY_FORCE_TO_ENTITY, OF_HORSE, 0, tick_h_run) \
    X(g_horse_jump, SET_ENTITY_VELOCITY, OF_HORSE, 0, tick_h_jump) \
    X(g_boost, SET_VEHICLE_FORWARD_SPEED, OF_WAGON, 0, tick_boost) \
    X(g_view, CREATE_CAM, OF_WORLD, set_view, tick_view) \
    X(g_zoom, SET_THIRD_PERSON_CAM_ORBIT_DISTANCE_LIMITS_THIS_UPDATE, OF_WORLD, 0, tick_zoom) \
    X(g_lapse, ADD_TO_CLOCK_TIME, OF_WORLD, 0, tick_lapse) \
    X(g_slow, SET_TIME_SCALE, OF_WORLD, set_slow, tick_nothing) \
    X(g_fly, SET_ENTITY_COORDS_NO_OFFSET, OF_PED, set_fly, tick_fly)

enum {
#define X(what, ...) SW_##what,
    SWITCHES(X)
#undef X
    SW_COUNT
};
static int g_on[SW_COUNT]; /* what the menu says */
static int unhurt_wanted(void) { return g_on[SW_unhurt]; }

typedef struct {
    int *value, fn, of;
    void (*set)(int on);
    void (*tick)(void);
} effect;
static const effect EFFECT[] = {
#define X(what, name, help, needs, of, set, tick) {&g_on[SW_##what], F_##needs, of, set, tick},
    SWITCHES(X)
#undef X
#define X(value, needs, of, set, tick) {&value, F_##needs, of, set, tick},
    LEVELS(X)
#undef X
};
static int g_done[COUNT(EFFECT)]; /* what the game was told */

static int exists(int of) { return of == OF_WORLD ? 1 : of == OF_PED ? g_game.ped : of == OF_HORSE ? g_game.horse : g_game.wagon; }

/* `of` is about to be another one, or nobody: put this one back as it was. */
static void cheats_leave(int of, int still_there)
{
    for (int i = 0; i < COUNT(EFFECT); i++)
        if (EFFECT[i].of == of && g_done[i]) {
            if (still_there && EFFECT[i].set)
                EFFECT[i].set(0);
            g_done[i] = 0;
        }
}

/* Once a frame. `on` at all: 0 puts everything back, for an online session. */
static void cheats_step(int on)
{
    for (int i = 0; i < COUNT(EFFECT); i++) {
        const effect *e = &EFFECT[i];
        const int want = on ? *e->value : 0;
        if (!exists(e->of) || !has(e->fn))
            continue;
        if (want != g_done[i]) {
            if (e->set)
                e->set(want);
            g_done[i] = want;
        }
        else if (want && e->set && !e->tick && g_game.beat)
            e->set(want);
        if (want && e->tick)
            e->tick();
    }
    if (g_game.ped && has(F_SET_PLAYER_INVINCIBLE) && has(F_IS_ENTITY_IN_AIR))
        land_softly(on);
}

#endif
