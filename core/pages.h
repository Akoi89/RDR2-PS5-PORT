/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * pages.h: what is on the menu's pages, and what a press does once. What stays on is in cheats.h. Which
 * functions, and with which numbers: mostly from Evasion3356/Rampagio (MIT, THIRD_PARTY_NOTICES.md). */
#ifndef PORT_PAGES_H
#define PORT_PAGES_H

#include "cheats.h"

static void save_controller(int);
static void set_fps(int);
static void save_options(int);
static int g_triggers = 100, g_light = 1;

#define PIC(dict, name) {D_##dict, name}
#define ICON(name) .icon = {D_ITEMS, name}
#define HEAD(n) {.kind = ROW_HEAD, .name = n}
#define DO(n, f, a, needs, h) {.kind = ROW_DO, .name = n, .run = f, .arg = a, .help = h, .fn = F_##needs}
#define TO(n, p, a, h) {.kind = ROW_PAGE, .name = n, .to = &p##_page, .arg = a, .help = h}
#define CHOICE(n, v, list, needs, h) \
    {.kind = ROW_CHOICE, .name = n, .value = &v, .high = COUNT(list) - 1, .names = list, .help = h, .fn = F_##needs}
#define NUMBER(n, v, l, m, s, needs, h) \
    {.kind = ROW_NUMBER, .name = n, .value = &v, .low = l, .high = m, .step = s, .help = h, .fn = F_##needs}
#define NOW .keep = KEEP_NOT
#define PAGE(p, t) static const page p##_page = {.title = t, .rows = p##_rows, .count = COUNT(p##_rows)}
/* a row for each switch of cheats.h */
#define SWITCH(what, n, h, needs, ...) {.kind = ROW_SWITCH, .name = n, .help = h, .value = &g_on[SW_##what], .fn = F_##needs},

/* Words made up for a row: good until the next few rows are made. */
enum { SCRAPS = 64 }; /* twice what a full page of rows uses */
static char *scrap(void)
{
    static char all[SCRAPS][64];
    static int next;
    return all[next = (next + 1) % SCRAPS];
}
#define SCRAP_END(s) ((s) + 64)
static const char *amount(int n)
{
    char *s = scrap();
    put_int(put(s, SCRAP_END(s), "x"), SCRAP_END(s), n);
    return s;
}

/* ---- the lists as pages ---- */

static uint16_t g_bag[400];
enum { C_GUNS, C_AMMO, C_PARTS, C_HORSES, C_TACK, C_ITEMS, C_PEOPLE, C_ANIMALS, C_LEGENDS, C_STABLE, C_VEHICLES, C_OBJECTS, C_BE_PERSON,
       C_BE_ANIMAL, C_EMOTES, C_SCENES, C_WALKS, C_MOODS, C_LINES, C_EFFECTS, C_LOOKS, C_LIGHTS };
static void give_gun(int), give_ammo(int), give_part(int), wear_tack(int), give_item(int), bring(int), be(int), do_emote(int), do_scene(int),
    walk_like(int), feel_like(int), say_line(int), do_effect(int), wear_look(int), wear_light(int);
static void item_row(int at, row *r);
#define LIST(l) l, COUNT(l)
static const struct {
    const group *groups;
    int count;
    void (*run)(int at);
    int fn, pictures; /* pictures: the list has the names of some */
    void (*more)(int at, row *r);
    const char *help;
} LISTS[] = {
    [C_GUNS] = {LIST(L_WEAPONS), give_gun, F_GIVE_WEAPON_TO_PED, 1, 0, SAVED},
    [C_AMMO] = {LIST(L_AMMO), give_ammo, F__ADD_AMMO_TO_PED_BY_TYPE, 1, 0, SAVED},
    [C_PARTS] = {LIST(L_PARTS), give_part, F__GIVE_WEAPON_COMPONENT_TO_ENTITY, 0, 0, "Hold the weapon it belongs to"},
    [C_HORSES] = {LIST(L_HORSES), bring, F_CREATE_PED, 1, 0, 0},
    [C_TACK] = {LIST(L_TACK), wear_tack, F__APPLY_SHOP_ITEM_TO_PED, 0, 0, "On the horse you rode last"},
    [C_ITEMS] = {LIST(L_ITEMS), give_item, F__INVENTORY_ADD_ITEM_WITH_GUID, 1, item_row, SAVED},
    [C_PEOPLE] = {LIST(L_PEOPLE), bring, F_CREATE_PED, 0, 0, 0},
    [C_ANIMALS] = {LIST(L_ANIMALS), bring, F_CREATE_PED, 1, 0, 0},
    [C_LEGENDS] = {LIST(L_LEGENDS), bring, F_CREATE_PED, 1, 0, 0},
    [C_VEHICLES] = {LIST(L_VEHICLES), bring, F_CREATE_VEHICLE, 0, 0, 0},
    [C_OBJECTS] = {LIST(L_OBJECTS), bring, F_CREATE_OBJECT, 0, 0, 0},
    [C_BE_PERSON] = {LIST(L_PEOPLE), be, F_CREATE_PED, 0, 0, 0},
    [C_BE_ANIMAL] = {LIST(L_ANIMALS), be, F_CREATE_PED, 1, 0, 0},
    [C_EMOTES] = {LIST(L_EMOTES), do_emote, F_TASK_PLAY_EMOTE_WITH_HASH, 0, 0, 0},
    [C_SCENES] = {LIST(L_SCENES), do_scene, F_TASK_START_SCENARIO_IN_PLACE_HASH, 0, 0, 0},
    [C_WALKS] = {LIST(L_WALKS), walk_like, F__SET_PED_DESIRED_LOCO_MOTION_TYPE, 0, 0, 0},
    [C_MOODS] = {LIST(L_MOODS), feel_like, F_SET_FACIAL_IDLE_ANIM_OVERRIDE, 0, 0, 0},
    [C_LINES] = {LIST(L_LINES), say_line, F_PLAY_PED_AMBIENT_SPEECH_NATIVE, 0, 0, 0},
    [C_EFFECTS] = {LIST(L_EFFECTS), do_effect, F_START_PARTICLE_FX_NON_LOOPED_ON_ENTITY, 0, 0, 0},
    [C_LOOKS] = {LIST(L_LOOKS), wear_look, F_ANIMPOSTFX_PLAY, 0, 0, 0},
    [C_LIGHTS] = {LIST(L_LIGHTS), wear_light, F_SET_TIMECYCLE_MODIFIER, 0, 0, 0},
};

static int within(const group *g, int n, int at) { return at >= g[0].first && at < g[n - 1].first + g[n - 1].count; }

static int items_size(int arg) { return LISTS[arg >> 8].groups[arg & 255].count; }
static void items_fill(int arg, int i, row *r)
{
    const int at = LISTS[arg >> 8].groups[arg & 255].first + i;
    r->name = text_at(ITEMS[at].name), r->run = LISTS[arg >> 8].run, r->arg = at, r->fn = LISTS[arg >> 8].fn;
    r->help = LISTS[arg >> 8].help;
    if (LISTS[arg >> 8].pictures)
        r->icon = r->card = picture_of(ITEMS[at].more);
    if (LISTS[arg >> 8].more && !g_menu.walking)
        LISTS[arg >> 8].more(at, r);
}
static const page items_page = {.size = items_size, .fill = items_fill};

static int groups_size(int arg) { return LISTS[arg].count; }
static void groups_fill(int arg, int i, row *r)
{
    const group *g = &LISTS[arg].groups[i];
    r->kind = ROW_PAGE, r->name = text_at(g->name), r->to = &items_page, r->arg = arg << 8 | i;
    if (g_menu.walking)
        return;
    char *s = scrap();
    put_int(s, SCRAP_END(s), g->count), r->extra = s;
    if (LISTS[arg].pictures)
        for (int k = 0; k < g->count && !r->icon.dict; k++) /* the first picture there is */
            r->icon = picture_of(ITEMS[g->first + k].more);
}
static const page groups_page = {.size = groups_size, .fill = groups_fill};
#define GROUPS(n, c, h) {.kind = ROW_PAGE, .name = n, .to = &groups_page, .arg = c, .help = h}
#define GROUP(n, c, g, h) {.kind = ROW_PAGE, .name = n, .to = &items_page, .arg = (c) << 8 | (g), .help = h}

/* ---- the player ---- */

static int horse_now(void)
{
    if (!g_game.horse)
        menu_say("No horse yet: ride one first");
    return g_game.horse;
}
static int wagon_now(void)
{
    if (!g_game.wagon)
        menu_say("No wagon yet: sit on one first");
    return g_game.wagon;
}

static void heal(int ped) { SET_ENTITY_HEALTH(ped, GET_ENTITY_MAX_HEALTH(ped, 0), 0); }
static void refresh(int ped, int cores)
{
    heal(ped), fill_cores(ped, cores), _RESTORE_PED_STAMINA(ped, 100);
}
static void fill_me(int arg)
{
    (void)arg;
    refresh(g_game.ped, 3), RESTORE_PLAYER_STAMINA(g_game.player, 100);
    _SPECIAL_ABILITY_RESTORE_BY_AMOUNT(g_game.player, 100, 0, 0, 1);
    menu_say("Health, stamina and Dead Eye are full");
}
static void gold_me(int arg) { (void)arg, gold_cores(g_game.ped, 3, 1), menu_say("Fortified"); }
static void wash_me(int arg) { (void)arg, wash(g_game.ped), menu_say("Clean"); }
static void fall(int ped)
{
    steady(ped, 0);
    SET_PED_TO_RAGDOLL(ped, 3000, 3000, 0, 1, 1, "DraggedByCart");
}
static void fall_me(int arg)
{
    (void)arg;
    g_on[SW_steady] = 0, fall(g_game.ped);
}
static void die(int arg)
{
    (void)arg;
    g_on[SW_unhurt] = g_on[SW_heal] = 0;
    set_unhurt(0), SET_ENTITY_HEALTH(g_game.ped, 0, 0);
}
static void ranks(int ped, int n)
{
    for (int i = 0; i < n; i++)
        SET_ATTRIBUTE_BASE_RANK(ped, i, GET_MAX_ATTRIBUTE_RANK(ped, i));
}
static void ranks_me(int arg) { (void)arg, ranks(g_game.ped, 3), menu_say("Health, stamina and Dead Eye are at their highest level"); }

static void redress(int ped) { _UPDATE_PED_VARIATION(ped, 0, 1, 1, 1, 0); }
static int g_outfit;
static void wear_outfit(int arg) { (void)arg, _EQUIP_META_PED_OUTFIT_PRESET(g_game.ped, g_outfit, 0), redress(g_game.ped); }
static void any_outfit(int arg) { (void)arg, _SET_RANDOM_OUTFIT_VARIATION(g_game.ped, 1), redress(g_game.ped); }
static const struct {
    const char *name, *tag;
} CLOTHES[] = {{"Hat", "hats"}, {"Hair", "hair"}, {"Mask", "masks"}, {"Glasses", "eyewear"}, {"Beard", "beards_complete"}, {"Coat", "coats"},
               {"Closed coat", "coats_closed"}, {"Poncho", "ponchos"}, {"Vest", "vests"}, {"Shirt", "shirts_full"}, {"Neckwear", "neckwear"},
               {"Necktie", "neckties"}, {"Suspenders", "suspenders"}, {"Gloves", "gloves"}, {"Pants", "pants"}, {"Chaps", "chaps"},
               {"Boots", "boots"}, {"Spats", "spats"}, {"Gun belt", "gunbelts"}, {"Off-hand holster", "holsters_left"}, {"Satchel", "satchels"}};
static void undress(int i) { REMOVE_TAG_FROM_META_PED(g_game.ped, hash_of(CLOTHES[i].tag), 0), redress(g_game.ped); }
static int clothes_size(int arg) { return (void)arg, COUNT(CLOTHES); }
static void clothes_fill(int arg, int i, row *r)
{
    (void)arg;
    r->name = CLOTHES[i].name, r->run = undress, r->arg = i, r->fn = F_REMOVE_TAG_FROM_META_PED;
}
static const page undress_page = {.size = clothes_size, .fill = clothes_fill};
static const row clothes_rows[] = {
    {.kind = ROW_NUMBER, .name = "Outfit", .value = &g_outfit, .high = 200, .step = 1, .run = wear_outfit, .fn = F__EQUIP_META_PED_OUTFIT_PRESET, NOW,
     .help = "The outfits this character comes with"},
    DO("Surprise me", any_outfit, 0, _SET_RANDOM_OUTFIT_VARIATION, 0),
    TO("Take something off", undress, 0, "Change at a wardrobe to get it back"),
};
PAGE(clothes, "Clothes");

static const row player_rows[] = {
    {.kind = ROW_DO, .name = "Fill health and cores", .run = fill_me, .help = "Health, stamina and Dead Eye", .fn = F_SET_ENTITY_HEALTH,
     .icon = PIC(ITEMS, "consumable_restorative")},
    {.kind = ROW_DO, .name = "Fortify the cores", .run = gold_me, .help = "Fortified, until they run out", .fn = F_ENABLE_ATTRIBUTE_OVERPOWER,
     .icon = PIC(ITEMS, "consumable_tonic")},
    {.kind = ROW_DO, .name = "Wash", .run = wash_me, .help = "Dirt, blood and water", .fn = F_CLEAR_PED_ENV_DIRT, .icon = PIC(ITEMS, "kit_bandana")},
    {.kind = ROW_PAGE, .name = "Clothes", .to = &clothes_page, .icon = PIC(ITEMS, "clothing_generic_outfit")},
    HEAD("Staying alive"),
    BODY(SWITCH)
    CHOICE("Damage you take", g_hurt, HURT_NAMES, SET_PLAYER_WEAPON_DEFENSE_MODIFIER, 0),
    HEAD("Being noticed"),
    EYES(SWITCH)
    CHOICE("See-through", g_seen, SEEN_NAMES, SET_ENTITY_ALPHA, 0),
    HEAD("Getting around"),
    CHOICE("Running", g_run, RUN_NAMES, APPLY_FORCE_TO_ENTITY, "While you hold Cross"),
    CHOICE("Jumping", g_jump, JUMP_NAMES, SET_SUPER_JUMP_THIS_FRAME, "Hold Square to go higher"),
    CHOICE("Swimming", g_swim, RUN_NAMES, SET_SWIM_MULTIPLIER_FOR_PLAYER, 0),
    CHOICE("Flying", g_fly, FLY_NAMES, SET_ENTITY_COORDS_NO_OFFSET, "Where you look; Cross goes up, Square down. Horses and wagons fly too"),
    MOVING(SWITCH)
    HEAD("For fun"),
    CHOICE("Size", g_size, SIZE_NAMES, _SET_PED_SCALE, 0),
    NUMBER("Drunk", g_drunk, 0, 100, 10, _SET_PED_DRUNKNESS, 0),
    DO("Fall over", fall_me, 0, SET_PED_TO_RAGDOLL, 0),
    DO("Die", die, 0, SET_ENTITY_HEALTH, "Back to the last checkpoint in a mission"),
    HEAD("For good"),
    DO("Highest health, stamina and Dead Eye", ranks_me, 0, SET_ATTRIBUTE_BASE_RANK, SAVED),
};
PAGE(player, "Player");

/* ---- weapons ---- */

static int g_giving; /* weapons still to give, one a frame */
static void give(uint32_t weapon, int in_hand_)
{
    int rounds = 0;
    if (!GET_MAX_AMMO(g_game.ped, &rounds, weapon) || rounds < 1)
        rounds = 100;
    GIVE_WEAPON_TO_PED(g_game.ped, weapon, rounds, in_hand_, 1, 0, 1, 0.5f, 1, REASON_ADD, 1, 0, 0);
}
static void give_gun(int at) { give(ITEMS[at].hash, 1), menu_say(text_at(ITEMS[at].name)); }
static void give_guns(int arg)
{
    (void)arg;
    g_giving = L_WEAPONS[COUNT(L_WEAPONS) - 1].first + L_WEAPONS[COUNT(L_WEAPONS) - 1].count, menu_say("Handing over every weapon");
}
static void giving_step(void)
{
    if (g_giving && !HAS_PED_GOT_WEAPON(g_game.ped, ITEMS[--g_giving].hash, 0, 0) && IS_WEAPON_VALID(ITEMS[g_giving].hash))
        give(ITEMS[g_giving].hash, 0);
}
static void take_guns(int arg) { (void)arg, REMOVE_ALL_PED_WEAPONS(g_game.ped, 1, 1), menu_say("All weapons are gone"); }
static void drop_gun(int arg) { (void)arg, MAKE_PED_DROP_WEAPON(g_game.ped, 1, 0, 1, 0); }
static void give_ammo(int at) { _ADD_AMMO_TO_PED_BY_TYPE(g_game.ped, ITEMS[at].hash, 400, REASON_ADD), menu_say("As much as you can carry"); }
static void give_all_ammo(int arg)
{
    (void)arg;
    for (int i = L_AMMO[0].first; within(LIST(L_AMMO), i); i++)
        _ADD_AMMO_TO_PED_BY_TYPE(g_game.ped, ITEMS[i].hash, 400, REASON_ADD);
    menu_say("As much of everything as you can carry");
}
static int gun_now(void)
{
    const int gun = GET_CURRENT_PED_WEAPON_ENTITY_INDEX(g_game.ped, 0);
    if (!gun || !IS_PED_ARMED(g_game.ped, 4))
        menu_say("Hold a gun first");
    return IS_PED_ARMED(g_game.ped, 4) ? gun : 0;
}
static void give_part(int at)
{
    const int gun = gun_now();
    if (gun)
        _GIVE_WEAPON_COMPONENT_TO_ENTITY(gun, ITEMS[at].hash, in_hand(), 1);
}
static void every_part(int arg) /* the gun takes those that fit */
{
    const int gun = gun_now();
    (void)arg;
    if (!gun)
        return;
    for (int i = L_PARTS[0].first; within(LIST(L_PARTS), i); i++)
        _GIVE_WEAPON_COMPONENT_TO_ENTITY(gun, ITEMS[i].hash, in_hand(), 1);
    menu_say("Everything that fits is on it");
}
static void start_script(int stack) { START_NEW_SCRIPT(g_wait.name, stack); }
static void open_script(const char *name, int stack)
{
    if (GET_MISSION_FLAG())
        menu_say("Not during a mission");
    else if (GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH(hash_of(name)))
        menu_say("That is open already");
    else
        wait_for(WAIT_SCRIPT, 0, name, start_script, stack);
}
static void locker(int arg) { (void)arg, open_script("weapon_locker", 1024); }

static int magic_size(int arg) { return (void)arg, COUNT(MAGIC); }
static void take_magic(int i) { g_magic = i, menu_say(MAGIC[i].name); }
static void magic_fill(int arg, int i, row *r)
{
    (void)arg;
    r->name = MAGIC[i].name, r->help = MAGIC[i].help, r->run = take_magic, r->arg = i, r->fn = F_IS_PED_SHOOTING;
    r->extra = g_magic == i ? "In the gun" : 0;
}
static const page magic_page = {.size = magic_size, .fill = magic_fill};

static const row weapon_rows[] = {
    {.kind = ROW_PAGE, .name = "Give a weapon", .to = &groups_page, .arg = C_GUNS, .icon = PIC(ITEMS, "weapon_revolver_cattleman")},
    {.kind = ROW_PAGE, .name = "Give ammunition", .to = &groups_page, .arg = C_AMMO, .icon = PIC(ITEMS, "ammo_shotgun")},
    {.kind = ROW_PAGE, .name = "Parts and engravings", .to = &groups_page, .arg = C_PARTS, .icon = PIC(ITEMS, "kit_gun_oil")},
    {.kind = ROW_PAGE, .name = "Magic bullets", .to = &magic_page, .icon = PIC(ITEMS, "weapon_thrown_dynamite"), .help = "Explosive, travelling, freezing..."},
    HEAD("All at once"),
    DO("Give every weapon", give_guns, 0, GIVE_WEAPON_TO_PED, SAVED),
    DO("Give every kind of ammunition", give_all_ammo, 0, _ADD_AMMO_TO_PED_BY_TYPE, SAVED),
    DO("Best parts for this gun", every_part, 0, _GIVE_WEAPON_COMPONENT_TO_ENTITY, SAVED),
    DO("Open the weapon locker", locker, 0, START_NEW_SCRIPT, "Choose what you and your horse carry"),
    DO("Drop this weapon", drop_gun, 0, MAKE_PED_DROP_WEAPON, 0),
    DO("Take every weapon away", take_guns, 0, REMOVE_ALL_PED_WEAPONS, SAVED),
    HEAD("Shooting"),
    CHOICE("Damage", g_damage, DAMAGE_NAMES, SET_PLAYER_WEAPON_DAMAGE_MODIFIER, 0),
    CHOICE("Fists and knives", g_punch, DAMAGE_NAMES, SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER, 0),
    CHOICE("Aiming help", g_aim_help, AIM_NAMES, SET_PLAYER_TARGETING_MODE, 0),
    GUNS(SWITCH)
};
PAGE(weapon, "Weapons");

/* ---- the horse ---- */

static void fill_horse(int arg)
{
    (void)arg;
    if (horse_now())
        refresh(g_game.horse, 2), menu_say("Your horse is fresh again");
}
static void gold_horse(int arg)
{
    (void)arg;
    if (horse_now())
        gold_cores(g_game.horse, 2, 1), menu_say("Fortified");
}
static void wash_horse(int arg)
{
    (void)arg;
    if (horse_now())
        wash(g_game.horse), menu_say("Clean");
}
static void revive(int ped)
{
    RESURRECT_PED(ped), REVIVE_INJURED_PED(ped), CLEAR_PED_TASKS_IMMEDIATELY(ped, 1, 1), heal(ped);
}
static void revive_horse(int arg)
{
    (void)arg;
    if (horse_now())
        revive(g_game.horse);
}
static void bond(int arg)
{
    (void)arg;
    if (horse_now())
        _SET_MOUNT_BONDING_LEVEL(g_game.horse, 4), SET_ATTRIBUTE_BASE_RANK(g_game.horse, 7, 4), menu_say("Bonding is at its highest level");
}
static void own_horse(int arg)
{
    static const int YES[] = {211, 208, 209, 400, 297, 277, 319, 6}, NO[] = {136, 312, 113, 301};
    const int h = horse_now();
    (void)arg;
    if (!h)
        return;
    _SET_PED_AS_SADDLE_HORSE_FOR_PLAYER(g_game.player, h);
    _CLEAR_ACTIVE_ANIMAL_OWNER(h, 0), SET_PED_OWNS_ANIMAL(g_game.ped, h, 0), _SET_PED_PERSONALITY(h, 0x7c73408);
    _SET_PLAYER_MOUNT_STATE_ACTIVE(g_game.player, 1), _SET_ANIMAL_IS_WILD(h, 0);
    for (int i = 0; i < COUNT(YES); i++)
        SET_PED_CONFIG_FLAG(h, YES[i], 1);
    for (int i = 0; i < COUNT(NO); i++)
        SET_PED_CONFIG_FLAG(h, NO[i], 0);
    SET_ANIMAL_TUNING_BOOL_PARAM(h, 25, 0), SET_ANIMAL_TUNING_BOOL_PARAM(h, 24, 0);
    menu_say("This is your horse now");
}
static void get_on(int arg)
{
    (void)arg;
    if (horse_now())
        SET_PED_ONTO_MOUNT(g_game.ped, g_game.horse, -1, 1);
}
static void bring_horse(int arg)
{
    (void)arg;
    if (horse_now())
        put_at(g_game.horse, in_view(3));
}
static void fall_horse(int arg)
{
    (void)arg;
    if (horse_now())
        g_on[SW_h_steady] = 0, fall(g_game.horse);
}
static void sprint_horse(int arg) { (void)arg, BOOST_PLAYER_HORSE_SPEED_FOR_TIME(g_game.player, 10000, 10000); }
static void ranks_horse(int arg)
{
    (void)arg;
    if (horse_now()) {
        ranks(g_game.horse, 2);
        for (int i = 4; i < 7; i++) /* handling, speed, acceleration */
            SET_ATTRIBUTE_BASE_RANK(g_game.horse, i, 9);
        menu_say("Your horse is as good as horses get");
    }
}
static int g_mare;
static const char *const GENDER_NAMES[] = {"Stallion", "Mare"};
static void set_mare(int arg)
{
    (void)arg;
    if (horse_now())
        _SET_CHAR_EXPRESSION(g_game.horse, 0xa28b, (float)g_mare), redress(g_game.horse);
}
static void wear_tack(int at)
{
    if (!horse_now())
        return;
    _APPLY_SHOP_ITEM_TO_PED(g_game.horse, ITEMS[at].hash, 0, 0, 0), _APPLY_SHOP_ITEM_TO_PED(g_game.horse, ITEMS[at].hash, 0, 1, 0);
    redress(g_game.horse);
}
static void bare_horse(int arg)
{
    static const char *const ALL[] = {"horse_saddles", "horse_blankets", "horse_bedrolls", "horse_saddlebags", "saddle_horns", "saddle_stirrups",
                                      "saddle_lanterns", "horse_bridles", "horse_shoes", "horse_holsters"};
    (void)arg;
    if (!horse_now())
        return;
    for (int i = 0; i < COUNT(ALL); i++)
        REMOVE_TAG_FROM_META_PED(g_game.horse, hash_of(ALL[i]), 0);
    redress(g_game.horse);
}
static void cargo(int arg) { (void)arg, LAUNCH_UIAPP_BY_HASH(0xffc21415); }

static int g_speed;
static const char *const SPEED_NAMES[] = {"Off", "mph", "km/h"};
static void draw_speed(void)
{
    if (!g_speed || (!g_game.riding && !g_game.driving))
        return;
    char s[24];
    const float v = GET_ENTITY_SPEED(mover()) * (g_speed == 1 ? 2.23694f : 3.6f);
    put(put_int(s, s + sizeof(s), (int)(v + 0.5f)), s + sizeof(s), g_speed == 1 ? " mph" : " km/h");
    g_panel.x = g_panel.y = 0, g_panel.size = 1;
    ink(D_GENERIC, "help_text_1a", 860, 962, 200, 58, INK);
    words(s, 860, 1060, 991, 28, PAPER_HEX, CENTRE | TITLE);
}

/* the frame rate, and where the player is, in the corner the menu isn't in */
static int g_readout;
static const char *const READOUT_NAMES[] = {"Off", "Frame rate", "Frame rate and place"};
static void draw_readout(void)
{
    static int frames, rate;
    static uint64_t since;
    char s[80], *to = s;
    const char *const end = s + sizeof(s);
    if (!g_readout)
        return;
    frames++;
    if (g_game.now - since >= 500000)
        rate = since ? (int)((uint64_t)frames * 10000000 / (g_game.now - since) + 5) / 10 : 0, frames = 0, since = g_game.now;
    to = put_int(to, end, rate), to = put(to, end, " fps");
    if (g_readout > 1) {
        const vec3 at = g_game.at;
        to = put(to, end, "    "), to = put_int(to, end, (int)at.x), to = put(to, end, ", "), to = put_int(to, end, (int)at.y), to = put(to, end, ", ");
        to = put_int(to, end, (int)at.z), to = put(to, end, "    "), to = put_int(to, end, (int)_GET_TEMPERATURE_AT_COORDS(at.x, at.y, at.z)), put(to, end, " \302\260C");
    }
    g_panel.x = g_look.left ? 1920 - 40 - 460 : 40, g_panel.y = 24, g_panel.size = 1;
    words(s, 0, 460, 16, 22, rate >= 55 || !rate ? "9FD08A" : PAPER_HEX, g_look.left ? RIGHT : LEFT);
}

static const row horse_rows[] = {
    {.kind = ROW_PAGE, .name = "Bring a new horse", .to = &groups_page, .arg = C_HORSES, .icon = PIC(HORSES, "cmpndm_arabian")},
    {.kind = ROW_PAGE, .name = "Saddles, manes and tails", .to = &groups_page, .arg = C_TACK, .icon = PIC(ITEMS, "generic_horse_equip_saddle")},
    {.kind = ROW_DO, .name = "Fill health and cores", .run = fill_horse, .help = "Of the horse you rode last", .fn = F_SET_ENTITY_HEALTH,
     .icon = PIC(ITEMS, "consumable_medicine")},
    {.kind = ROW_DO, .name = "Wash", .run = wash_horse, .fn = F_CLEAR_PED_ENV_DIRT, .icon = PIC(ITEMS, "kit_horse_brush")},
    HEAD("Staying alive"),
    RIDING(SWITCH)
    DO("Golden cores", gold_horse, 0, ENABLE_ATTRIBUTE_OVERPOWER, "Fortified, until they run out"),
    DO("Bring it back to life", revive_horse, 0, RESURRECT_PED, 0),
    HEAD("Riding"),
    CHOICE("Speed", g_horse_run, RUN_NAMES, APPLY_FORCE_TO_ENTITY, "While you hold Cross"),
    CHOICE("Jumping", g_horse_jump, JUMP_NAMES, SET_ENTITY_VELOCITY, 0),
    CHOICE("Speedometer", g_speed, SPEED_NAMES, GET_ENTITY_SPEED, "On wagons and trains too"),
    DO("Get on", get_on, 0, SET_PED_ONTO_MOUNT, "Wherever it is"),
    DO("Bring it here", bring_horse, 0, SET_ENTITY_COORDS_NO_OFFSET, 0),
    DO("Burst of speed", sprint_horse, 0, BOOST_PLAYER_HORSE_SPEED_FOR_TIME, "Ten seconds"),
    DO("Fall over", fall_horse, 0, SET_PED_TO_RAGDOLL, 0),
    HEAD("Make it yours"),
    DO("Keep this horse", own_horse, 0, _SET_PED_AS_SADDLE_HORSE_FOR_PLAYER, "Any horse you ride becomes your own. " SAVED),
    DO("Highest bonding", bond, 0, _SET_MOUNT_BONDING_LEVEL, SAVED),
    DO("Best speed, handling and cores", ranks_horse, 0, SET_ATTRIBUTE_BASE_RANK, SAVED),
    {.kind = ROW_CHOICE, .name = "Stallion or mare", .value = &g_mare, .high = 1, .names = GENDER_NAMES, .run = set_mare, .fn = F__SET_CHAR_EXPRESSION, NOW},
    CHOICE("Size", g_horse_size, SIZE_NAMES, _SET_PED_SCALE, 0),
    DO("Take the tack off", bare_horse, 0, REMOVE_TAG_FROM_META_PED, 0),
    DO("Look into the saddlebags", cargo, 0, LAUNCH_UIAPP_BY_HASH, 0),
};
PAGE(horse, "Horse");

/* ---- wagons, boats and trains ---- */

static void flip(int arg)
{
    const int v = wagon_now();
    (void)arg;
    if (v)
        SET_ENTITY_ROTATION(v, 0, 0, GET_ENTITY_HEADING(v), 2, 1), SET_VEHICLE_ON_GROUND_PROPERLY(v, 0);
}
static void repair(int arg)
{
    (void)arg;
    if (wagon_now())
        SET_VEHICLE_FIXED(g_game.wagon), menu_say("As good as new");
}
static void get_in(int arg)
{
    (void)arg;
    if (wagon_now())
        SET_PED_INTO_VEHICLE(g_game.ped, g_game.wagon, -1);
}
static void bring_wagon(int arg)
{
    (void)arg;
    if (wagon_now())
        put_at(g_game.wagon, in_view(6)), SET_VEHICLE_ON_GROUND_PROPERLY(g_game.wagon, 0);
}
static void fall_team(int arg)
{
    int horses[8];
    (void)arg;
    if (wagon_now())
        for (int i = team(horses); i-- > 0;)
            fall(horses[i]);
}
static void halt(int arg)
{
    (void)arg;
    if (wagon_now())
        BRING_VEHICLE_TO_HALT(g_game.wagon, 5, -1, 0);
}
static void drop_wagon(int arg)
{
    (void)arg;
    if (wagon_now())
        remove_entity(g_game.wagon);
}
static int g_livery;
static void paint(int arg)
{
    (void)arg;
    if (wagon_now())
        _SET_VEHICLE_TINT(g_game.wagon, g_livery);
}
static int marker(vec3 *to)
{
    if (!IS_WAYPOINT_ACTIVE()) {
        menu_say("Set a marker on the map first");
        return 0;
    }
    *to = _GET_WAYPOINT_COORDS();
    return 1;
}
static void drive(int arg)
{
    vec3 to;
    (void)arg;
    if (!g_game.driving)
        menu_say("Take the reins first");
    else if (marker(&to))
        TASK_VEHICLE_DRIVE_TO_COORD(g_game.ped, g_game.wagon, to.x, to.y, to.z, 10, 0, GET_ENTITY_MODEL(g_game.wagon), 0xc00a7, 5, 1),
            menu_say("Sit back: move the left stick to take over");
}

static int g_train_way = 1, g_train_alone;
static void make_train(int i)
{
    const int t = _CREATE_MISSION_TRAIN(TRAINS[i], g_game.at.x, g_game.at.y, g_game.at.z, g_train_way, g_train_alone, 1, g_train_alone);
    if (!t) {
        menu_say("No rails near here");
        return;
    }
    brought(t, TRAIN, "Train");
    if (!g_train_alone)
        SET_TRAIN_SPEED(t, 0), SET_TRAIN_CRUISE_SPEED(t, 0), SET_PED_INTO_VEHICLE(g_game.ped, t, -1);
}
static void bring_train(int i) { wait_for(WAIT_TRAIN, TRAINS[i], 0, make_train, i); }
static void no_trains(int arg) { (void)arg, DELETE_ALL_TRAINS(); }
static int trains_size(int arg) { return (void)arg, COUNT(TRAINS); }
static void trains_fill(int arg, int i, row *r)
{
    char *s = scrap();
    (void)arg;
    put_int(put(s, SCRAP_END(s), "Train "), SCRAP_END(s), i + 1);
    r->name = s, r->run = bring_train, r->arg = i, r->fn = F__CREATE_MISSION_TRAIN, r->passing = 1;
    if (g_menu.walking)
        return;
    s = scrap(), put(put_int(s, SCRAP_END(s), _GET_NUM_CARS_FROM_TRAIN_CONFIG(TRAINS[i])), SCRAP_END(s), " cars"), r->extra = s;
}
static const page trains_page = {.size = trains_size, .fill = trains_fill};

static const row wagon_rows[] = {
    {.kind = ROW_PAGE, .name = "Bring a wagon or a boat", .to = &groups_page, .arg = C_VEHICLES, .icon = PIC(ITEMS, "kit_upgrade_camp_wagon")},
    {.kind = ROW_PAGE, .name = "Bring a train", .to = &trains_page, .help = "Stand near the rails", .icon = PIC(BLIPS, "blip_ambient_train")},
    HEAD("The one you drove last"),
    DRIVING(SWITCH)
    CHOICE("Speed", g_boost, RUN_NAMES, SET_VEHICLE_FORWARD_SPEED, "While you hold Cross. Trains too"),
    DO("Get in", get_in, 0, SET_PED_INTO_VEHICLE, "Wherever it is"),
    DO("Bring it here", bring_wagon, 0, SET_ENTITY_COORDS_NO_OFFSET, 0),
    DO("Repair", repair, 0, SET_VEHICLE_FIXED, 0),
    DO("Turn it upright", flip, 0, SET_ENTITY_ROTATION, 0),
    DO("Stop at once", halt, 0, BRING_VEHICLE_TO_HALT, 0),
    DO("Drive to the map marker by itself", drive, 0, TASK_VEHICLE_DRIVE_TO_COORD, 0),
    {.kind = ROW_NUMBER, .name = "Paint", .value = &g_livery, .high = 60, .step = 1, .run = paint, .fn = F__SET_VEHICLE_TINT, NOW},
    DO("Its horses fall over", fall_team, 0, _GET_PED_IN_DRAFT_HARNESS, 0),
    DO("Make it vanish", drop_wagon, 0, DELETE_ENTITY, 0),
    HEAD("Trains"),
    {.kind = ROW_SWITCH, .name = "New trains drive by themselves", .value = &g_train_alone, .help = "Off: you're in the driver's seat"},
    {.kind = ROW_SWITCH, .name = "New trains face the other way", .value = &g_train_way},
    DO("Clear the rails", no_trains, 0, DELETE_ALL_TRAINS, "Every train on the map"),
};
PAGE(wagon, "Wagons, boats and trains");

/* ---- the satchel ---- */

static int g_items = 5, g_take;
static const char *const TAKE_NAMES[] = {"Give", "Take away"};
static void item_row(int at, row *r)
{
    const char *word = GET_STRING_FROM_HASH_KEY(ITEMS[at].hash);
    int n = 0;
    while (word && word[n] && n < 4)
        n++;
    if (n > 2 && !(word[0] == 'N' && word[1] == 'U' && word[2] == 'L' && word[3] == 'L')) {
        char *own = scrap(); /* the game writes its next word over this one */
        put(own, SCRAP_END(own), word), r->shown = own;
    }
    const int have_ = carried(ITEMS[at].hash);
    if (have_)
        r->extra = amount(have_);
}
static void give_item(int at)
{
    if (g_take) {
        const int have_ = carried(ITEMS[at].hash);
        if (have_)
            _INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID(satchel(), ITEMS[at].hash, have_ < g_items ? have_ : g_items, (uint32_t)REASON_REMOVE);
        menu_say(have_ ? "Taken out of your satchel" : "You don't carry that");
        return;
    }
    menu_say(satchel_add(ITEMS[at].hash, g_items) ? "In your satchel" : "The satchel can't take more of that");
}
/* only what is in the satchel now */
static int bag_size(int arg)
{
    static uint64_t next;
    static int n;
    if (g_menu.walking)
        return 0;
    if (g_game.now >= next) { /* looking through all of it takes the game a moment */
        next = g_game.now + 500000, n = 0;
        for (int i = L_ITEMS[0].first; within(LIST(L_ITEMS), i) && n < COUNT(g_bag); i++)
            if (carried(ITEMS[i].hash) > 0)
                g_bag[n++] = (uint16_t)i;
    }
    return (void)arg, n;
}
static void bag_fill(int arg, int i, row *r)
{
    const int at = g_bag[i];
    (void)arg;
    r->name = text_at(ITEMS[at].name), r->run = give_item, r->arg = at, r->fn = F__INVENTORY_ADD_ITEM_WITH_GUID, r->help = SAVED;
    r->icon = r->card = picture_of(ITEMS[at].more), r->passing = 1;
    item_row(at, r);
}
static const page bag_page = {.size = bag_size, .fill = bag_fill, .empty = "Your satchel is empty"};
static void fill_group(int g)
{
    int n = 0;
    for (int i = 0; i < L_ITEMS[g].count; i++)
        n += satchel_add(ITEMS[L_ITEMS[g].first + i].hash, 10) > 0;
    menu_say(n ? "Your satchel is full of it" : "The satchel can't take more of that");
}
static const row satchel_rows[] = {
    {.kind = ROW_PAGE, .name = "Give something", .to = &groups_page, .arg = C_ITEMS, .icon = PIC(ITEMS, "clothing_satchel_001")},
    {.kind = ROW_PAGE, .name = "What you carry", .to = &bag_page, .icon = PIC(ITEMS, "folder_books")},
    {.kind = ROW_CHOICE, .name = "Cross will", .value = &g_take, .high = 1, .names = TAKE_NAMES, .help = "In both of the lists above", NOW},
    NUMBER("How many at a time", g_items, 1, 99, 1, _INVENTORY_ADD_ITEM_WITH_GUID, 0),
    SUPPLIES(SWITCH)
    HEAD("Fill up on"),
    DO("Food and drink", fill_group, 0, _INVENTORY_ADD_ITEM_WITH_GUID, SAVED),
    DO("Tonics and medicine", fill_group, 1, _INVENTORY_ADD_ITEM_WITH_GUID, SAVED),
    DO("Herbs and spices", fill_group, 2, _INVENTORY_ADD_ITEM_WITH_GUID, SAVED),
    DO("Tobacco", fill_group, 3, _INVENTORY_ADD_ITEM_WITH_GUID, SAVED),
    DO("Valuables to sell", fill_group, 4, _INVENTORY_ADD_ITEM_WITH_GUID, SAVED),
    DO("Fishing tackle", fill_group, 11, _INVENTORY_ADD_ITEM_WITH_GUID, SAVED),
};
PAGE(satchel, "Satchel");

/* ---- money, law and honor ---- */

static int g_cash = 1;
static const int CENTS[] = {1000, 10000, 50000, 100000, 1000000}; /* the game counts in cents */
static const char *const CENTS_NAMES[] = {"$10", "$100", "$500", "$1000", "$10,000"};
static void money(int way)
{
    if (way > 0)
        _MONEY_INCREMENT_CASH_BALANCE(CENTS[g_cash], REASON_ADD);
    else
        _MONEY_DECREMENT_CASH_BALANCE(CENTS[g_cash]);
    menu_say(way > 0 ? "Money added" : "Money taken");
}
static void pay_off(int arg)
{
    (void)arg;
    SET_BOUNTY(g_game.player, 0), CLEAR_WANTED_SCORE(g_game.player), SET_WANTED_SCORE(g_game.player, 0);
    CLEAR_PLAYER_PAST_CRIMES(g_game.player), _SET_BOUNTY_HUNTER_PURSUIT_CLEARED();
    menu_say("The law has nothing on you");
}
static void raise_bounty(int arg) { (void)arg, SET_BOUNTY(g_game.player, GET_BOUNTY(g_game.player) + CENTS[g_cash]), menu_say("There's a price on your head"); }
static void call_law(int arg) { (void)arg, _FORCE_LAW_ON_LOCAL_PLAYER_IMMEDIATELY(); }
static void honor(int part) { honor_set(honor_most() * part / 100); }
static const row money_rows[] = {
    {.kind = ROW_CHOICE, .name = "Amount", .value = &g_cash, .high = COUNT(CENTS) - 1, .names = CENTS_NAMES, .fn = F__MONEY_INCREMENT_CASH_BALANCE,
     .icon = PIC(ITEMS, "money_moneystack")},
    DO("Add it", money, 1, _MONEY_INCREMENT_CASH_BALANCE, SAVED),
    DO("Take it away", money, -1, _MONEY_DECREMENT_CASH_BALANCE, SAVED),
    HEAD("Law"),
    LAWLESS(SWITCH)
    {.kind = ROW_DO, .name = "Clear bounty and crimes", .run = pay_off, .help = SAVED, .fn = F_CLEAR_WANTED_SCORE, .icon = PIC(ITEMS, "provision_deputy_star")},
    {.kind = ROW_DO, .name = "Raise the bounty", .run = raise_bounty, .help = "By the amount above. " SAVED, .fn = F_SET_BOUNTY,
     .icon = PIC(ITEMS, "document_bounty_poster")},
    DO("Send the law after me", call_law, 0, _FORCE_LAW_ON_LOCAL_PLAYER_IMMEDIATELY, 0),
    HEAD("Honor"),
    DO("Highest honor", honor, 100, STAT_ID_SET_INT, SAVED),
    DO("Good", honor, 50, STAT_ID_SET_INT, SAVED),
    DO("In the middle", honor, 0, STAT_ID_SET_INT, SAVED),
    DO("Bad", honor, -50, STAT_ID_SET_INT, SAVED),
    DO("Lowest honor", honor, -100, STAT_ID_SET_INT, SAVED),
    FAME(SWITCH)
};
PAGE(money, "Money, law and honor");

/* ---- travel ---- */

static struct {
    int x, y, z;
} g_place[12];
static int g_places;
static void save_places(void);

static void to_marker(int arg)
{
    vec3 to;
    (void)arg;
    if (marker(&to))
        go_to_ground(to.x, to.y);
}
static void steps_ahead(int arg) { (void)arg, go_to(GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(mover(), 0, 4, 0)); }
static void keep_place(int arg)
{
    (void)arg;
    if (g_places == COUNT(g_place)) {
        menu_say("Twelve places are kept already: forget one first");
        return;
    }
    g_place[g_places].x = (int)g_game.at.x, g_place[g_places].y = (int)g_game.at.y, g_place[g_places++].z = (int)g_game.at.z;
    save_places(), menu_say("Kept, also for the next time you play");
}
static void to_place(int i) { go_to((vec3){(float)g_place[i].x, (float)g_place[i].y, (float)g_place[i].z}); }
static void forget_place(int i)
{
    for (g_places--; i < g_places; i++)
        g_place[i] = g_place[i + 1];
    save_places();
}
static const char *place_name(int i)
{
    int best = 0;
    float near = 1e9f;
    char *s = scrap();
    for (int k = 0; k < COUNT(SPOTS); k++) {
        const float d = apart((vec3){(float)g_place[i].x, (float)g_place[i].y, 0}, (vec3){SPOTS[k].x, SPOTS[k].y, 0});
        if (d < near)
            near = d, best = k;
    }
    char *to = put(put(s, SCRAP_END(s), near < 80 ? "" : "Near "), SCRAP_END(s), text_at(SPOTS[best].name));
    if (near >= 80)
        put(put_int(put(to, SCRAP_END(s), ", "), SCRAP_END(s), (int)(near / 10) * 10), SCRAP_END(s), " m");
    return s;
}
static int places_size(int arg) { return (void)arg, g_menu.walking ? 0 : g_places; }
static void places_fill(int forget, int i, row *r)
{
    r->name = place_name(i), r->run = forget ? forget_place : to_place, r->arg = i, r->passing = 1, r->fn = F_SET_ENTITY_COORDS_NO_OFFSET;
}
static const page places_page = {.size = places_size, .fill = places_fill, .empty = "Keep a place first, one page back"};

static void to_spot(int i) { go_to((vec3){SPOTS[i].x, SPOTS[i].y, SPOTS[i].z}); }
static int spots_size(int g) { return L_PLACES[g].count; }
static void spots_fill(int g, int i, row *r)
{
    const spot *s = &SPOTS[L_PLACES[g].first + i];
    r->name = text_at(s->name), r->run = to_spot, r->arg = L_PLACES[g].first + i, r->fn = F_SET_ENTITY_COORDS_NO_OFFSET;
    if (g_menu.walking)
        return;
    char *t = scrap();
    const int far = (int)apart(g_game.at, (vec3){s->x, s->y, s->z});
    put(far < 1000 ? put_int(t, SCRAP_END(t), far / 10 * 10) : put_point(t, SCRAP_END(t), far / 100, 1), SCRAP_END(t), far < 1000 ? " m" : " km");
    r->extra = t;
}
static const page spots_page = {.size = spots_size, .fill = spots_fill};
static int travel_size(int arg) { return (void)arg, 6 + COUNT(L_PLACES); }
static void travel_fill(int arg, int i, row *r)
{
    static const row FIRST[] = {
        {.kind = ROW_DO, .name = "Go to the map marker", .run = to_marker, .help = "Your horse or wagon comes along when you're on it",
         .fn = F__GET_WAYPOINT_COORDS, .icon = PIC(BLIPS, "blip_code_waypoint")},
        {.kind = ROW_DO, .name = "A few steps ahead", .run = steps_ahead, .help = "Through a door or a wall", .fn = F_SET_ENTITY_COORDS_NO_OFFSET,
         .icon = PIC(OVERHEAD, "overhead_vip")},
        {.kind = ROW_DO, .name = "Keep this place", .run = keep_place, .fn = F_GET_ENTITY_COORDS, .icon = PIC(BLIPS, "blip_radius_search")},
        {.kind = ROW_PAGE, .name = "My places", .to = &places_page, .icon = PIC(BLIPS, "blip_proc_home")},
        {.kind = ROW_PAGE, .name = "Forget a place", .to = &places_page, .arg = 1, .icon = PIC(BLIPS, "blip_camp_tent")},
        HEAD("On the map"),
    };
    (void)arg;
    if (i < COUNT(FIRST)) {
        *r = FIRST[i];
        return;
    }
    r->kind = ROW_PAGE, r->name = text_at(L_PLACES[i - COUNT(FIRST)].name), r->to = &spots_page, r->arg = i - COUNT(FIRST);
    r->icon = (picture){D_ITEMS, "document_map_generic"};
}
static const page travel_page = {.title = "Travel", .size = travel_size, .fill = travel_fill};

/* ---- bringing things into the world ---- */

static int g_as, g_still, g_tough, g_dead, g_dressed, g_as_size, g_ride = 1;
static const char *const AS_NAMES[] = {"On their own", "My friends", "My enemies"};

/* where the arrow on the map comes from: the game's own styles for a friend and an enemy */
static void befriend(int ped)
{
    const int mine = GET_PLAYER_GROUP(g_game.player);
    SET_PED_COMBAT_ABILITY(ped, 2), SET_PED_COMBAT_MOVEMENT(ped, 2), SET_PED_ACCURACY(ped, 100);
    SET_PED_COMBAT_ATTRIBUTES(ped, 17, 0), SET_PED_COMBAT_ATTRIBUTES(ped, 113, 1), SET_PED_COMBAT_ATTRIBUTES(ped, 46, 1), SET_PED_COMBAT_ATTRIBUTES(ped, 58, 1);
    SET_PED_FIRING_PATTERN(ped, 0xc6ee6b4c /* full auto */), SET_PED_RELATIONSHIP_GROUP_HASH(ped, 0xb5a1d680 /* REL_COMPANION_GROUP */);
    SET_PED_AS_GROUP_LEADER(g_game.ped, mine, 1), SET_GROUP_SEPARATION_RANGE(mine, 400), SET_PED_CONFIG_FLAG(ped, 279, 1);
    SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(ped, mine, 1), SET_PED_AS_GROUP_MEMBER(ped, mine);
    BLIP_ADD_FOR_ENTITY(0x19365607, ped);
}
static void rile(int ped)
{
    REMOVE_PED_FROM_GROUP(ped);
    SET_PED_COMBAT_ATTRIBUTES(ped, 17, 0), SET_PED_COMBAT_ATTRIBUTES(ped, 5, 1), SET_PED_COMBAT_ATTRIBUTES(ped, 46, 1);
    SET_PED_COMBAT_ABILITY(ped, 1), SET_PED_COMBAT_MOVEMENT(ped, 2), SET_PED_FIRING_PATTERN(ped, 0xc6ee6b4c);
    SET_PED_RELATIONSHIP_GROUP_HASH(ped, 0x4bad542c /* REL_PLAYER_ENEMY */);
    TASK_COMBAT_PED(ped, g_game.ped, 0, 16), SET_PED_KEEP_TASK(ped, 1);
    BLIP_ADD_FOR_ENTITY(0x318c617c, ped);
}
static void arm(int ped) { GIVE_DELAYED_WEAPON_TO_PED(ped, 0xf5175ba1 /* a carbine repeater */, 400, 1, REASON_ADD); }

static void make(int at)
{
    const uint32_t model = ITEMS[at].hash;
    const int horse = within(LIST(L_HORSES), at), person = within(LIST(L_PEOPLE), at);
    const vec3 to = in_view(5);
    const char *name = text_at(ITEMS[at].name);
    int e;
    if (within(LIST(L_VEHICLES), at)) {
        e = CREATE_VEHICLE(model, to.x, to.y, to.z, g_game.heading, 0, 0, 0, 0);
        SET_VEHICLE_ON_GROUND_PROPERLY(e, 0), brought(e, WAGON, name);
        if (g_ride && e)
            SET_PED_INTO_VEHICLE(g_game.ped, e, -1);
    } else if (within(LIST(L_OBJECTS), at)) {
        e = CREATE_OBJECT(model, to.x, to.y, to.z, 0, 0, 1, 0, 0);
        PLACE_OBJECT_ON_GROUND_PROPERLY(e, 0), brought(e, THING, name);
    } else {
        e = CREATE_PED(model, to.x, to.y, to.z, GET_GAMEPLAY_CAM_ROT(2).z + (horse ? 90 : 180), 0, 0, 0, 0);
        if (!e)
            return;
        _SET_RANDOM_OUTFIT_VARIATION(e, 1), brought(e, horse ? HORSE : person ? PERSON : ANIMAL, name);
        if (within(LIST(L_LEGENDS), at))
            _EQUIP_META_PED_OUTFIT_PRESET(e, LEGEND_LOOKS[at - L_LEGENDS[0].first], 0);
        else if (g_dressed && GET_NUM_META_PED_OUTFITS(e) > 0)
            _EQUIP_META_PED_OUTFIT_PRESET(e, pick(GET_NUM_META_PED_OUTFITS(e)), 0);
        if (horse) {
            SET_PED_CONFIG_FLAG(e, 6, 1);
            if (g_ride)
                _EQUIP_META_PED_OUTFIT(e, 0x4b96e611 /* a saddle */), SET_PED_ONTO_MOUNT(g_game.ped, e, -1, 1);
        }
        redress(e);
        if (g_as_size)
            _SET_PED_SCALE(e, SIZE[g_as_size]);
        if (!horse && g_as && person)
            arm(e);
        if (!horse && g_as)
            (g_as == 1 ? befriend : rile)(e);
        if (g_dead)
            SET_ENTITY_HEALTH(e, 0, 0);
    }
    if (!e)
        return;
    if (g_still)
        FREEZE_ENTITY_POSITION(e, 1);
    if (g_tough)
        SET_ENTITY_INVINCIBLE(e, 1);
}
static void bring(int at) { wait_for(WAIT_MODEL, ITEMS[at].hash, 0, make, at); }
static void bring_any(int list)
{
    const group *g = &LISTS[list].groups[pick(LISTS[list].count)];
    bring(g->first + pick(g->count));
}

/* ---- telling others what to do ---- */

enum { T_FOLLOW, T_COME, T_STAY, T_FREE, T_ATTACK, T_FIGHT, T_ARM, T_DISARM, T_FLEE, T_HANDS, T_COWER, T_TIE, T_DANCE, T_FALL, T_FIRE, T_UP, T_DOWN, T_TURN, T_HEAL, T_REVIVE, T_KILL,
       T_BLOW, T_STILL, T_GO, T_GIANT, T_TINY, T_USUAL, T_RIDE, T_BRING, T_VISIT, T_GONE };
enum { TO_PERSON = 1 << PERSON, TO_ANIMAL = 1 << ANIMAL | 1 << HORSE, TO_LIVING = TO_PERSON | TO_ANIMAL, TO_WAGON = 1 << WAGON | 1 << TRAIN, TO_THING = 1 << THING | 1 << WAGON, TO_ALL = 63 };
static const struct {
    const char *name;
    int what, whom, fn;
} ORDERS[] = {
    {"Follow and protect me", T_FOLLOW, TO_LIVING, F_SET_PED_AS_GROUP_MEMBER},
    {"Come here", T_COME, TO_LIVING, F_TASK_GO_TO_ENTITY},
    {"Stay there", T_STAY, TO_LIVING, F_TASK_STAND_STILL},
    {"Go your own way", T_FREE, TO_LIVING, F_TASK_WANDER_STANDARD},
    {"Attack what I aim at", T_ATTACK, TO_LIVING, F_TASK_COMBAT_PED},
    {"Fight me", T_FIGHT, TO_LIVING, F_TASK_COMBAT_PED},
    {"Hand out a repeater", T_ARM, TO_PERSON, F_GIVE_DELAYED_WEAPON_TO_PED},
    {"Take their weapons", T_DISARM, TO_PERSON, F_REMOVE_ALL_PED_WEAPONS},
    {"Run away", T_FLEE, TO_LIVING, F_TASK_SMART_FLEE_PED},
    {"Hands up", T_HANDS, TO_PERSON, F_TASK_HANDS_UP},
    {"Cower", T_COWER, TO_PERSON, F_TASK_COWER},
    {"Hogtie", T_TIE, TO_PERSON, F_TASK_KNOCKED_OUT_AND_HOGTIED},
    {"Dance", T_DANCE, TO_PERSON, F_TASK_PLAY_EMOTE_WITH_HASH},
    {"Fall over", T_FALL, TO_LIVING, F_SET_PED_TO_RAGDOLL},
    {"Heal and wash", T_HEAL, TO_LIVING, F_SET_ENTITY_HEALTH},
    {"Bring back to life", T_REVIVE, TO_LIVING, F_RESURRECT_PED},
    {"Kill", T_KILL, TO_LIVING, F_SET_ENTITY_HEALTH},
    {"Blow up", T_BLOW, TO_ALL, F_ADD_OWNED_EXPLOSION},
    {"Set on fire", T_FIRE, TO_LIVING, F_START_ENTITY_FIRE},
    {"Higher", T_UP, TO_THING, F_SET_ENTITY_COORDS_NO_OFFSET},
    {"Lower", T_DOWN, TO_THING, F_SET_ENTITY_COORDS_NO_OFFSET},
    {"Turn it", T_TURN, TO_THING, F_SET_ENTITY_HEADING},
    {"Freeze in place", T_STILL, TO_ALL, F_FREEZE_ENTITY_POSITION},
    {"Let go", T_GO, TO_ALL, F_FREEZE_ENTITY_POSITION},
    {"Make giant", T_GIANT, TO_LIVING, F__SET_PED_SCALE},
    {"Make tiny", T_TINY, TO_LIVING, F__SET_PED_SCALE},
    {"Usual size", T_USUAL, TO_LIVING, F__SET_PED_SCALE},
    {"Get on or in", T_RIDE, 1 << HORSE | TO_WAGON, F_SET_PED_ONTO_MOUNT},
    {"Bring to me", T_BRING, TO_ALL, F_SET_ENTITY_COORDS_NO_OFFSET},
    {"Take me there", T_VISIT, TO_ALL, F_SET_ENTITY_COORDS_NO_OFFSET},
    {"Make vanish", T_GONE, TO_ALL, F_DELETE_ENTITY},
};
static int g_target; /* what was aimed at when the menu opened */

static void tell_one(int e, int what)
{
    if (!DOES_ENTITY_EXIST(e))
        return;
    const vec3 at = place_of(e);
    const int dances = COUNT(L_EMOTES) - 1;
    switch (what) {
    case T_FOLLOW: befriend(e); break;
    case T_COME: CLEAR_PED_TASKS(e, 1, 1), TASK_GO_TO_ENTITY(e, g_game.ped, -1, 2.5f, 100, 1, 0); break;
    case T_STAY: CLEAR_PED_TASKS(e, 1, 1), TASK_STAND_STILL(e, -1); break;
    case T_FREE: REMOVE_PED_FROM_GROUP(e), CLEAR_PED_TASKS(e, 1, 1), TASK_WANDER_STANDARD(e, 10, 10); break;
    case T_ATTACK:
        if (g_target && g_target != e && IS_ENTITY_A_PED(g_target))
            CLEAR_PED_TASKS(e, 1, 1), TASK_COMBAT_PED(e, g_target, 0, 16), SET_PED_KEEP_TASK(e, 1);
        break;
    case T_FIGHT: rile(e); break;
    case T_ARM: arm(e); break;
    case T_DISARM: REMOVE_ALL_PED_WEAPONS(e, 1, 1); break;
    case T_FLEE: REMOVE_PED_FROM_GROUP(e), TASK_SMART_FLEE_PED(e, g_game.ped, 200, -1, 0, 3, 0); break;
    case T_HANDS: TASK_HANDS_UP(e, 20000, g_game.ped, -1, 0); break;
    case T_COWER: TASK_COWER(e, 20000, g_game.ped, 0); break;
    case T_TIE: TASK_KNOCKED_OUT_AND_HOGTIED(e, 0, 0); break;
    case T_DANCE:
        TASK_PLAY_EMOTE_WITH_HASH(e, dances, 2, ITEMS[L_EMOTES[dances].first + pick(L_EMOTES[dances].count)].hash, 1, 1, 1, 1, 1);
        break;
    case T_FALL: fall(e); break;
    case T_HEAL: heal(e), wash(e); break;
    case T_REVIVE: revive(e); break;
    case T_KILL: SET_ENTITY_INVINCIBLE(e, 0), SET_ENTITY_HEALTH(e, 0, g_game.ped); break;
    case T_BLOW: explode_at(at, 22); break;
    case T_FIRE: START_ENTITY_FIRE(e, 1, 0, 0); break;
    case T_UP: case T_DOWN: put_at(e, add(at, (vec3){0, 0, what == T_UP ? 0.25f : -0.25f}, 1)); break;
    case T_TURN: SET_ENTITY_HEADING(e, GET_ENTITY_HEADING(e) + 15); break;
    case T_STILL: case T_GO: FREEZE_ENTITY_POSITION(e, what == T_STILL); break;
    case T_GIANT: case T_TINY: case T_USUAL: _SET_PED_SCALE(e, what == T_GIANT ? 2.5f : what == T_TINY ? 0.3f : 1); break;
    case T_RIDE:
        if (IS_ENTITY_A_VEHICLE(e))
            SET_PED_INTO_VEHICLE(g_game.ped, e, -1);
        else
            SET_PED_ONTO_MOUNT(g_game.ped, e, -1, 1);
        break;
    case T_BRING: put_at(e, in_view(4)); break;
    case T_VISIT: go_to(add(at, (vec3){1.5f, 1.5f, 0.5f}, 1)); break;
    case T_GONE: remove_entity(e); break;
    }
}

static int g_whom, g_far = 25;
static const char *const WHOM_NAMES[] = {"Who I aimed at", "The nearest", "Everyone near", "All I brought"};
static int kind_of(int e)
{
    return !IS_ENTITY_A_PED(e) ? THING : IS_PED_HUMAN(e) ? PERSON : _IS_THIS_MODEL_A_HORSE(GET_ENTITY_MODEL(e)) ? HORSE : ANIMAL;
}
static void tell_them(int i)
{
    int all[64], n = 0;
    if (g_whom == 0 && g_target && DOES_ENTITY_EXIST(g_target))
        all[n++] = g_target;
    else if (g_whom == 3)
        for (; n < g_brought_count; n++)
            all[n] = g_brought[n].entity;
    else if (g_whom)
        n = around(NEAR_PEDS, (float)g_far, all, COUNT(all));
    if (g_whom == 1 && n) { /* only the nearest */
        for (int k = 1; k < n; k++)
            if (apart(place_of(all[k]), g_game.at) < apart(place_of(all[0]), g_game.at))
                all[0] = all[k];
        n = 1;
    }
    int told = 0;
    for (int k = 0; k < n; k++)
        if (ORDERS[i].whom >> (g_whom == 3 ? g_brought[k].kind : kind_of(all[k])) & 1)
            tell_one(all[k], ORDERS[i].what), told++;
    if (!told)
        menu_say(g_whom ? "Nobody there" : "Aim at someone, then open the menu");
}
static int orders_size(int arg) { return (void)arg, 3 + COUNT(ORDERS); }
static void orders_fill(int arg, int i, row *r)
{
    static const row FIRST[] = {
        {.kind = ROW_CHOICE, .name = "Whom", .value = &g_whom, .high = COUNT(WHOM_NAMES) - 1, .names = WHOM_NAMES},
        {.kind = ROW_NUMBER, .name = "How far away", .value = &g_far, .low = 5, .high = 150, .step = 5, .unit = " m", .help = "For everyone near"},
        HEAD("Tell them to"),
    };
    (void)arg;
    if (i < COUNT(FIRST))
        *r = FIRST[i];
    else
        i -= COUNT(FIRST), r->name = ORDERS[i].name, r->run = tell_them, r->arg = i, r->fn = ORDERS[i].fn;
}
static const page orders_page = {.title = "People around you", .size = orders_size, .fill = orders_fill};

/* one of those that were brought: only the orders it understands */
static int order_for(int kind, int i)
{
    for (int k = 0; k < COUNT(ORDERS); k++)
        if (ORDERS[k].whom >> kind & 1 && i-- == 0)
            return k;
    return -1;
}
static int brought_at(int entity)
{
    for (int i = 0; i < g_brought_count; i++)
        if (g_brought[i].entity == entity)
            return i;
    return -1;
}
static int g_one;
static void tell_this(int i) { tell_one(g_one, ORDERS[i].what); }
static int one_size(int entity)
{
    int n = 0;
    const int at = brought_at(entity);
    while (at >= 0 && order_for(g_brought[at].kind, n) >= 0)
        n++;
    return n;
}
static void one_fill(int entity, int i, row *r)
{
    const int k = order_for(g_brought[brought_at(entity)].kind, i);
    g_one = entity, r->name = ORDERS[k].name, r->run = tell_this, r->arg = k, r->fn = ORDERS[k].fn, r->passing = 1;
}
static const page one_page = {.size = one_size, .fill = one_fill, .empty = "It's gone"};
static int list_size(int arg) { return (void)arg, g_menu.walking ? 0 : g_brought_count; }
static void list_fill(int arg, int i, row *r)
{
    const int e = g_brought[i].entity;
    (void)arg;
    r->kind = ROW_PAGE, r->name = g_brought[i].name, r->to = &one_page, r->arg = e, r->passing = 1;
    char *s = scrap();
    if (g_brought[i].kind <= HORSE && IS_ENTITY_DEAD(e))
        put(s, SCRAP_END(s), "Dead");
    else
        put(put_int(s, SCRAP_END(s), (int)apart(place_of(e), g_game.at)), SCRAP_END(s), " m");
    r->extra = s;
}
static const page list_page = {.size = list_size, .fill = list_fill, .empty = "You haven't brought anything yet"};
static void clear_list(int arg)
{
    (void)arg;
    for (int i = 0; i < g_brought_count; i++)
        remove_entity(g_brought[i].entity);
    g_brought_count = 0, menu_say("All gone");
}

static const row spawn_rows[] = {
    {.kind = ROW_PAGE, .name = "People", .to = &groups_page, .arg = C_PEOPLE, .icon = PIC(OVERHEAD, "overhead_vip")},
    {.kind = ROW_PAGE, .name = "Animals", .to = &groups_page, .arg = C_ANIMALS, .icon = PIC(ANIMALS, "animal_bear")},
    {.kind = ROW_PAGE, .name = "Legendary animals", .to = &groups_page, .arg = C_LEGENDS, .icon = PIC(ANIMALS, "animal_legendary_bear")},
    {.kind = ROW_PAGE, .name = "Horses", .to = &groups_page, .arg = C_HORSES, .icon = PIC(HORSES, "cmpndm_arabian")},
    {.kind = ROW_PAGE, .name = "Wagons and boats", .to = &groups_page, .arg = C_VEHICLES, .icon = PIC(BLIPS, "blip_ambient_coach")},
    {.kind = ROW_PAGE, .name = "Trains", .to = &trains_page, .help = "Stand near the rails", .icon = PIC(BLIPS, "blip_ambient_train")},
    {.kind = ROW_PAGE, .name = "Objects", .to = &groups_page, .arg = C_OBJECTS, .icon = PIC(BLIPS, "blip_chest")},
    {.kind = ROW_PAGE, .name = "What I brought", .to = &list_page, .help = "Give orders to each, or make it vanish", .icon = PIC(ITEMS, "folder_books")},
    DO("Make all of it vanish", clear_list, 0, DELETE_ENTITY, 0),
    HEAD("Surprise me"),
    DO("Anyone", bring_any, C_PEOPLE, CREATE_PED, 0),
    DO("Any animal", bring_any, C_ANIMALS, CREATE_PED, 0),
    HEAD("How they arrive"),
    CHOICE("People and animals", g_as, AS_NAMES, CREATE_PED, "Friends follow and protect you; people are armed"),
    CHOICE("Size", g_as_size, SIZE_NAMES, _SET_PED_SCALE, 0),
    {.kind = ROW_SWITCH, .name = "Put me in the saddle", .value = &g_ride, .help = "Wagons and boats too", .fn = F_SET_PED_ONTO_MOUNT},
    {.kind = ROW_SWITCH, .name = "Any clothes", .value = &g_dressed, .fn = F__EQUIP_META_PED_OUTFIT_PRESET},
    {.kind = ROW_SWITCH, .name = "Frozen in place", .value = &g_still, .fn = F_FREEZE_ENTITY_POSITION},
    {.kind = ROW_SWITCH, .name = "Can't be hurt", .value = &g_tough, .fn = F_SET_ENTITY_INVINCIBLE},
    {.kind = ROW_SWITCH, .name = "Dead", .value = &g_dead, .fn = F_SET_ENTITY_HEALTH},
};
PAGE(spawn, "Spawner");

/* ---- being someone else ---- */

static int g_whole;
enum { ARTHUR = 0x0d7114c9, JOHN = 0x00b69710 };
static void lend_looks(int one)
{
    CLONE_PED_TO_TARGET(one, g_game.ped), _UPDATE_PED_VARIATION(g_game.ped, 0, 1, 1, 1, 0), remove_entity(one);
}
static void swap_player(int model)
{
    SET_PED_CONFIG_FLAG(g_game.ped, 265, 0), SET_PLAYER_MODEL(g_game.player, (uint32_t)model, 1);
    _SET_RANDOM_OUTFIT_VARIATION(PLAYER_PED_ID(), 1);
}
/* Only the looks: from someone who stands nearby, unseen, until all of their clothes are there. */
static void dress_model(int model)
{
    const vec3 at = GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(g_game.ped, 0, -4, 0);
    const int one = CREATE_PED((uint32_t)model, at.x, at.y, at.z, 0, 0, 0, 0, 0);
    if (!one)
        return;
    SET_ENTITY_VISIBLE(one, 0), SET_ENTITY_COLLISION(one, 0, 0), FREEZE_ENTITY_POSITION(one, 1), SET_ENTITY_INVINCIBLE(one, 1);
    SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(one, 1), _SET_RANDOM_OUTFIT_VARIATION(one, 1);
    wait_next(WAIT_DRESSED, (uint32_t)one, lend_looks, one);
}
/* A mission takes another player for a dead one. */
static void be_model(uint32_t model, int whole)
{
    if (whole && GET_MISSION_FLAG())
        menu_say("Not during a mission");
    else
        wait_for(WAIT_MODEL, model, 0, whole ? swap_player : dress_model, (int)model);
}
static void be(int at) { be_model(ITEMS[at].hash, g_whole); }
static void be_self(int who)
{
    const uint32_t model = who == -1 ? ARTHUR : JOHN, mine = GET_ENTITY_MODEL(g_game.ped);
    be_model(model, g_whole ? mine != model : mine != ARTHUR && mine != JOHN);
}
static void twin(int arg)
{
    (void)arg;
    const int one = CLONE_PED(g_game.ped, 0, 0, 1);
    if (one)
        put_at(one, in_view(2)), brought(one, PERSON, "My twin");
}
static const row other_rows[] = {
    {.kind = ROW_PAGE, .name = "People", .to = &groups_page, .arg = C_BE_PERSON, .icon = PIC(OVERHEAD, "overhead_vip")},
    {.kind = ROW_PAGE, .name = "Animals", .to = &groups_page, .arg = C_BE_ANIMAL, .icon = PIC(ANIMALS, "animal_wolf_gray"), .help = "Turn on the whole body first"},
    DO("Back to Arthur", be_self, -1, SET_PLAYER_MODEL, 0),
    DO("Back to John", be_self, -2, SET_PLAYER_MODEL, 0),
    {.kind = ROW_SWITCH, .name = "The whole body", .value = &g_whole, .fn = F_SET_PLAYER_MODEL,
     .help = "Off: only the looks. On: you lose your weapons, so keep a save from before"},
    DO("Bring my twin", twin, 0, CLONE_PED, 0),
};
PAGE(other, "Be someone else");

/* ---- moves and voice ---- */

static int g_performer;
static const char *const PERFORMER_NAMES[] = {"Me", "Who I aimed at"};
static int performer(void) { return g_performer && g_target && IS_ENTITY_A_PED(g_target) ? g_target : g_game.ped; }
static void do_emote(int at)
{
    int type = 0;
    while (type + 1 < COUNT(L_EMOTES) && at >= L_EMOTES[type + 1].first)
        type++;
    TASK_PLAY_EMOTE_WITH_HASH(performer(), type, 2, ITEMS[at].hash, 1, 1, 1, 1, 1);
}
static void do_scene(int at)
{
    CLEAR_PED_TASKS(performer(), 1, 1), TASK_START_SCENARIO_IN_PLACE_HASH(performer(), ITEMS[at].hash, -1, 1, 0, -1, 0);
}
static void walk_like(int at)
{
    _SET_PED_DESIRED_LOCO_FOR_MODEL(performer(), "DEFAULT"), _SET_PED_DESIRED_LOCO_MOTION_TYPE(performer(), text_at(ITEMS[at].more));
}
static void feel_like(int at) { SET_FACIAL_IDLE_ANIM_OVERRIDE(performer(), text_at(ITEMS[at].more), 0); }
static int g_loud;
static const char *const LOUD_NAMES[] = {"Normal", "Shouted", "Everywhere"};
static void say_line(int at)
{
    static const char *const HOW[] = {"speech_params_force_normal", "speech_params_force_shouted", "speech_params_force_frontend"};
    const slot line_[8] = {arg_p(text_at(ITEMS[at].more)), {0}, {0}, arg_u(hash_of(HOW[g_loud])), {0}, arg_i(1), arg_i(1), arg_i(1)};
    if (!PLAY_PED_AMBIENT_SPEECH_NATIVE(performer(), line_))
        menu_say("This voice has no such line");
}
static void make_effect(int at)
{
    static char asset[64];
    const char *all = text_at(ITEMS[at].more);
    int n = 0;
    for (; all[n] && all[n] != 1 && n < 63; n++)
        asset[n] = all[n];
    asset[n] = 0;
    USE_PARTICLE_FX_ASSET(asset);
    START_PARTICLE_FX_NON_LOOPED_ON_ENTITY(all + n + 1, performer(), 0, 0, -0.5f, 0, 0, 0, 1, 0, 0, 0);
}
static void do_effect(int at)
{
    uint32_t h = 0;
    for (const char *c = text_at(ITEMS[at].more); *c > 1; c++) /* hash_of, up to the 1 */
        h += (uint8_t)(*c >= 'A' && *c <= 'Z' ? *c + 32 : *c), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11, h += h << 15;
    wait_for(WAIT_SPARKS, h, 0, make_effect, at);
}
static void stop_moves(int arg)
{
    const int who = performer();
    (void)arg;
    CLEAR_PED_TASKS(who, 1, 1), _CLEAR_PED_DESIRED_LOCO_MOTION_TYPE(who), CLEAR_FACIAL_IDLE_ANIM_OVERRIDE(who);
    STOP_CURRENT_PLAYING_AMBIENT_SPEECH(who, 0);
}
static const row moves_rows[] = {
    CHOICE("Who does it", g_performer, PERFORMER_NAMES, TASK_PLAY_EMOTE_WITH_HASH, "Aim at someone, then open the menu"),
    DO("Stop", stop_moves, 0, CLEAR_PED_TASKS, "Moves, walk, face and voice"),
    HEAD("Moves"),
    GROUPS("Emotes", C_EMOTES, 0),
    GROUPS("Scenes", C_SCENES, "Work, rest, drink, play the piano"),
    GROUP("Walk", C_WALKS, 0, 0),
    GROUP("Face", C_MOODS, 0, 0),
    HEAD("Voice and sparks"),
    GROUPS("Say something", C_LINES, "Arthur and John have most of them"),
    CHOICE("How loud", g_loud, LOUD_NAMES, PLAY_PED_AMBIENT_SPEECH_NATIVE, 0),
    GROUP("Smoke and fire", C_EFFECTS, 0, 0),
};
PAGE(moves, "Moves and voice");

/* ---- the world ---- */

static int g_hour = 12, g_day = 1, g_month = 5, g_year = 1899, g_sky, g_wind, g_rain, g_radius = 50;
static const char *const SKY_NAMES[] = {"Sunny", "Bright", "Clouds", "Overcast", "Dark clouds", "Mist", "Fog", "Drizzle", "Shower", "Rain", "Thunder",
                                        "Thunderstorm", "Hurricane", "Hail", "Sleet", "Light snow", "Snow", "Blizzard", "Ground blizzard", "Whiteout", "Sandstorm"};
static const char *const SKIES[] = {"sunny", "highpressure", "clouds", "overcast", "overcastdark", "misty", "fog", "drizzle", "shower", "rain", "thunder",
                                    "thunderstorm", "hurricane", "hail", "sleet", "snowlight", "snow", "blizzard", "groundblizzard", "whiteout", "sandstorm"};
_Static_assert(COUNT(SKIES) == COUNT(SKY_NAMES), "a name for each sky");
static const char *const MONTHS[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
static void set_sky(int arg)
{
    const uint32_t sky = hash_of(SKIES[g_sky]);
    (void)arg;
    _SET_WEATHER_TYPE_FROZEN(0), CLEAR_OVERRIDE_WEATHER(), CLEAR_WEATHER_TYPE_PERSIST();
    SET_WEATHER_TYPE(sky, 1, 1, 1, 5, 0), _SET_OVERRIDE_WEATHER(sky);
    if (g_on[SW_sky_kept])
        _SET_WEATHER_TYPE_FROZEN(1);
}
static void free_sky(int arg)
{
    (void)arg;
    g_on[SW_sky_kept] = 0;
    _SET_WEATHER_TYPE_FROZEN(0), CLEAR_OVERRIDE_WEATHER(), CLEAR_WEATHER_TYPE_PERSIST(), SET_WIND_SPEED(0), SET_RAIN(-1);
    menu_say("The weather goes its own way again");
}
static void set_wind(int arg) { (void)arg, SET_WIND_SPEED((float)g_wind); }
static void set_rain(int arg) { (void)arg, SET_RAIN((float)g_rain / 100); }
static void set_hour(int arg) { (void)arg, SET_CLOCK_TIME(g_hour, 0, 0); }
static void set_date(int arg) { (void)arg, SET_CLOCK_DATE(g_day, g_month, g_year); }
static void flash(int arg) /* where the camera looks: a strike at a random place is easily behind you */
{
    (void)arg;
    const vec3 at = in_view(60);
    _FORCE_LIGHTNING_FLASH_AT_COORDS(at.x, at.y, at.z, -1); /* the game's own scripts always give -1 */
}
static void show_map(int arg) { (void)arg, _REVEAL_MINIMAP_FOW(0), menu_say("The whole map is uncovered"); }
static void clear_area(int arg) { (void)arg, CLEAR_AREA(g_game.at.x, g_game.at.y, g_game.at.z, (float)g_radius, 0x25438a); }
static void clean_area(int arg) { (void)arg, REMOVE_DECALS_IN_RANGE(g_game.at.x, g_game.at.y, g_game.at.z, (float)g_radius); }
static void fill_area(int arg) { (void)arg, POPULATE_NOW(), INSTANTLY_FILL_PED_POPULATION(); }
static void camp(int arg) { (void)arg, open_script("player_camp", 6096); }
static const row world_rows[] = {
    HEAD("Time"),
    {.kind = ROW_NUMBER, .name = "Time of day", .value = &g_hour, .high = 23, .step = 1, .unit = ":00", .run = set_hour, .fn = F_SET_CLOCK_TIME, NOW},
    TIME(SWITCH)
    CHOICE("Watch time fly", g_lapse, LAPSE_NAMES, ADD_TO_CLOCK_TIME, 0),
    CHOICE("Game speed", g_slow, SLOW_NAMES, SET_TIME_SCALE, 0),
    {.kind = ROW_NUMBER, .name = "Day", .value = &g_day, .low = 1, .high = 31, .step = 1, .run = set_date, .fn = F_SET_CLOCK_DATE, NOW},
    {.kind = ROW_CHOICE, .name = "Month", .value = &g_month, .high = 11, .names = MONTHS, .run = set_date, .fn = F_SET_CLOCK_DATE, NOW},
    {.kind = ROW_NUMBER, .name = "Year", .value = &g_year, .low = 1890, .high = 1920, .step = 1, .run = set_date, .fn = F_SET_CLOCK_DATE, NOW},
    HEAD("Weather"),
    {.kind = ROW_CHOICE, .name = "Weather", .value = &g_sky, .high = COUNT(SKIES) - 1, .names = SKY_NAMES, .run = set_sky, .fn = F_SET_WEATHER_TYPE, NOW},
    SKY(SWITCH)
    {.kind = ROW_NUMBER, .name = "Wind", .value = &g_wind, .high = 50, .step = 2, .unit = " m/s", .run = set_wind, .fn = F_SET_WIND_SPEED, NOW},
    {.kind = ROW_NUMBER, .name = "Rain", .value = &g_rain, .high = 100, .step = 10, .unit = "%", .run = set_rain, .fn = F_SET_RAIN, NOW},
    DO("Lightning", flash, 0, _FORCE_LIGHTNING_FLASH_AT_COORDS, 0),
    DO("Leave the weather alone again", free_sky, 0, CLEAR_OVERRIDE_WEATHER, 0),
    HEAD("Around you"),
    PLACES(SWITCH)
    NUMBER("How far", g_radius, 10, 500, 10, CLEAR_AREA, "For the next two"),
    DO("Clear everything away", clear_area, 0, CLEAR_AREA, "People, animals, wagons and things"),
    DO("Clean up blood and marks", clean_area, 0, REMOVE_DECALS_IN_RANGE, 0),
    DO("Fill the streets", fill_area, 0, POPULATE_NOW, 0),
    DO("Make camp here", camp, 0, START_NEW_SCRIPT, "Your own camp, in places where the game won't let you"),
    HEAD("Sounds"),
    SOUNDS(SWITCH)
};
PAGE(world, "World");

/* ---- what the story hands out over time ---- */

static void open_shops(int arg)
{
    (void)arg;
    for (int i = L_WEAPONS[0].first; within(LIST(L_WEAPONS), i); i++) {
        const uint32_t u = _GET_WEAPON_UNLOCK(ITEMS[i].hash);
        if (u)
            UNLOCK_SET_UNLOCKED(u, 1), UNLOCK_SET_VISIBLE(u, 1);
    }
    menu_say("Every gunsmith sells every weapon");
}
static void open_editions(int arg)
{
    (void)arg;
    for (int i = 0; i < COUNT(EDITIONS); i++)
        UNLOCK_SET_UNLOCKED(EDITIONS[i], 1), UNLOCK_SET_VISIBLE(EDITIONS[i], 1);
    menu_say("Save, then load your save to get them");
}
static void mark_map(int arg)
{
    (void)arg;
    for (int i = 0; i < COUNT(MARKS); i++)
        if (!_MAP_IS_DISCOVERY_ACTIVE(MARKS[i]))
            _MAP_DISCOVER_REGION(MARKS[i]);
    menu_say("Animals, plants and places are drawn on your map");
}
static void open_doors(int arg)
{
    (void)arg;
    for (int i = 0; i < COUNT(DOORS); i++)
        DOOR_SYSTEM_SET_DOOR_STATE(DOORS[i], 0);
    menu_say("Doors are open for now");
}
static const row unlock_rows[] = {
    {.kind = ROW_DO, .name = "Uncover the whole map", .run = show_map, .help = SAVED, .fn = F__REVEAL_MINIMAP_FOW, .icon = PIC(ITEMS, "document_map_generic")},
    {.kind = ROW_DO, .name = "Draw everything on the map", .run = mark_map, .help = "Animals, plants, hideouts and landmarks. " SAVED, .fn = F__MAP_DISCOVER_REGION,
     .icon = PIC(ITEMS, "folder_books")},
    {.kind = ROW_DO, .name = "Every weapon at the gunsmith", .run = open_shops, .help = SAVED, .fn = F__GET_WEAPON_UNLOCK, .icon = PIC(ITEMS, "weapon_repeater_carbine")},
    {.kind = ROW_DO, .name = "Special edition and pre-order things", .run = open_editions, .help = "Save, then load your save", .fn = F_UNLOCK_SET_UNLOCKED,
     .icon = PIC(ITEMS, "provision_goldbar_small")},
    {.kind = ROW_DO, .name = "Unlock doors", .run = open_doors, .help = "Shops, banks and houses, until the game locks them again", .fn = F_DOOR_SYSTEM_SET_DOOR_STATE,
     .icon = PIC(BLIPS, "blip_saloon")},
};
PAGE(unlock, "Unlocks");

/* ---- the look of the game ---- */

static int g_light_strength = 100;
static void wear_look(int at) { ANIMPOSTFX_STOP_ALL(), ANIMPOSTFX_PLAY(text_at(ITEMS[at].more)); }
static void wear_light(int at)
{
    SET_TIMECYCLE_MODIFIER(text_at(ITEMS[at].more)), SET_TIMECYCLE_MODIFIER_STRENGTH((float)g_light_strength / 100);
}
static void set_strength(int arg) { (void)arg, SET_TIMECYCLE_MODIFIER_STRENGTH((float)g_light_strength / 100); }
static void plain_look(int arg) { (void)arg, ANIMPOSTFX_STOP_ALL(), CLEAR_TIMECYCLE_MODIFIER(), menu_say("As the game was made"); }
static int g_sixty;
static const char *const FPS_NAMES[] = {"30 fps", "60 fps"};
static const row look_rows[] = {
    {.kind = ROW_CHOICE, .name = "Frame rate", .value = &g_sixty, .high = 1, .names = FPS_NAMES, .run = set_fps,
     .help = "At once. The graphics that go with it come with the next start", NOW},
    CHOICE("Camera", g_view, VIEW_NAMES, CREATE_CAM, "Free: the sticks move and turn it, L2 slower, R2 faster"),
    CHOICE("Camera distance", g_zoom, ZOOM_NAMES, SET_THIRD_PERSON_CAM_ORBIT_DISTANCE_LIMITS_THIS_UPDATE, 0),
    CHOICE("On the screen", g_readout, READOUT_NAMES, DRAW_RECT, 0),
    SCREEN(SWITCH)
    HEAD("Light and colour"),
    GROUP("Light moods", C_LIGHTS, 0, "The game's own, from its cutscenes and interiors"),
    {.kind = ROW_NUMBER, .name = "How strong", .value = &g_light_strength, .high = 100, .step = 10, .unit = "%", .run = set_strength,
     .fn = F_SET_TIMECYCLE_MODIFIER_STRENGTH, NOW},
    GROUPS("Screen effects", C_LOOKS, 0),
    DO("Back to normal", plain_look, 0, CLEAR_TIMECYCLE_MODIFIER, 0),
};
PAGE(look, "Look of the game");

/* ---- the controller, and the menu itself ---- */

static const row controller_rows[] = {
    {.kind = ROW_NUMBER, .name = "Trigger strength", .value = &g_triggers, .high = 100, .step = 20, .unit = "%", .run = save_controller,
     .help = "0 turns the trigger effects off", NOW},
    {.kind = ROW_SWITCH, .name = "Light bar", .value = &g_light, .run = save_controller, .help = "Health, Dead Eye and the law", NOW},
    {.kind = ROW_SWITCH, .name = "DualSense buttons", .value = &g_buttons, .run = save_controller,
     .help = "The game's own button pictures, without the old colours", NOW},
};
PAGE(controller, "Controller");

static int g_keep;
static const char *const SIDE_NAMES[] = {"Right", "Left"};
static const char *THEME_NAMES[COUNT(THEMES)]; /* filled by pages_start */
static void all_off(int arg)
{
    (void)arg;
    for (int i = 0; i < COUNT(EFFECT); i++)
        *EFFECT[i].value = 0;
    g_readout = g_speed = 0, plain_look(0), menu_say("Everything is off");
}
static const row credits_rows[] = {
    HEAD("The menu's lists and calls"),
    {.kind = ROW_DO, .name = "Rampagio", .extra = "Evasion3356"},
    {.kind = ROW_DO, .name = "Native Menu Base", .extra = "Halen84"},
    {.kind = ROW_DO, .name = "cowboy-menu", .extra = "ricardoofnl"},
    {.kind = ROW_DO, .name = "Texture lists", .extra = "femga"},
    HEAD("60 fps, loading and triggers"),
    {.kind = ROW_DO, .name = "60 fps patcher", .extra = "armanate"},
    {.kind = ROW_DO, .name = "OpenLeonida", .extra = "jamesst20"},
    {.kind = ROW_DO, .name = "rdr2-dualsense", .extra = "OldKrab"},
};
PAGE(credits, "Thanks to");
#define LOOK(...) {__VA_ARGS__, .run = save_options, .keep = KEEP_ALWAYS}
static const row settings_rows[] = {
    LOOK(.kind = ROW_CHOICE, .name = "Colours", .value = &g_look.colour, .high = COUNT(THEMES) - 1, .names = THEME_NAMES),
    LOOK(.kind = ROW_CHOICE, .name = "Side of the screen", .value = &g_look.left, .high = 1, .names = SIDE_NAMES),
    LOOK(.kind = ROW_NUMBER, .name = "Size", .value = &g_look.size, .low = 80, .high = 130, .step = 5, .unit = "%"),
    LOOK(.kind = ROW_SWITCH, .name = "Sounds", .value = &g_look.sounds),
    LOOK(.kind = ROW_SWITCH, .name = "Quick buttons", .value = &g_look.quick,
         .help = "Without the menu: hold R3 and press Left, Up or Down for your first three favourites"),
    HEAD("Options"),
    LOOK(.kind = ROW_SWITCH, .name = "Keep them for next time", .value = &g_keep, .help = "Off: everything is off again at each start of the game"),
    DO("Turn everything off", all_off, 0, ANIMPOSTFX_STOP_ALL, 0),
    TO("Thanks to", credits, 0, 0),
};
PAGE(settings, "Settings");

/* ---- the first page ---- */

#define ENTRY(n, p, pic) {.kind = ROW_PAGE, .name = n, .to = &p##_page, .icon = pic}
static const row first_rows[] = {
    {.kind = ROW_PAGE, .name = "Favourites", .to = &stars_page, .icon = PIC(GENERIC, "star"), .help = "What you marked with Square"},
    {.kind = ROW_PAGE, .name = "Player", .to = &player_page, .icon = PIC(ITEMS, "clothing_generic_outfit"), .help = "Health, clothes, running, jumping and flying"},
    {.kind = ROW_PAGE, .name = "Weapons", .to = &weapon_page, .icon = PIC(ITEMS, "weapon_revolver_cattleman"), .help = "Guns, ammunition, parts and magic bullets"},
    {.kind = ROW_PAGE, .name = "Horse", .to = &horse_page, .icon = PIC(SATCHEL, "animal_horse"), .help = "Every horse and saddle, speed and bonding"},
    {.kind = ROW_PAGE, .name = "Wagons, boats and trains", .to = &wagon_page, .icon = PIC(ITEMS, "kit_upgrade_camp_wagon"), .help = "Bring one, repair it, drive it faster"},
    {.kind = ROW_PAGE, .name = "Satchel", .to = &satchel_page, .icon = PIC(ITEMS, "clothing_satchel_001"), .help = "Food, tonics, herbs, pelts, talismans and tackle"},
    {.kind = ROW_PAGE, .name = "Money, law and honor", .to = &money_page, .icon = PIC(ITEMS, "money_moneystack"), .help = "Cash, bounties and what people think of you"},
    {.kind = ROW_PAGE, .name = "Unlocks", .to = &unlock_page, .icon = PIC(ITEMS, "document_bounty_poster"), .help = "The map, the gunsmith's shelves, special editions and doors"},
    {.kind = ROW_PAGE, .name = "Travel", .to = &travel_page, .icon = PIC(ITEMS, "document_map_generic"), .help = "The map marker, your own places and 187 others"},
    {.kind = ROW_PAGE, .name = "Spawner", .to = &spawn_page, .icon = PIC(ITEMS, "weapon_kit_binoculars"), .help = "People, animals, horses, wagons, trains and objects"},
    {.kind = ROW_PAGE, .name = "People around you", .to = &orders_page, .icon = PIC(OVERHEAD, "overhead_vip"), .help = "Tell them to follow, fight, dance or stay"},
    {.kind = ROW_PAGE, .name = "Be someone else", .to = &other_page, .icon = PIC(ITEMS, "clothing_generic_mask"), .help = "Anyone from the story, or an animal"},
    {.kind = ROW_PAGE, .name = "Moves and voice", .to = &moves_page, .icon = PIC(ITEMS, "kit_tobacco_pipe"), .help = "Emotes, scenes, walks and lines"},
    {.kind = ROW_PAGE, .name = "World", .to = &world_page, .icon = PIC(ITEMS, "kit_player_pocketwatch"), .help = "Time, weather and everything around you"},
    {.kind = ROW_PAGE, .name = "Look of the game", .to = &look_page, .icon = PIC(ITEMS, "weapon_kit_camera"), .help = "30 or 60 fps, free camera, light moods"},
    {.kind = ROW_PAGE, .name = "Controller", .to = &controller_page, .icon = PIC(MENU, "menu_icon_circle"), .help = "Trigger effects and the light bar"},
    {.kind = ROW_PAGE, .name = "Settings", .to = &settings_page, .icon = PIC(SOCIAL, "settings"), .help = "Colours, size, favourites and what is kept"},
};
PAGE(first, "Story mode");

/* ---- what is kept between starts ---- */

static void tell_text(const char *key, const char *value); /* one line of settings.ini */

#define KEPT_MOST 160
static struct {
    uint32_t key;
    int *value, first, keep;
} g_kept[KEPT_MOST]; /* every row with a value, once */
static int g_kept_count;
static uint32_t g_star_keys[MENU_STARS];

static void note_row(const row *r, uint32_t key)
{
    for (int i = 0; i < MENU_STARS; i++) /* the favourites come back in their order */
        if (g_star_keys[i] == key && key)
            g_menu.star[i].key = key, g_menu.star[i].row = *r;
    if (!r->value || r->keep == KEEP_NOT || g_kept_count == KEPT_MOST)
        return;
    for (int i = 0; i < g_kept_count; i++)
        if (g_kept[i].value == r->value)
            return;
    g_kept[g_kept_count].key = key, g_kept[g_kept_count].value = r->value, g_kept[g_kept_count].keep = r->keep;
    g_kept[g_kept_count++].first = *r->value;
}

static const char *take_number(const char *s, int base, uint32_t *out) /* 0 when there is none */
{
    uint32_t v = 0;
    const char *from = s;
    const int minus = *s == '-' && base == 10;
    for (s += minus;; s++) {
        const int d = *s >= '0' && *s <= '9' ? *s - '0' : *s >= 'a' && *s <= 'f' ? *s - 'a' + 10 : 99;
        if (d >= base)
            break;
        v = v * (uint32_t)base + (uint32_t)d;
    }
    *out = minus ? 0u - v : v;
    return s == from + minus ? 0 : s;
}

static void save_options(int arg)
{
    static char s[KEPT];
    char *to = s;
    const char *const end = s + sizeof(s);
    (void)arg;
    for (int i = 0; i < g_kept_count; i++)
        if (*g_kept[i].value != g_kept[i].first && (g_keep || g_kept[i].keep == KEEP_ALWAYS) && end - to > 24)
            to = put_hex(to, end, g_kept[i].key), to = put(to, end, ":"), to = put_int(to, end, *g_kept[i].value), to = put(to, end, ",");
    *to = 0;
    tell_text("options=", s);
}
static void menu_starred(void)
{
    char s[MENU_STARS * 9 + 1], *to = s;
    *to = 0;
    for (int i = 0; i < g_menu.stars; i++)
        to = put_hex(to, s + sizeof(s), g_menu.star[i].key), to = put(to, s + sizeof(s), ",");
    tell_text("favourites=", s);
}
static void save_places(void)
{
    char s[COUNT(g_place) * 21 + 1], *to = s;
    *to = 0;
    for (int i = 0; i < g_places; i++) {
        const int at[] = {g_place[i].x, g_place[i].y, g_place[i].z};
        for (int k = 0; k < 3; k++)
            to = put_int(to, s + sizeof(s), at[k]), to = put(to, s + sizeof(s), ",");
    }
    tell_text("places=", s);
}

static void load_options(const char *s)
{
    uint32_t key, value;
    while (s && *s) {
        if (!(s = take_number(s, 16, &key)) || *s++ != ':' || !(s = take_number(s, 10, &value)) || *s++ != ',')
            return;
        for (int i = 0; i < g_kept_count; i++)
            if (g_kept[i].key == key)
                *g_kept[i].value = (int)value;
    }
}
/* A number from an older version or a hand-edited file could be one its row doesn't have. */
static void check_row(const row *r, uint32_t key)
{
    (void)key;
    const int low = r->kind == ROW_SWITCH ? 0 : r->low, high = r->kind == ROW_SWITCH ? 1 : r->high;
    if (r->value && (*r->value < low || *r->value > high))
        *r->value = low;
}

static void pages_start(void)
{
    uint32_t v;
    int n = 0;
    for (int i = 0; i < COUNT(THEMES); i++)
        THEME_NAMES[i] = THEMES[i].name;
    for (const char *s = g_host->favourites; n < MENU_STARS && (s = take_number(s, 16, &v)) && *s++ == ','; n++)
        g_star_keys[n] = v;
    g_menu.walking = 1;
    menu_walk(&first_page, 0, 2166136261u, 0, note_row);
    for (int i = 0; i < n; i++) /* those that are still on a page */
        if (g_menu.star[i].key)
            g_menu.star[g_menu.stars++] = g_menu.star[i];
    load_options(g_host->options);
    menu_walk(&first_page, 0, 2166136261u, 0, check_row);
    g_menu.walking = 0;
    for (const char *s = g_host->places; g_places < COUNT(g_place); g_places++) {
        int at[3], k = 0;
        for (; k < 3 && (s = take_number(s, 10, &v)) && *s++ == ','; k++)
            at[k] = (int)v;
        if (k < 3)
            break;
        g_place[g_places].x = at[0], g_place[g_places].y = at[1], g_place[g_places].z = at[2];
    }
}

/* ---- once a frame ---- */

/* `on`: 0 puts everything back, for an online session. */
static void pages_step(int on)
{
    static int was_open;
    if (g_menu.open && !was_open) {
        g_target = g_game.now - g_game.aimed_us < 15000000 && DOES_ENTITY_EXIST(g_game.aimed) ? g_game.aimed : 0;
        g_hour = GET_CLOCK_HOURS(), g_day = GET_CLOCK_DAY_OF_MONTH(), g_month = GET_CLOCK_MONTH(), g_year = GET_CLOCK_YEAR();
    }
    if (!g_menu.open && was_open && g_keep)
        save_options(0);
    was_open = g_menu.open;
    cheats_step(on);
    if (!on) {
        g_giving = g_trip.step = g_wait.what = 0;
        return;
    }
    giving_step(), wait_step(), trip_step();
    static uint64_t tidy;
    if (g_game.now >= tidy)
        tidy = g_game.now + 1000000, brought_tidy();
}

#endif
