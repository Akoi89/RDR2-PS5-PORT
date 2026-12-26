/* Made by tools/make_functions.py. Names, hashes and arguments: tools/natives.txt. */
#ifndef PORT_NATIVES_H
#define PORT_NATIVES_H

#include "call.h"

NATIVE void ADD_EXPLOSION(float a0, float a1, float a2, int a3, float a4, int a5, int a6, float a7) { slot r[4]; call_n(r, F_ADD_EXPLOSION, 8, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_i(a3), arg_f(a4), arg_i(a5), arg_i(a6), arg_f(a7)}); }
NATIVE void ADD_OWNED_EXPLOSION(int a0, float a1, float a2, float a3, int a4, float a5, int a6, int a7, float a8) { slot r[4]; call_n(r, F_ADD_OWNED_EXPLOSION, 9, (slot[16]){arg_i(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4), arg_f(a5), arg_i(a6), arg_i(a7), arg_f(a8)}); }
NATIVE void ADD_TO_CLOCK_TIME(int a0, int a1, int a2) { slot r[4]; call_n(r, F_ADD_TO_CLOCK_TIME, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void ANIMPOSTFX_PLAY(const char *a0) { slot r[4]; call_n(r, F_ANIMPOSTFX_PLAY, 1, (slot[16]){arg_p(a0)}); }
NATIVE void ANIMPOSTFX_STOP(const char *a0) { slot r[4]; call_n(r, F_ANIMPOSTFX_STOP, 1, (slot[16]){arg_p(a0)}); }
NATIVE void ANIMPOSTFX_STOP_ALL(void) { slot r[4]; call_n(r, F_ANIMPOSTFX_STOP_ALL, 0, (slot[16]){{0}}); }
NATIVE void APPLY_FORCE_TO_ENTITY(int a0, int a1, float a2, float a3, float a4, float a5, float a6, float a7, int a8, int a9, int a10, int a11, int a12, int a13) { slot r[4]; call_n(r, F_APPLY_FORCE_TO_ENTITY, 14, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_f(a5), arg_f(a6), arg_f(a7), arg_i(a8), arg_i(a9), arg_i(a10), arg_i(a11), arg_i(a12), arg_i(a13)}); }
NATIVE int BLIP_ADD_FOR_ENTITY(uint32_t a0, int a1) { slot r[4]; call_n(r, F_BLIP_ADD_FOR_ENTITY, 2, (slot[16]){arg_u(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE void BOOST_PLAYER_HORSE_SPEED_FOR_TIME(int a0, float a1, int a2) { slot r[4]; call_n(r, F_BOOST_PLAYER_HORSE_SPEED_FOR_TIME, 3, (slot[16]){arg_i(a0), arg_f(a1), arg_i(a2)}); }
NATIVE void BRING_VEHICLE_TO_HALT(int a0, float a1, int a2, int a3) { slot r[4]; call_n(r, F_BRING_VEHICLE_TO_HALT, 4, (slot[16]){arg_i(a0), arg_f(a1), arg_i(a2), arg_i(a3)}); }
NATIVE void CLEAR_AREA(float a0, float a1, float a2, float a3, int a4) { slot r[4]; call_n(r, F_CLEAR_AREA, 5, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4)}); }
NATIVE void CLEAR_FACIAL_IDLE_ANIM_OVERRIDE(int a0) { slot r[4]; call_n(r, F_CLEAR_FACIAL_IDLE_ANIM_OVERRIDE, 1, (slot[16]){arg_i(a0)}); }
NATIVE void CLEAR_OVERRIDE_WEATHER(void) { slot r[4]; call_n(r, F_CLEAR_OVERRIDE_WEATHER, 0, (slot[16]){{0}}); }
NATIVE void CLEAR_PED_BLOOD_DAMAGE(int a0) { slot r[4]; call_n(r, F_CLEAR_PED_BLOOD_DAMAGE, 1, (slot[16]){arg_i(a0)}); }
NATIVE void CLEAR_PED_DAMAGE_DECAL_BY_ZONE(int a0, int a1, const char *a2) { slot r[4]; call_n(r, F_CLEAR_PED_DAMAGE_DECAL_BY_ZONE, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_p(a2)}); }
NATIVE void CLEAR_PED_ENV_DIRT(int a0) { slot r[4]; call_n(r, F_CLEAR_PED_ENV_DIRT, 1, (slot[16]){arg_i(a0)}); }
NATIVE void CLEAR_PED_TASKS(int a0, int a1, int a2) { slot r[4]; call_n(r, F_CLEAR_PED_TASKS, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void CLEAR_PED_TASKS_IMMEDIATELY(int a0, int a1, int a2) { slot r[4]; call_n(r, F_CLEAR_PED_TASKS_IMMEDIATELY, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void CLEAR_PED_WETNESS(int a0) { slot r[4]; call_n(r, F_CLEAR_PED_WETNESS, 1, (slot[16]){arg_i(a0)}); }
NATIVE void CLEAR_PLAYER_PAST_CRIMES(int a0) { slot r[4]; call_n(r, F_CLEAR_PLAYER_PAST_CRIMES, 1, (slot[16]){arg_i(a0)}); }
NATIVE void CLEAR_TIMECYCLE_MODIFIER(void) { slot r[4]; call_n(r, F_CLEAR_TIMECYCLE_MODIFIER, 0, (slot[16]){{0}}); }
NATIVE void CLEAR_WANTED_SCORE(int a0) { slot r[4]; call_n(r, F_CLEAR_WANTED_SCORE, 1, (slot[16]){arg_i(a0)}); }
NATIVE void CLEAR_WEATHER_TYPE_PERSIST(void) { slot r[4]; call_n(r, F_CLEAR_WEATHER_TYPE_PERSIST, 0, (slot[16]){{0}}); }
NATIVE int CLONE_PED(int a0, int a1, int a2, int a3) { slot r[4]; call_n(r, F_CLONE_PED, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3)}); return (int32_t)r->i; }
NATIVE void CLONE_PED_TO_TARGET(int a0, int a1) { slot r[4]; call_n(r, F_CLONE_PED_TO_TARGET, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE int CREATE_CAM(const char *a0, int a1) { slot r[4]; call_n(r, F_CREATE_CAM, 2, (slot[16]){arg_p(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int CREATE_ITEMSET(int a0) { slot r[4]; call_n(r, F_CREATE_ITEMSET, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int CREATE_OBJECT(uint32_t a0, float a1, float a2, float a3, int a4, int a5, int a6, int a7, int a8) { slot r[4]; call_n(r, F_CREATE_OBJECT, 9, (slot[16]){arg_u(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4), arg_i(a5), arg_i(a6), arg_i(a7), arg_i(a8)}); return (int32_t)r->i; }
NATIVE int CREATE_PED(uint32_t a0, float a1, float a2, float a3, float a4, int a5, int a6, int a7, int a8) { slot r[4]; call_n(r, F_CREATE_PED, 9, (slot[16]){arg_u(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_i(a5), arg_i(a6), arg_i(a7), arg_i(a8)}); return (int32_t)r->i; }
NATIVE int CREATE_VEHICLE(uint32_t a0, float a1, float a2, float a3, float a4, int a5, int a6, int a7, int a8) { slot r[4]; call_n(r, F_CREATE_VEHICLE, 9, (slot[16]){arg_u(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_i(a5), arg_i(a6), arg_i(a7), arg_i(a8)}); return (int32_t)r->i; }
NATIVE int DATABINDING_IS_ENTRY_VALID(uint32_t a0) { slot r[4]; call_n(r, F_DATABINDING_IS_ENTRY_VALID, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE void DELETE_ALL_TRAINS(void) { slot r[4]; call_n(r, F_DELETE_ALL_TRAINS, 0, (slot[16]){{0}}); }
NATIVE void DELETE_ENTITY(const void *a0) { slot r[4]; call_n(r, F_DELETE_ENTITY, 1, (slot[16]){arg_p(a0)}); }
NATIVE void DESTROY_CAM(int a0, int a1) { slot r[4]; call_n(r, F_DESTROY_CAM, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void DESTROY_ITEMSET(int a0) { slot r[4]; call_n(r, F_DESTROY_ITEMSET, 1, (slot[16]){arg_i(a0)}); }
NATIVE void DISABLE_ALL_CONTROL_ACTIONS(int a0) { slot r[4]; call_n(r, F_DISABLE_ALL_CONTROL_ACTIONS, 1, (slot[16]){arg_i(a0)}); }
NATIVE void DISABLE_CONTROL_ACTION(int a0, uint32_t a1, int a2) { slot r[4]; call_n(r, F_DISABLE_CONTROL_ACTION, 3, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2)}); }
NATIVE void DISABLE_ON_FOOT_FIRST_PERSON_VIEW_THIS_UPDATE(void) { slot r[4]; call_n(r, F_DISABLE_ON_FOOT_FIRST_PERSON_VIEW_THIS_UPDATE, 0, (slot[16]){{0}}); }
NATIVE void DISABLE_PLAYER_FIRING(int a0, int a1) { slot r[4]; call_n(r, F_DISABLE_PLAYER_FIRING, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void DISPLAY_HUD(int a0) { slot r[4]; call_n(r, F_DISPLAY_HUD, 1, (slot[16]){arg_i(a0)}); }
NATIVE void DISPLAY_RADAR(int a0) { slot r[4]; call_n(r, F_DISPLAY_RADAR, 1, (slot[16]){arg_i(a0)}); }
NATIVE int DOES_ANIM_DICT_EXIST(const char *a0) { slot r[4]; call_n(r, F_DOES_ANIM_DICT_EXIST, 1, (slot[16]){arg_p(a0)}); return (int32_t)r->i; }
NATIVE int DOES_CAM_EXIST(int a0) { slot r[4]; call_n(r, F_DOES_CAM_EXIST, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int DOES_ENTITY_EXIST(int a0) { slot r[4]; call_n(r, F_DOES_ENTITY_EXIST, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE void DOOR_SYSTEM_SET_DOOR_STATE(uint32_t a0, int a1) { slot r[4]; call_n(r, F_DOOR_SYSTEM_SET_DOOR_STATE, 2, (slot[16]){arg_u(a0), arg_i(a1)}); }
NATIVE void DRAW_RECT(float a0, float a1, float a2, float a3, int a4, int a5, int a6, int a7, int a8, int a9) { slot r[4]; call_n(r, F_DRAW_RECT, 10, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4), arg_i(a5), arg_i(a6), arg_i(a7), arg_i(a8), arg_i(a9)}); }
NATIVE void DRAW_SPRITE(const char *a0, const char *a1, float a2, float a3, float a4, float a5, float a6, int a7, int a8, int a9, int a10, int a11) { slot r[4]; call_n(r, F_DRAW_SPRITE, 12, (slot[16]){arg_p(a0), arg_p(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_f(a5), arg_f(a6), arg_i(a7), arg_i(a8), arg_i(a9), arg_i(a10), arg_i(a11)}); }
NATIVE void ENABLE_ATTRIBUTE_OVERPOWER(int a0, int a1, float a2, int a3) { slot r[4]; call_n(r, F_ENABLE_ATTRIBUTE_OVERPOWER, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2), arg_i(a3)}); }
NATIVE void ENABLE_CONTROL_ACTION(int a0, uint32_t a1, int a2) { slot r[4]; call_n(r, F_ENABLE_CONTROL_ACTION, 3, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2)}); }
NATIVE void FREEZE_ENTITY_POSITION(int a0, int a1) { slot r[4]; call_n(r, F_FREEZE_ENTITY_POSITION, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE int GET_AMMO_IN_CLIP(int a0, const void *a1, uint32_t a2) { slot r[4]; call_n(r, F_GET_AMMO_IN_CLIP, 3, (slot[16]){arg_i(a0), arg_p(a1), arg_u(a2)}); return (int32_t)r->i; }
NATIVE int GET_BOUNTY(int a0) { slot r[4]; call_n(r, F_GET_BOUNTY, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE vec3 GET_CAM_COORD(int a0) { slot r[4]; call_n(r, F_GET_CAM_COORD, 1, (slot[16]){arg_i(a0)}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE vec3 GET_CAM_ROT(int a0, int a1) { slot r[4]; call_n(r, F_GET_CAM_ROT, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE int GET_CLOCK_DAY_OF_MONTH(void) { slot r[4]; call_n(r, F_GET_CLOCK_DAY_OF_MONTH, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_CLOCK_HOURS(void) { slot r[4]; call_n(r, F_GET_CLOCK_HOURS, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_CLOCK_MINUTES(void) { slot r[4]; call_n(r, F_GET_CLOCK_MINUTES, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_CLOCK_MONTH(void) { slot r[4]; call_n(r, F_GET_CLOCK_MONTH, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_CLOCK_YEAR(void) { slot r[4]; call_n(r, F_GET_CLOCK_YEAR, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_CURRENT_PED_WEAPON(int a0, const void *a1, int a2, int a3, int a4) { slot r[4]; call_n(r, F_GET_CURRENT_PED_WEAPON, 5, (slot[16]){arg_i(a0), arg_p(a1), arg_i(a2), arg_i(a3), arg_i(a4)}); return (int32_t)r->i; }
NATIVE int GET_CURRENT_PED_WEAPON_ENTITY_INDEX(int a0, int a1) { slot r[4]; call_n(r, F_GET_CURRENT_PED_WEAPON_ENTITY_INDEX, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE vec3 GET_ENTITY_COORDS(int a0, int a1, int a2) { slot r[4]; call_n(r, F_GET_ENTITY_COORDS, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE float GET_ENTITY_HEADING(int a0) { slot r[4]; call_n(r, F_GET_ENTITY_HEADING, 1, (slot[16]){arg_i(a0)}); return r->f; }
NATIVE int GET_ENTITY_HEALTH(int a0) { slot r[4]; call_n(r, F_GET_ENTITY_HEALTH, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int GET_ENTITY_MAX_HEALTH(int a0, int a1) { slot r[4]; call_n(r, F_GET_ENTITY_MAX_HEALTH, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE uint32_t GET_ENTITY_MODEL(int a0) { slot r[4]; call_n(r, F_GET_ENTITY_MODEL, 1, (slot[16]){arg_i(a0)}); return (uint32_t)r->u; }
NATIVE int GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(int a0, const void *a1) { slot r[4]; call_n(r, F_GET_ENTITY_PLAYER_IS_FREE_AIMING_AT, 2, (slot[16]){arg_i(a0), arg_p(a1)}); return (int32_t)r->i; }
NATIVE float GET_ENTITY_SPEED(int a0) { slot r[4]; call_n(r, F_GET_ENTITY_SPEED, 1, (slot[16]){arg_i(a0)}); return r->f; }
NATIVE vec3 GET_ENTITY_SPEED_VECTOR(int a0, int a1) { slot r[4]; call_n(r, F_GET_ENTITY_SPEED_VECTOR, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE int GET_FRAME_COUNT(void) { slot r[4]; call_n(r, F_GET_FRAME_COUNT, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE vec3 GET_GAMEPLAY_CAM_COORD(void) { slot r[4]; call_n(r, F_GET_GAMEPLAY_CAM_COORD, 0, (slot[16]){{0}}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE vec3 GET_GAMEPLAY_CAM_ROT(int a0) { slot r[4]; call_n(r, F_GET_GAMEPLAY_CAM_ROT, 1, (slot[16]){arg_i(a0)}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE int GET_GAME_TIMER(void) { slot r[4]; call_n(r, F_GET_GAME_TIMER, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_GROUND_Z_FOR_3D_COORD(float a0, float a1, float a2, const void *a3, int a4) { slot r[4]; call_n(r, F_GET_GROUND_Z_FOR_3D_COORD, 5, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_p(a3), arg_i(a4)}); return (int32_t)r->i; }
NATIVE int GET_INDEXED_ITEM_IN_ITEMSET(int a0, int a1) { slot r[4]; call_n(r, F_GET_INDEXED_ITEM_IN_ITEMSET, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int GET_IS_LOADING_SCREEN_ACTIVE(void) { slot r[4]; call_n(r, F_GET_IS_LOADING_SCREEN_ACTIVE, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_IS_TASK_ACTIVE(int a0, int a1) { slot r[4]; call_n(r, F_GET_IS_TASK_ACTIVE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int GET_ITEMSET_SIZE(int a0) { slot r[4]; call_n(r, F_GET_ITEMSET_SIZE, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int GET_MAX_AMMO(int a0, const void *a1, uint32_t a2) { slot r[4]; call_n(r, F_GET_MAX_AMMO, 3, (slot[16]){arg_i(a0), arg_p(a1), arg_u(a2)}); return (int32_t)r->i; }
NATIVE int GET_MAX_ATTRIBUTE_RANK(int a0, int a1) { slot r[4]; call_n(r, F_GET_MAX_ATTRIBUTE_RANK, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int GET_MISSION_FLAG(void) { slot r[4]; call_n(r, F_GET_MISSION_FLAG, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int GET_MOUNT(int a0) { slot r[4]; call_n(r, F_GET_MOUNT, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH(uint32_t a0) { slot r[4]; call_n(r, F_GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int GET_NUM_META_PED_OUTFITS(int a0) { slot r[4]; call_n(r, F_GET_NUM_META_PED_OUTFITS, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE vec3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(int a0, float a1, float a2, float a3) { slot r[4]; call_n(r, F_GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, 4, (slot[16]){arg_i(a0), arg_f(a1), arg_f(a2), arg_f(a3)}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE vec3 GET_PED_BONE_COORDS(int a0, int a1, float a2, float a3, float a4) { slot r[4]; call_n(r, F_GET_PED_BONE_COORDS, 5, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2), arg_f(a3), arg_f(a4)}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE int GET_PED_LAST_WEAPON_IMPACT_COORD(int a0, const void *a1) { slot r[4]; call_n(r, F_GET_PED_LAST_WEAPON_IMPACT_COORD, 2, (slot[16]){arg_i(a0), arg_p(a1)}); return (int32_t)r->i; }
NATIVE int GET_PLAYER_GROUP(int a0) { slot r[4]; call_n(r, F_GET_PLAYER_GROUP, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int GET_PLAYER_PED(int a0) { slot r[4]; call_n(r, F_GET_PLAYER_PED, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int GET_PLAYER_TARGET_ENTITY(int a0, const void *a1) { slot r[4]; call_n(r, F_GET_PLAYER_TARGET_ENTITY, 2, (slot[16]){arg_i(a0), arg_p(a1)}); return (int32_t)r->i; }
NATIVE int GET_RANDOM_INT_IN_RANGE(int a0, int a1) { slot r[4]; call_n(r, F_GET_RANDOM_INT_IN_RANGE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int GET_SCREEN_COORD_FROM_WORLD_COORD(float a0, float a1, float a2, const void *a3, const void *a4) { slot r[4]; call_n(r, F_GET_SCREEN_COORD_FROM_WORLD_COORD, 5, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_p(a3), arg_p(a4)}); return (int32_t)r->i; }
NATIVE const char *GET_STRING_FROM_HASH_KEY(uint32_t a0) { slot r[4]; call_n(r, F_GET_STRING_FROM_HASH_KEY, 1, (slot[16]){arg_u(a0)}); return r->p; }
NATIVE int GET_VEHICLE_PED_IS_IN(int a0, int a1) { slot r[4]; call_n(r, F_GET_VEHICLE_PED_IS_IN, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int GET_WANTED_SCORE(int a0) { slot r[4]; call_n(r, F_GET_WANTED_SCORE, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE void GIVE_DELAYED_WEAPON_TO_PED(int a0, uint32_t a1, int a2, int a3, uint32_t a4) { slot r[4]; call_n(r, F_GIVE_DELAYED_WEAPON_TO_PED, 5, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2), arg_i(a3), arg_u(a4)}); }
NATIVE uint32_t GIVE_WEAPON_TO_PED(int a0, uint32_t a1, int a2, int a3, int a4, int a5, int a6, float a7, float a8, uint32_t a9, int a10, float a11, int a12) { slot r[4]; call_n(r, F_GIVE_WEAPON_TO_PED, 13, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2), arg_i(a3), arg_i(a4), arg_i(a5), arg_i(a6), arg_f(a7), arg_f(a8), arg_u(a9), arg_i(a10), arg_f(a11), arg_i(a12)}); return (uint32_t)r->u; }
NATIVE int HAS_ANIM_DICT_LOADED(const char *a0) { slot r[4]; call_n(r, F_HAS_ANIM_DICT_LOADED, 1, (slot[16]){arg_p(a0)}); return (int32_t)r->i; }
NATIVE int HAS_ENTITY_CLEAR_LOS_TO_ENTITY(int a0, int a1, int a2) { slot r[4]; call_n(r, F_HAS_ENTITY_CLEAR_LOS_TO_ENTITY, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); return (int32_t)r->i; }
NATIVE int HAS_MODEL_LOADED(uint32_t a0) { slot r[4]; call_n(r, F_HAS_MODEL_LOADED, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int HAS_NAMED_PTFX_ASSET_LOADED(uint32_t a0) { slot r[4]; call_n(r, F_HAS_NAMED_PTFX_ASSET_LOADED, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int HAS_PED_GOT_WEAPON(int a0, uint32_t a1, int a2, int a3) { slot r[4]; call_n(r, F_HAS_PED_GOT_WEAPON, 4, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2), arg_i(a3)}); return (int32_t)r->i; }
NATIVE int HAS_SCRIPT_LOADED(const char *a0) { slot r[4]; call_n(r, F_HAS_SCRIPT_LOADED, 1, (slot[16]){arg_p(a0)}); return (int32_t)r->i; }
NATIVE int HAS_STREAMED_TEXTURE_DICT_LOADED(const char *a0) { slot r[4]; call_n(r, F_HAS_STREAMED_TEXTURE_DICT_LOADED, 1, (slot[16]){arg_p(a0)}); return (int32_t)r->i; }
NATIVE void INSTANTLY_FILL_PED_POPULATION(void) { slot r[4]; call_n(r, F_INSTANTLY_FILL_PED_POPULATION, 0, (slot[16]){{0}}); }
NATIVE int INVENTORY_GET_GUID_FROM_ITEMID(int a0, const void *a1, uint32_t a2, uint32_t a3, const void *a4) { slot r[4]; call_n(r, F_INVENTORY_GET_GUID_FROM_ITEMID, 5, (slot[16]){arg_i(a0), arg_p(a1), arg_u(a2), arg_u(a3), arg_p(a4)}); return (int32_t)r->i; }
NATIVE int IS_ENTITY_A_PED(int a0) { slot r[4]; call_n(r, F_IS_ENTITY_A_PED, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_ENTITY_A_VEHICLE(int a0) { slot r[4]; call_n(r, F_IS_ENTITY_A_VEHICLE, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_ENTITY_DEAD(int a0) { slot r[4]; call_n(r, F_IS_ENTITY_DEAD, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_ENTITY_IN_AIR(int a0, int a1) { slot r[4]; call_n(r, F_IS_ENTITY_IN_AIR, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int IS_INTERIOR_SCENE(void) { slot r[4]; call_n(r, F_IS_INTERIOR_SCENE, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int IS_MODEL_IN_CDIMAGE(uint32_t a0) { slot r[4]; call_n(r, F_IS_MODEL_IN_CDIMAGE, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_PAUSE_MENU_ACTIVE(void) { slot r[4]; call_n(r, F_IS_PAUSE_MENU_ACTIVE, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int IS_PED_ARMED(int a0, int a1) { slot r[4]; call_n(r, F_IS_PED_ARMED, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int IS_PED_HUMAN(int a0) { slot r[4]; call_n(r, F_IS_PED_HUMAN, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_IN_ANY_VEHICLE(int a0, int a1) { slot r[4]; call_n(r, F_IS_PED_IN_ANY_VEHICLE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int IS_PED_IN_COMBAT(int a0, int a1) { slot r[4]; call_n(r, F_IS_PED_IN_COMBAT, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int IS_PED_JUMPING(int a0) { slot r[4]; call_n(r, F_IS_PED_JUMPING, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_MALE(int a0) { slot r[4]; call_n(r, F_IS_PED_MALE, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_ON_MOUNT(int a0) { slot r[4]; call_n(r, F_IS_PED_ON_MOUNT, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_RAGDOLL(int a0) { slot r[4]; call_n(r, F_IS_PED_RAGDOLL, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_READY_TO_RENDER(int a0) { slot r[4]; call_n(r, F_IS_PED_READY_TO_RENDER, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_RELOADING(int a0) { slot r[4]; call_n(r, F_IS_PED_RELOADING, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_SHOOTING(int a0) { slot r[4]; call_n(r, F_IS_PED_SHOOTING, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PED_WEAPON_READY_TO_SHOOT(int a0) { slot r[4]; call_n(r, F_IS_PED_WEAPON_READY_TO_SHOOT, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_PLAYER_CONTROL_ON(int a0) { slot r[4]; call_n(r, F_IS_PLAYER_CONTROL_ON, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int IS_SCREEN_FADED_OUT(void) { slot r[4]; call_n(r, F_IS_SCREEN_FADED_OUT, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int IS_THIS_MODEL_A_TRAIN(uint32_t a0) { slot r[4]; call_n(r, F_IS_THIS_MODEL_A_TRAIN, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_WAYPOINT_ACTIVE(void) { slot r[4]; call_n(r, F_IS_WAYPOINT_ACTIVE, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int IS_WEAPON_BOW(uint32_t a0) { slot r[4]; call_n(r, F_IS_WEAPON_BOW, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_WEAPON_PISTOL(uint32_t a0) { slot r[4]; call_n(r, F_IS_WEAPON_PISTOL, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_WEAPON_REPEATER(uint32_t a0) { slot r[4]; call_n(r, F_IS_WEAPON_REPEATER, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_WEAPON_REVOLVER(uint32_t a0) { slot r[4]; call_n(r, F_IS_WEAPON_REVOLVER, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_WEAPON_RIFLE(uint32_t a0) { slot r[4]; call_n(r, F_IS_WEAPON_RIFLE, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_WEAPON_SHOTGUN(uint32_t a0) { slot r[4]; call_n(r, F_IS_WEAPON_SHOTGUN, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int IS_WEAPON_VALID(uint32_t a0) { slot r[4]; call_n(r, F_IS_WEAPON_VALID, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int ITEMDATABASE_FILLOUT_ITEM_INFO(uint32_t a0, const void *a1) { slot r[4]; call_n(r, F_ITEMDATABASE_FILLOUT_ITEM_INFO, 2, (slot[16]){arg_u(a0), arg_p(a1)}); return (int32_t)r->i; }
NATIVE int LAUNCH_UIAPP_BY_HASH(uint32_t a0) { slot r[4]; call_n(r, F_LAUNCH_UIAPP_BY_HASH, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int MAKE_PED_DROP_WEAPON(int a0, int a1, int a2, int a3, int a4) { slot r[4]; call_n(r, F_MAKE_PED_DROP_WEAPON, 5, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3), arg_i(a4)}); return (int32_t)r->i; }
NATIVE int NETWORK_IS_SESSION_STARTED(void) { slot r[4]; call_n(r, F_NETWORK_IS_SESSION_STARTED, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE void PAUSE_CLOCK(int a0, int a1) { slot r[4]; call_n(r, F_PAUSE_CLOCK, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE int PLACE_OBJECT_ON_GROUND_PROPERLY(int a0, int a1) { slot r[4]; call_n(r, F_PLACE_OBJECT_ON_GROUND_PROPERLY, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int PLAYER_ID(void) { slot r[4]; call_n(r, F_PLAYER_ID, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int PLAYER_PED_ID(void) { slot r[4]; call_n(r, F_PLAYER_PED_ID, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int PLAY_PED_AMBIENT_SPEECH_NATIVE(int a0, const void *a1) { slot r[4]; call_n(r, F_PLAY_PED_AMBIENT_SPEECH_NATIVE, 2, (slot[16]){arg_i(a0), arg_p(a1)}); return (int32_t)r->i; }
NATIVE void PLAY_SOUND_FRONTEND(const char *a0, const char *a1, int a2, int a3) { slot r[4]; call_n(r, F_PLAY_SOUND_FRONTEND, 4, (slot[16]){arg_p(a0), arg_p(a1), arg_i(a2), arg_i(a3)}); }
NATIVE void POPULATE_NOW(void) { slot r[4]; call_n(r, F_POPULATE_NOW, 0, (slot[16]){{0}}); }
NATIVE void REMOVE_ALL_PED_WEAPONS(int a0, int a1, int a2) { slot r[4]; call_n(r, F_REMOVE_ALL_PED_WEAPONS, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void REMOVE_DECALS_IN_RANGE(float a0, float a1, float a2, float a3) { slot r[4]; call_n(r, F_REMOVE_DECALS_IN_RANGE, 4, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_f(a3)}); }
NATIVE void REMOVE_PED_FROM_GROUP(int a0) { slot r[4]; call_n(r, F_REMOVE_PED_FROM_GROUP, 1, (slot[16]){arg_i(a0)}); }
NATIVE void REMOVE_TAG_FROM_META_PED(int a0, uint32_t a1, int a2) { slot r[4]; call_n(r, F_REMOVE_TAG_FROM_META_PED, 3, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2)}); }
NATIVE void RENDER_SCRIPT_CAMS(int a0, int a1, int a2, int a3, int a4, int a5) { slot r[4]; call_n(r, F_RENDER_SCRIPT_CAMS, 6, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3), arg_i(a4), arg_i(a5)}); }
NATIVE void REQUEST_ANIM_DICT(const char *a0) { slot r[4]; call_n(r, F_REQUEST_ANIM_DICT, 1, (slot[16]){arg_p(a0)}); }
NATIVE void REQUEST_MODEL(uint32_t a0, int a1) { slot r[4]; call_n(r, F_REQUEST_MODEL, 2, (slot[16]){arg_u(a0), arg_i(a1)}); }
NATIVE void REQUEST_NAMED_PTFX_ASSET(uint32_t a0) { slot r[4]; call_n(r, F_REQUEST_NAMED_PTFX_ASSET, 1, (slot[16]){arg_u(a0)}); }
NATIVE void REQUEST_SCRIPT(const char *a0) { slot r[4]; call_n(r, F_REQUEST_SCRIPT, 1, (slot[16]){arg_p(a0)}); }
NATIVE void REQUEST_STREAMED_TEXTURE_DICT(const char *a0, int a1) { slot r[4]; call_n(r, F_REQUEST_STREAMED_TEXTURE_DICT, 2, (slot[16]){arg_p(a0), arg_i(a1)}); }
NATIVE void RESTORE_PLAYER_STAMINA(int a0, float a1) { slot r[4]; call_n(r, F_RESTORE_PLAYER_STAMINA, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void RESURRECT_PED(int a0) { slot r[4]; call_n(r, F_RESURRECT_PED, 1, (slot[16]){arg_i(a0)}); }
NATIVE void REVIVE_INJURED_PED(int a0) { slot r[4]; call_n(r, F_REVIVE_INJURED_PED, 1, (slot[16]){arg_i(a0)}); }
NATIVE void SET_ANIMAL_TUNING_BOOL_PARAM(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_ANIMAL_TUNING_BOOL_PARAM, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_ATTRIBUTE_BASE_RANK(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_ATTRIBUTE_BASE_RANK, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_AUDIO_FLAG(const char *a0, int a1) { slot r[4]; call_n(r, F_SET_AUDIO_FLAG, 2, (slot[16]){arg_p(a0), arg_i(a1)}); }
NATIVE void SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(int a0, int a1) { slot r[4]; call_n(r, F_SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_BOUNTY(int a0, int a1) { slot r[4]; call_n(r, F_SET_BOUNTY, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_CAM_ACTIVE(int a0, int a1) { slot r[4]; call_n(r, F_SET_CAM_ACTIVE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_CAM_COORD(int a0, float a1, float a2, float a3) { slot r[4]; call_n(r, F_SET_CAM_COORD, 4, (slot[16]){arg_i(a0), arg_f(a1), arg_f(a2), arg_f(a3)}); }
NATIVE void SET_CAM_FOV(int a0, float a1) { slot r[4]; call_n(r, F_SET_CAM_FOV, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_CAM_ROT(int a0, float a1, float a2, float a3, int a4) { slot r[4]; call_n(r, F_SET_CAM_ROT, 5, (slot[16]){arg_i(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4)}); }
NATIVE void SET_CLOCK_DATE(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_CLOCK_DATE, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_CLOCK_TIME(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_CLOCK_TIME, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_ENTITY_ALPHA(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_ENTITY_ALPHA, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_ENTITY_AS_MISSION_ENTITY(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_ENTITY_AS_MISSION_ENTITY, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_ENTITY_CAN_BE_DAMAGED(int a0, int a1) { slot r[4]; call_n(r, F_SET_ENTITY_CAN_BE_DAMAGED, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_ENTITY_COLLISION(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_ENTITY_COLLISION, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_ENTITY_COORDS_NO_OFFSET(int a0, float a1, float a2, float a3, int a4, int a5, int a6) { slot r[4]; call_n(r, F_SET_ENTITY_COORDS_NO_OFFSET, 7, (slot[16]){arg_i(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4), arg_i(a5), arg_i(a6)}); }
NATIVE void SET_ENTITY_HAS_GRAVITY(int a0, int a1) { slot r[4]; call_n(r, F_SET_ENTITY_HAS_GRAVITY, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_ENTITY_HEADING(int a0, float a1) { slot r[4]; call_n(r, F_SET_ENTITY_HEADING, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_ENTITY_HEALTH(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_ENTITY_HEALTH, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_ENTITY_INVINCIBLE(int a0, int a1) { slot r[4]; call_n(r, F_SET_ENTITY_INVINCIBLE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_ENTITY_LOD_DIST(int a0, int a1) { slot r[4]; call_n(r, F_SET_ENTITY_LOD_DIST, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_ENTITY_ROTATION(int a0, float a1, float a2, float a3, int a4, int a5) { slot r[4]; call_n(r, F_SET_ENTITY_ROTATION, 6, (slot[16]){arg_i(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4), arg_i(a5)}); }
NATIVE void SET_ENTITY_VELOCITY(int a0, float a1, float a2, float a3) { slot r[4]; call_n(r, F_SET_ENTITY_VELOCITY, 4, (slot[16]){arg_i(a0), arg_f(a1), arg_f(a2), arg_f(a3)}); }
NATIVE void SET_ENTITY_VISIBLE(int a0, int a1) { slot r[4]; call_n(r, F_SET_ENTITY_VISIBLE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_EVERYONE_IGNORE_PLAYER(int a0, int a1) { slot r[4]; call_n(r, F_SET_EVERYONE_IGNORE_PLAYER, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_FACIAL_IDLE_ANIM_OVERRIDE(int a0, const char *a1, const char *a2) { slot r[4]; call_n(r, F_SET_FACIAL_IDLE_ANIM_OVERRIDE, 3, (slot[16]){arg_i(a0), arg_p(a1), arg_p(a2)}); }
NATIVE void SET_GAMEPLAY_CAM_MAX_MOTION_BLUR_STRENGTH_THIS_UPDATE(float a0) { slot r[4]; call_n(r, F_SET_GAMEPLAY_CAM_MAX_MOTION_BLUR_STRENGTH_THIS_UPDATE, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE(float a0) { slot r[4]; call_n(r, F_SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_GROUP_SEPARATION_RANGE(int a0, float a1) { slot r[4]; call_n(r, F_SET_GROUP_SEPARATION_RANGE, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_MODEL_AS_NO_LONGER_NEEDED(uint32_t a0) { slot r[4]; call_n(r, F_SET_MODEL_AS_NO_LONGER_NEEDED, 1, (slot[16]){arg_u(a0)}); }
NATIVE void SET_PED_ACCURACY(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_ACCURACY, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_AS_GROUP_LEADER(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_AS_GROUP_LEADER, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_PED_AS_GROUP_MEMBER(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_AS_GROUP_MEMBER, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_CAN_RAGDOLL(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_CAN_RAGDOLL, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_CAN_TELEPORT_TO_GROUP_LEADER, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_PED_CAPSULE(int a0, float a1) { slot r[4]; call_n(r, F_SET_PED_CAPSULE, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_PED_COMBAT_ABILITY(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_COMBAT_ABILITY, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_COMBAT_ATTRIBUTES(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_COMBAT_ATTRIBUTES, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_PED_COMBAT_MOVEMENT(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_COMBAT_MOVEMENT, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_CONFIG_FLAG(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_CONFIG_FLAG, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_PED_FIRING_PATTERN(int a0, uint32_t a1) { slot r[4]; call_n(r, F_SET_PED_FIRING_PATTERN, 2, (slot[16]){arg_i(a0), arg_u(a1)}); }
NATIVE void SET_PED_INFINITE_AMMO(int a0, int a1, uint32_t a2) { slot r[4]; call_n(r, F_SET_PED_INFINITE_AMMO, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_u(a2)}); }
NATIVE void SET_PED_INTO_VEHICLE(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_INTO_VEHICLE, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_PED_IS_DRUNK(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_IS_DRUNK, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_KEEP_TASK(int a0, int a1) { slot r[4]; call_n(r, F_SET_PED_KEEP_TASK, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PED_MAX_MOVE_BLEND_RATIO(int a0, float a1) { slot r[4]; call_n(r, F_SET_PED_MAX_MOVE_BLEND_RATIO, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_PED_ONTO_MOUNT(int a0, int a1, int a2, int a3) { slot r[4]; call_n(r, F_SET_PED_ONTO_MOUNT, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3)}); }
NATIVE void SET_PED_OWNS_ANIMAL(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_OWNS_ANIMAL, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_PED_RAGDOLL_ON_COLLISION(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_RAGDOLL_ON_COLLISION, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void SET_PED_RELATIONSHIP_GROUP_HASH(int a0, uint32_t a1) { slot r[4]; call_n(r, F_SET_PED_RELATIONSHIP_GROUP_HASH, 2, (slot[16]){arg_i(a0), arg_u(a1)}); }
NATIVE void SET_PED_RESET_FLAG(int a0, int a1, int a2) { slot r[4]; call_n(r, F_SET_PED_RESET_FLAG, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE int SET_PED_TO_RAGDOLL(int a0, int a1, int a2, int a3, int a4, int a5, const char *a6) { slot r[4]; call_n(r, F_SET_PED_TO_RAGDOLL, 7, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3), arg_i(a4), arg_i(a5), arg_p(a6)}); return (int32_t)r->i; }
NATIVE void SET_PLAYER_INVINCIBLE(int a0, int a1) { slot r[4]; call_n(r, F_SET_PLAYER_INVINCIBLE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(int a0, float a1) { slot r[4]; call_n(r, F_SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_PLAYER_MODEL(int a0, uint32_t a1, int a2) { slot r[4]; call_n(r, F_SET_PLAYER_MODEL, 3, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2)}); }
NATIVE void SET_PLAYER_NOISE_MULTIPLIER(int a0, float a1) { slot r[4]; call_n(r, F_SET_PLAYER_NOISE_MULTIPLIER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_PLAYER_SNEAKING_NOISE_MULTIPLIER(int a0, float a1) { slot r[4]; call_n(r, F_SET_PLAYER_SNEAKING_NOISE_MULTIPLIER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_PLAYER_TARGETING_MODE(int a0) { slot r[4]; call_n(r, F_SET_PLAYER_TARGETING_MODE, 1, (slot[16]){arg_i(a0)}); }
NATIVE void SET_PLAYER_WEAPON_DAMAGE_MODIFIER(int a0, float a1) { slot r[4]; call_n(r, F_SET_PLAYER_WEAPON_DAMAGE_MODIFIER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_PLAYER_WEAPON_DEFENSE_MODIFIER(int a0, float a1) { slot r[4]; call_n(r, F_SET_PLAYER_WEAPON_DEFENSE_MODIFIER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_RAIN(float a0) { slot r[4]; call_n(r, F_SET_RAIN, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME(float a0) { slot r[4]; call_n(r, F_SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_SCRIPT_AS_NO_LONGER_NEEDED(const char *a0) { slot r[4]; call_n(r, F_SET_SCRIPT_AS_NO_LONGER_NEEDED, 1, (slot[16]){arg_p(a0)}); }
NATIVE void SET_STREAMED_TEXTURE_DICT_AS_NO_LONGER_NEEDED(const char *a0) { slot r[4]; call_n(r, F_SET_STREAMED_TEXTURE_DICT_AS_NO_LONGER_NEEDED, 1, (slot[16]){arg_p(a0)}); }
NATIVE void SET_SUPER_JUMP_THIS_FRAME(int a0) { slot r[4]; call_n(r, F_SET_SUPER_JUMP_THIS_FRAME, 1, (slot[16]){arg_i(a0)}); }
NATIVE void SET_SWIM_MULTIPLIER_FOR_PLAYER(int a0, float a1) { slot r[4]; call_n(r, F_SET_SWIM_MULTIPLIER_FOR_PLAYER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_THIRD_PERSON_CAM_ORBIT_DISTANCE_LIMITS_THIS_UPDATE(float a0, float a1) { slot r[4]; call_n(r, F_SET_THIRD_PERSON_CAM_ORBIT_DISTANCE_LIMITS_THIS_UPDATE, 2, (slot[16]){arg_f(a0), arg_f(a1)}); }
NATIVE void SET_TIMECYCLE_MODIFIER(const char *a0) { slot r[4]; call_n(r, F_SET_TIMECYCLE_MODIFIER, 1, (slot[16]){arg_p(a0)}); }
NATIVE void SET_TIMECYCLE_MODIFIER_STRENGTH(float a0) { slot r[4]; call_n(r, F_SET_TIMECYCLE_MODIFIER_STRENGTH, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_TIME_SCALE(float a0) { slot r[4]; call_n(r, F_SET_TIME_SCALE, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_TRAIN_CRUISE_SPEED(int a0, float a1) { slot r[4]; call_n(r, F_SET_TRAIN_CRUISE_SPEED, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_TRAIN_SPEED(int a0, float a1) { slot r[4]; call_n(r, F_SET_TRAIN_SPEED, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_VEHICLE_CAN_BREAK(int a0, int a1) { slot r[4]; call_n(r, F_SET_VEHICLE_CAN_BREAK, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(float a0) { slot r[4]; call_n(r, F_SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE(int a0, int a1) { slot r[4]; call_n(r, F_SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_VEHICLE_FIXED(int a0) { slot r[4]; call_n(r, F_SET_VEHICLE_FIXED, 1, (slot[16]){arg_i(a0)}); }
NATIVE void SET_VEHICLE_FORWARD_SPEED(int a0, float a1) { slot r[4]; call_n(r, F_SET_VEHICLE_FORWARD_SPEED, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void SET_VEHICLE_HAS_STRONG_AXLES(int a0, int a1) { slot r[4]; call_n(r, F_SET_VEHICLE_HAS_STRONG_AXLES, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE int SET_VEHICLE_ON_GROUND_PROPERLY(int a0, int a1) { slot r[4]; call_n(r, F_SET_VEHICLE_ON_GROUND_PROPERLY, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE void SET_VEHICLE_WHEELS_CAN_BREAK(int a0, int a1) { slot r[4]; call_n(r, F_SET_VEHICLE_WHEELS_CAN_BREAK, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_WANTED_LEVEL_MULTIPLIER(float a0) { slot r[4]; call_n(r, F_SET_WANTED_LEVEL_MULTIPLIER, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SET_WANTED_SCORE(int a0, int a1) { slot r[4]; call_n(r, F_SET_WANTED_SCORE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void SET_WEATHER_TYPE(uint32_t a0, int a1, int a2, int a3, float a4, int a5) { slot r[4]; call_n(r, F_SET_WEATHER_TYPE, 6, (slot[16]){arg_u(a0), arg_i(a1), arg_i(a2), arg_i(a3), arg_f(a4), arg_i(a5)}); }
NATIVE void SET_WIND_SPEED(float a0) { slot r[4]; call_n(r, F_SET_WIND_SPEED, 1, (slot[16]){arg_f(a0)}); }
NATIVE void SHAKE_GAMEPLAY_CAM(const char *a0, float a1) { slot r[4]; call_n(r, F_SHAKE_GAMEPLAY_CAM, 2, (slot[16]){arg_p(a0), arg_f(a1)}); }
NATIVE void SHOOT_SINGLE_BULLET_BETWEEN_COORDS(float a0, float a1, float a2, float a3, float a4, float a5, int a6, int a7, uint32_t a8, int a9, int a10, int a11, float a12, int a13) { slot r[4]; call_n(r, F_SHOOT_SINGLE_BULLET_BETWEEN_COORDS, 14, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_f(a5), arg_i(a6), arg_i(a7), arg_u(a8), arg_i(a9), arg_i(a10), arg_i(a11), arg_f(a12), arg_i(a13)}); }
NATIVE void START_ENTITY_FIRE(int a0, float a1, int a2, int a3) { slot r[4]; call_n(r, F_START_ENTITY_FIRE, 4, (slot[16]){arg_i(a0), arg_f(a1), arg_i(a2), arg_i(a3)}); }
NATIVE int START_NEW_SCRIPT(const char *a0, int a1) { slot r[4]; call_n(r, F_START_NEW_SCRIPT, 2, (slot[16]){arg_p(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE int START_PARTICLE_FX_NON_LOOPED_ON_ENTITY(const char *a0, int a1, float a2, float a3, float a4, float a5, float a6, float a7, float a8, int a9, int a10, int a11) { slot r[4]; call_n(r, F_START_PARTICLE_FX_NON_LOOPED_ON_ENTITY, 12, (slot[16]){arg_p(a0), arg_i(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_f(a5), arg_f(a6), arg_f(a7), arg_f(a8), arg_i(a9), arg_i(a10), arg_i(a11)}); return (int32_t)r->i; }
NATIVE int STAT_ID_SET_INT(const void *a0, int a1, int a2) { slot r[4]; call_n(r, F_STAT_ID_SET_INT, 3, (slot[16]){arg_p(a0), arg_i(a1), arg_i(a2)}); return (int32_t)r->i; }
NATIVE void STOP_CURRENT_PLAYING_AMBIENT_SPEECH(int a0, int a1) { slot r[4]; call_n(r, F_STOP_CURRENT_PLAYING_AMBIENT_SPEECH, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void STOP_GAMEPLAY_CAM_SHAKING(int a0) { slot r[4]; call_n(r, F_STOP_GAMEPLAY_CAM_SHAKING, 1, (slot[16]){arg_i(a0)}); }
NATIVE void SUPPRESS_SHOCKING_EVENTS_NEXT_FRAME(void) { slot r[4]; call_n(r, F_SUPPRESS_SHOCKING_EVENTS_NEXT_FRAME, 0, (slot[16]){{0}}); }
NATIVE void TASK_COMBAT_PED(int a0, int a1, int a2, int a3) { slot r[4]; call_n(r, F_TASK_COMBAT_PED, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3)}); }
NATIVE void TASK_COWER(int a0, int a1, int a2, const char *a3) { slot r[4]; call_n(r, F_TASK_COWER, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_p(a3)}); }
NATIVE void TASK_GO_TO_ENTITY(int a0, int a1, int a2, float a3, float a4, float a5, int a6) { slot r[4]; call_n(r, F_TASK_GO_TO_ENTITY, 7, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_f(a3), arg_f(a4), arg_f(a5), arg_i(a6)}); }
NATIVE void TASK_HANDS_UP(int a0, int a1, int a2, int a3, int a4) { slot r[4]; call_n(r, F_TASK_HANDS_UP, 5, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3), arg_i(a4)}); }
NATIVE void TASK_KNOCKED_OUT_AND_HOGTIED(int a0, float a1, int a2) { slot r[4]; call_n(r, F_TASK_KNOCKED_OUT_AND_HOGTIED, 3, (slot[16]){arg_i(a0), arg_f(a1), arg_i(a2)}); }
NATIVE void TASK_PLAY_EMOTE_WITH_HASH(int a0, int a1, int a2, uint32_t a3, int a4, int a5, int a6, int a7, int a8) { slot r[4]; call_n(r, F_TASK_PLAY_EMOTE_WITH_HASH, 9, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_u(a3), arg_i(a4), arg_i(a5), arg_i(a6), arg_i(a7), arg_i(a8)}); }
NATIVE void TASK_SMART_FLEE_PED(int a0, int a1, float a2, int a3, int a4, float a5, int a6) { slot r[4]; call_n(r, F_TASK_SMART_FLEE_PED, 7, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2), arg_i(a3), arg_i(a4), arg_f(a5), arg_i(a6)}); }
NATIVE void TASK_STAND_STILL(int a0, int a1) { slot r[4]; call_n(r, F_TASK_STAND_STILL, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void TASK_START_SCENARIO_IN_PLACE_HASH(int a0, uint32_t a1, int a2, int a3, uint32_t a4, float a5, int a6) { slot r[4]; call_n(r, F_TASK_START_SCENARIO_IN_PLACE_HASH, 7, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2), arg_i(a3), arg_u(a4), arg_f(a5), arg_i(a6)}); }
NATIVE void TASK_VEHICLE_DRIVE_TO_COORD(int a0, int a1, float a2, float a3, float a4, float a5, int a6, uint32_t a7, int a8, float a9, float a10) { slot r[4]; call_n(r, F_TASK_VEHICLE_DRIVE_TO_COORD, 11, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_f(a5), arg_i(a6), arg_u(a7), arg_i(a8), arg_f(a9), arg_f(a10)}); }
NATIVE void TASK_WANDER_STANDARD(int a0, float a1, int a2) { slot r[4]; call_n(r, F_TASK_WANDER_STANDARD, 3, (slot[16]){arg_i(a0), arg_f(a1), arg_i(a2)}); }
NATIVE int TEST_VERTICAL_PROBE_AGAINST_ALL_WATER(float a0, float a1, float a2, int a3, const void *a4) { slot r[4]; call_n(r, F_TEST_VERTICAL_PROBE_AGAINST_ALL_WATER, 5, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_i(a3), arg_p(a4)}); return (int32_t)r->i; }
NATIVE void UNLOCK_SET_UNLOCKED(uint32_t a0, int a1) { slot r[4]; call_n(r, F_UNLOCK_SET_UNLOCKED, 2, (slot[16]){arg_u(a0), arg_i(a1)}); }
NATIVE void UNLOCK_SET_VISIBLE(uint32_t a0, int a1) { slot r[4]; call_n(r, F_UNLOCK_SET_VISIBLE, 2, (slot[16]){arg_u(a0), arg_i(a1)}); }
NATIVE void UPDATE_LIGHTS_ON_ENTITY(int a0) { slot r[4]; call_n(r, F_UPDATE_LIGHTS_ON_ENTITY, 1, (slot[16]){arg_i(a0)}); }
NATIVE void USE_PARTICLE_FX_ASSET(const char *a0) { slot r[4]; call_n(r, F_USE_PARTICLE_FX_ASSET, 1, (slot[16]){arg_p(a0)}); }
NATIVE const char *VAR_STRING(int a0, int a1) { slot r[4]; call_n(r, F_VAR_STRING, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return r->p; }
NATIVE void _ADD_AMMO_TO_PED_BY_TYPE(int a0, uint32_t a1, int a2, uint32_t a3) { slot r[4]; call_n(r, F__ADD_AMMO_TO_PED_BY_TYPE, 4, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2), arg_u(a3)}); }
NATIVE void _ANIMPOSTFX_SET_STRENGTH(const char *a0, float a1) { slot r[4]; call_n(r, F__ANIMPOSTFX_SET_STRENGTH, 2, (slot[16]){arg_p(a0), arg_f(a1)}); }
NATIVE void _APPLY_SHOP_ITEM_TO_PED(int a0, uint32_t a1, int a2, int a3, int a4) { slot r[4]; call_n(r, F__APPLY_SHOP_ITEM_TO_PED, 5, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2), arg_i(a3), arg_i(a4)}); }
NATIVE void _BG_DISPLAY_TEXT(const char *a0, float a1, float a2) { slot r[4]; call_n(r, F__BG_DISPLAY_TEXT, 3, (slot[16]){arg_p(a0), arg_f(a1), arg_f(a2)}); }
NATIVE void _CLEAR_ACTIVE_ANIMAL_OWNER(int a0, int a1) { slot r[4]; call_n(r, F__CLEAR_ACTIVE_ANIMAL_OWNER, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _CLEAR_PED_DESIRED_LOCO_MOTION_TYPE(int a0) { slot r[4]; call_n(r, F__CLEAR_PED_DESIRED_LOCO_MOTION_TYPE, 1, (slot[16]){arg_i(a0)}); }
NATIVE int _CREATE_MISSION_TRAIN(uint32_t a0, float a1, float a2, float a3, int a4, int a5, int a6, int a7) { slot r[4]; call_n(r, F__CREATE_MISSION_TRAIN, 8, (slot[16]){arg_u(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4), arg_i(a5), arg_i(a6), arg_i(a7)}); return (int32_t)r->i; }
NATIVE int _DATABINDING_GET_DATA_CONTAINER_FROM_PATH(const char *a0) { slot r[4]; call_n(r, F__DATABINDING_GET_DATA_CONTAINER_FROM_PATH, 1, (slot[16]){arg_p(a0)}); return (int32_t)r->i; }
NATIVE void _DATABINDING_WRITE_DATA_BOOL(int a0, int a1) { slot r[4]; call_n(r, F__DATABINDING_WRITE_DATA_BOOL, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _DATABINDING_WRITE_DATA_INT(int a0, int a1) { slot r[4]; call_n(r, F__DATABINDING_WRITE_DATA_INT, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _DATABINDING_WRITE_DATA_STRING(int a0, const char *a1) { slot r[4]; call_n(r, F__DATABINDING_WRITE_DATA_STRING, 2, (slot[16]){arg_i(a0), arg_p(a1)}); }
NATIVE void _DISABLE_FAR_ARTIFICIAL_LIGHTS(int a0) { slot r[4]; call_n(r, F__DISABLE_FAR_ARTIFICIAL_LIGHTS, 1, (slot[16]){arg_i(a0)}); }
NATIVE void _DISABLE_GUARD_ZONE(const char *a0) { slot r[4]; call_n(r, F__DISABLE_GUARD_ZONE, 1, (slot[16]){arg_p(a0)}); }
NATIVE void _DRAW_MARKER(uint32_t a0, float a1, float a2, float a3, float a4, float a5, float a6, float a7, float a8, float a9, float a10, float a11, float a12, int a13, int a14, int a15, int a16, int a17, int a18, int a19, int a20, const char *a21, const char *a22, int a23) { slot r[4]; call_n(r, F__DRAW_MARKER, 24, (slot[26]){arg_u(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_f(a4), arg_f(a5), arg_f(a6), arg_f(a7), arg_f(a8), arg_f(a9), arg_f(a10), arg_f(a11), arg_f(a12), arg_i(a13), arg_i(a14), arg_i(a15), arg_i(a16), arg_i(a17), arg_i(a18), arg_i(a19), arg_i(a20), arg_p(a21), arg_p(a22), arg_i(a23)}); }
NATIVE void _ENABLE_ATTRIBUTE_CORE_OVERPOWER(int a0, int a1, float a2, int a3) { slot r[4]; call_n(r, F__ENABLE_ATTRIBUTE_CORE_OVERPOWER, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2), arg_i(a3)}); }
NATIVE void _ENABLE_HUD_CONTEXT(uint32_t a0) { slot r[4]; call_n(r, F__ENABLE_HUD_CONTEXT, 1, (slot[16]){arg_u(a0)}); }
NATIVE void _EQUIP_META_PED_OUTFIT(int a0, uint32_t a1) { slot r[4]; call_n(r, F__EQUIP_META_PED_OUTFIT, 2, (slot[16]){arg_i(a0), arg_u(a1)}); }
NATIVE void _EQUIP_META_PED_OUTFIT_PRESET(int a0, int a1, int a2) { slot r[4]; call_n(r, F__EQUIP_META_PED_OUTFIT_PRESET, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void _FORCE_LAW_ON_LOCAL_PLAYER_IMMEDIATELY(void) { slot r[4]; call_n(r, F__FORCE_LAW_ON_LOCAL_PLAYER_IMMEDIATELY, 0, (slot[16]){{0}}); }
NATIVE void _FORCE_LIGHTNING_FLASH_AT_COORDS(float a0, float a1, float a2, float a3) { slot r[4]; call_n(r, F__FORCE_LIGHTNING_FLASH_AT_COORDS, 4, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_f(a3)}); }
NATIVE int _GET_ATTRIBUTE_CORE_VALUE(int a0, int a1) { slot r[4]; call_n(r, F__GET_ATTRIBUTE_CORE_VALUE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE uint32_t _GET_DEFAULT_ITEM_SLOT_INFO(uint32_t a0, uint32_t a1) { slot r[4]; call_n(r, F__GET_DEFAULT_ITEM_SLOT_INFO, 2, (slot[16]){arg_u(a0), arg_u(a1)}); return (uint32_t)r->u; }
NATIVE int _GET_ENTITIES_NEAR_POINT(float a0, float a1, float a2, float a3, int a4, int a5) { slot r[4]; call_n(r, F__GET_ENTITIES_NEAR_POINT, 6, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2), arg_f(a3), arg_i(a4), arg_i(a5)}); return (int32_t)r->i; }
NATIVE int _GET_LAST_MOUNT(int a0) { slot r[4]; call_n(r, F__GET_LAST_MOUNT, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int _GET_NUM_CARS_FROM_TRAIN_CONFIG(uint32_t a0) { slot r[4]; call_n(r, F__GET_NUM_CARS_FROM_TRAIN_CONFIG, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int _GET_NUM_DRAFT_VEHICLE_HARNESS_PED(uint32_t a0) { slot r[4]; call_n(r, F__GET_NUM_DRAFT_VEHICLE_HARNESS_PED, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int _GET_PED_IN_DRAFT_HARNESS(int a0, int a1) { slot r[4]; call_n(r, F__GET_PED_IN_DRAFT_HARNESS, 2, (slot[16]){arg_i(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE float _GET_TEMPERATURE_AT_COORDS(float a0, float a1, float a2) { slot r[4]; call_n(r, F__GET_TEMPERATURE_AT_COORDS, 3, (slot[16]){arg_f(a0), arg_f(a1), arg_f(a2)}); return r->f; }
NATIVE uint32_t _GET_TRAIN_MODEL_FROM_TRAIN_CONFIG_BY_CAR_INDEX(uint32_t a0, int a1) { slot r[4]; call_n(r, F__GET_TRAIN_MODEL_FROM_TRAIN_CONFIG_BY_CAR_INDEX, 2, (slot[16]){arg_u(a0), arg_i(a1)}); return (uint32_t)r->u; }
NATIVE vec3 _GET_WAYPOINT_COORDS(void) { slot r[4]; call_n(r, F__GET_WAYPOINT_COORDS, 0, (slot[16]){{0}}); return (vec3){r[0].f, r[1].f, r[2].f}; }
NATIVE uint32_t _GET_WEAPON_UNLOCK(uint32_t a0) { slot r[4]; call_n(r, F__GET_WEAPON_UNLOCK, 1, (slot[16]){arg_u(a0)}); return (uint32_t)r->u; }
NATIVE void _GIVE_WEAPON_COMPONENT_TO_ENTITY(int a0, uint32_t a1, uint32_t a2, int a3) { slot r[4]; call_n(r, F__GIVE_WEAPON_COMPONENT_TO_ENTITY, 4, (slot[16]){arg_i(a0), arg_u(a1), arg_u(a2), arg_i(a3)}); }
NATIVE int _INVENTORY_ADD_ITEM_WITH_GUID(int a0, const void *a1, const void *a2, uint32_t a3, uint32_t a4, int a5, uint32_t a6) { slot r[4]; call_n(r, F__INVENTORY_ADD_ITEM_WITH_GUID, 7, (slot[16]){arg_i(a0), arg_p(a1), arg_p(a2), arg_u(a3), arg_u(a4), arg_i(a5), arg_u(a6)}); return (int32_t)r->i; }
NATIVE int _INVENTORY_FITS_SLOT_ID(uint32_t a0, uint32_t a1) { slot r[4]; call_n(r, F__INVENTORY_FITS_SLOT_ID, 2, (slot[16]){arg_u(a0), arg_u(a1)}); return (int32_t)r->i; }
NATIVE int _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(int a0, uint32_t a1, int a2) { slot r[4]; call_n(r, F__INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID, 3, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2)}); return (int32_t)r->i; }
NATIVE int _INVENTORY_IS_GUID_VALID(const void *a0) { slot r[4]; call_n(r, F__INVENTORY_IS_GUID_VALID, 1, (slot[16]){arg_p(a0)}); return (int32_t)r->i; }
NATIVE int _INVENTORY_IS_USING_BACKUP_INVENTORY(void) { slot r[4]; call_n(r, F__INVENTORY_IS_USING_BACKUP_INVENTORY, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int _INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID(int a0, uint32_t a1, int a2, uint32_t a3) { slot r[4]; call_n(r, F__INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID, 4, (slot[16]){arg_i(a0), arg_u(a1), arg_i(a2), arg_u(a3)}); return (int32_t)r->i; }
NATIVE int _IS_SPECIAL_ABILITY_ACTIVE(int a0) { slot r[4]; call_n(r, F__IS_SPECIAL_ABILITY_ACTIVE, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int _IS_THIS_MODEL_A_DRAFT_VEHICLE(uint32_t a0) { slot r[4]; call_n(r, F__IS_THIS_MODEL_A_DRAFT_VEHICLE, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int _IS_THIS_MODEL_A_HORSE(uint32_t a0) { slot r[4]; call_n(r, F__IS_THIS_MODEL_A_HORSE, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int _IS_WEAPON_LASSO(uint32_t a0) { slot r[4]; call_n(r, F__IS_WEAPON_LASSO, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int _IS_WEAPON_SNIPER(uint32_t a0) { slot r[4]; call_n(r, F__IS_WEAPON_SNIPER, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE int _ITEMDATABASE_IS_KEY_VALID(uint32_t a0, int a1) { slot r[4]; call_n(r, F__ITEMDATABASE_IS_KEY_VALID, 2, (slot[16]){arg_u(a0), arg_i(a1)}); return (int32_t)r->i; }
NATIVE void _MAP_DISCOVER_REGION(uint32_t a0) { slot r[4]; call_n(r, F__MAP_DISCOVER_REGION, 1, (slot[16]){arg_u(a0)}); }
NATIVE int _MAP_IS_DISCOVERY_ACTIVE(uint32_t a0) { slot r[4]; call_n(r, F__MAP_IS_DISCOVERY_ACTIVE, 1, (slot[16]){arg_u(a0)}); return (int32_t)r->i; }
NATIVE void _MODIFY_INFINITE_TRAIL_VISION(int a0, int a1) { slot r[4]; call_n(r, F__MODIFY_INFINITE_TRAIL_VISION, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE int _MONEY_DECREMENT_CASH_BALANCE(int a0) { slot r[4]; call_n(r, F__MONEY_DECREMENT_CASH_BALANCE, 1, (slot[16]){arg_i(a0)}); return (int32_t)r->i; }
NATIVE int _MONEY_GET_CASH_BALANCE(void) { slot r[4]; call_n(r, F__MONEY_GET_CASH_BALANCE, 0, (slot[16]){{0}}); return (int32_t)r->i; }
NATIVE int _MONEY_INCREMENT_CASH_BALANCE(int a0, uint32_t a1) { slot r[4]; call_n(r, F__MONEY_INCREMENT_CASH_BALANCE, 2, (slot[16]){arg_i(a0), arg_u(a1)}); return (int32_t)r->i; }
NATIVE void _RESTORE_PED_STAMINA(int a0, float a1) { slot r[4]; call_n(r, F__RESTORE_PED_STAMINA, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void _REVEAL_MINIMAP_FOW(uint32_t a0) { slot r[4]; call_n(r, F__REVEAL_MINIMAP_FOW, 1, (slot[16]){arg_u(a0)}); }
NATIVE void _SET_ALLOW_DUAL_WIELD(int a0, int a1) { slot r[4]; call_n(r, F__SET_ALLOW_DUAL_WIELD, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_AMBIENT_PED_DENSITY_MULTIPLIER_THIS_FRAME(float a0) { slot r[4]; call_n(r, F__SET_AMBIENT_PED_DENSITY_MULTIPLIER_THIS_FRAME, 1, (slot[16]){arg_f(a0)}); }
NATIVE void _SET_ANIMAL_IS_WILD(int a0, int a1) { slot r[4]; call_n(r, F__SET_ANIMAL_IS_WILD, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_ATTRIBUTE_CORE_VALUE(int a0, int a1, int a2) { slot r[4]; call_n(r, F__SET_ATTRIBUTE_CORE_VALUE, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void _SET_BOUNTY_HUNTER_PURSUIT_CLEARED(void) { slot r[4]; call_n(r, F__SET_BOUNTY_HUNTER_PURSUIT_CLEARED, 0, (slot[16]){{0}}); }
NATIVE void _SET_CHAR_EXPRESSION(int a0, int a1, float a2) { slot r[4]; call_n(r, F__SET_CHAR_EXPRESSION, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2)}); }
NATIVE void _SET_DISABLE_PLAYER_WANTED_LEVEL(int a0, int a1) { slot r[4]; call_n(r, F__SET_DISABLE_PLAYER_WANTED_LEVEL, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_DRAFT_VEHICLE_ANIMALS_CAN_DETACH(int a0, int a1) { slot r[4]; call_n(r, F__SET_DRAFT_VEHICLE_ANIMALS_CAN_DETACH, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_DRAFT_VEHICLE_YOKE_CAN_BREAK(int a0, int a1) { slot r[4]; call_n(r, F__SET_DRAFT_VEHICLE_YOKE_CAN_BREAK, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_FORCE_CURRENT_WEAPON_INTO_COCKED_STATE(int a0, int a1) { slot r[4]; call_n(r, F__SET_FORCE_CURRENT_WEAPON_INTO_COCKED_STATE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_GUARMA_WORLDHORIZON_ACTIVE(int a0) { slot r[4]; call_n(r, F__SET_GUARMA_WORLDHORIZON_ACTIVE, 1, (slot[16]){arg_i(a0)}); }
NATIVE void _SET_LAW_DISABLED(int a0) { slot r[4]; call_n(r, F__SET_LAW_DISABLED, 1, (slot[16]){arg_i(a0)}); }
NATIVE void _SET_LIGHTS_COLOR_FOR_ENTITY(int a0, int a1, int a2, int a3) { slot r[4]; call_n(r, F__SET_LIGHTS_COLOR_FOR_ENTITY, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3)}); }
NATIVE void _SET_MOUNT_BONDING_LEVEL(int a0, int a1) { slot r[4]; call_n(r, F__SET_MOUNT_BONDING_LEVEL, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_OVERRIDE_WEATHER(uint32_t a0) { slot r[4]; call_n(r, F__SET_OVERRIDE_WEATHER, 1, (slot[16]){arg_u(a0)}); }
NATIVE void _SET_PED_ANIMAL_DETECTION_MODIFIER(int a0, float a1) { slot r[4]; call_n(r, F__SET_PED_ANIMAL_DETECTION_MODIFIER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void _SET_PED_AS_SADDLE_HORSE_FOR_PLAYER(int a0, int a1) { slot r[4]; call_n(r, F__SET_PED_AS_SADDLE_HORSE_FOR_PLAYER, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_PED_DAMAGE_CLEANLINESS(int a0, int a1) { slot r[4]; call_n(r, F__SET_PED_DAMAGE_CLEANLINESS, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_PED_DESIRED_LOCO_FOR_MODEL(int a0, const char *a1) { slot r[4]; call_n(r, F__SET_PED_DESIRED_LOCO_FOR_MODEL, 2, (slot[16]){arg_i(a0), arg_p(a1)}); }
NATIVE void _SET_PED_DESIRED_LOCO_MOTION_TYPE(int a0, const char *a1) { slot r[4]; call_n(r, F__SET_PED_DESIRED_LOCO_MOTION_TYPE, 2, (slot[16]){arg_i(a0), arg_p(a1)}); }
NATIVE void _SET_PED_DIRT_CLEANED(int a0, float a1, int a2, int a3, int a4) { slot r[4]; call_n(r, F__SET_PED_DIRT_CLEANED, 5, (slot[16]){arg_i(a0), arg_f(a1), arg_i(a2), arg_i(a3), arg_i(a4)}); }
NATIVE void _SET_PED_DRUNKNESS(int a0, int a1, float a2) { slot r[4]; call_n(r, F__SET_PED_DRUNKNESS, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2)}); }
NATIVE void _SET_PED_INFINITE_AMMO_CLIP(int a0, int a1) { slot r[4]; call_n(r, F__SET_PED_INFINITE_AMMO_CLIP, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_PED_MOTIVATION(int a0, int a1, float a2, int a3) { slot r[4]; call_n(r, F__SET_PED_MOTIVATION, 4, (slot[16]){arg_i(a0), arg_i(a1), arg_f(a2), arg_i(a3)}); }
NATIVE void _SET_PED_PERSONALITY(int a0, uint32_t a1) { slot r[4]; call_n(r, F__SET_PED_PERSONALITY, 2, (slot[16]){arg_i(a0), arg_u(a1)}); }
NATIVE void _SET_PED_QUALITY(int a0, int a1) { slot r[4]; call_n(r, F__SET_PED_QUALITY, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_PED_SCALE(int a0, float a1) { slot r[4]; call_n(r, F__SET_PED_SCALE, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void _SET_PLAYER_MOUNT_STATE_ACTIVE(int a0, int a1) { slot r[4]; call_n(r, F__SET_PLAYER_MOUNT_STATE_ACTIVE, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_RANDOM_OUTFIT_VARIATION(int a0, int a1) { slot r[4]; call_n(r, F__SET_RANDOM_OUTFIT_VARIATION, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_SNOW_COVERAGE_TYPE(int a0) { slot r[4]; call_n(r, F__SET_SNOW_COVERAGE_TYPE, 1, (slot[16]){arg_i(a0)}); }
NATIVE void _SET_SNOW_LEVEL(float a0) { slot r[4]; call_n(r, F__SET_SNOW_LEVEL, 1, (slot[16]){arg_f(a0)}); }
NATIVE void _SET_TRAIN_MAX_SPEED(int a0, float a1) { slot r[4]; call_n(r, F__SET_TRAIN_MAX_SPEED, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void _SET_VEHICLE_TINT(int a0, int a1) { slot r[4]; call_n(r, F__SET_VEHICLE_TINT, 2, (slot[16]){arg_i(a0), arg_i(a1)}); }
NATIVE void _SET_WEAPON_DEGRADATION_MODIFIER(int a0, float a1) { slot r[4]; call_n(r, F__SET_WEAPON_DEGRADATION_MODIFIER, 2, (slot[16]){arg_i(a0), arg_f(a1)}); }
NATIVE void _SET_WEATHER_TYPE_FROZEN(int a0) { slot r[4]; call_n(r, F__SET_WEATHER_TYPE_FROZEN, 1, (slot[16]){arg_i(a0)}); }
NATIVE void _SPECIAL_ABILITY_RESTORE_BY_AMOUNT(int a0, float a1, int a2, int a3, int a4) { slot r[4]; call_n(r, F__SPECIAL_ABILITY_RESTORE_BY_AMOUNT, 5, (slot[16]){arg_i(a0), arg_f(a1), arg_i(a2), arg_i(a3), arg_i(a4)}); }
NATIVE void _SPECIAL_ABILITY_START_RESTORE(int a0, int a1, int a2) { slot r[4]; call_n(r, F__SPECIAL_ABILITY_START_RESTORE, 3, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2)}); }
NATIVE void _TASK_ANIMAL_BLEED_OUT(int a0, int a1, int a2, uint32_t a3, int a4, int a5) { slot r[4]; call_n(r, F__TASK_ANIMAL_BLEED_OUT, 6, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_u(a3), arg_i(a4), arg_i(a5)}); }
NATIVE void _UPDATE_PED_VARIATION(int a0, int a1, int a2, int a3, int a4, int a5) { slot r[4]; call_n(r, F__UPDATE_PED_VARIATION, 6, (slot[16]){arg_i(a0), arg_i(a1), arg_i(a2), arg_i(a3), arg_i(a4), arg_i(a5)}); }

#endif
