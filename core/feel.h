/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * feel.h: what the DualSense's triggers and light bar do for the weapon in the player's hands. The
 * game side (finding the weapon, sending the effect) is elsewhere, so this runs in the tests as it
 * is. Trigger effects and their bytes come from Ghost VR's core/haptics.h, what each weapon feels
 * like from OldKrab/rdr2-dualsense (feel_data.h), automatic fire's one knock a round from
 * elripalda/gta4-ps5. Freestanding C11; test/core/test_feel.c. */
#ifndef PORT_FEEL_H
#define PORT_FEEL_H

#include <stdint.h>
#include "feel_data.h"

/* scePadSetTriggerEffect's effects and their bytes */
enum {
    FX_OFF,
    FX_FEEDBACK,  /* from (0..9), strength (0..8) */
    FX_WEAPON,    /* from (2..7), to (from + 1..8), strength (0..8) */
    FX_VIBRATION, /* from (0..9), strength (0..8), times a second */
    FX_ZONES,     /* a strength (0..8) for each tenth of the way down */
};
typedef struct {
    uint32_t mode;
    uint8_t p[10];
} feel_fx;

/* its parameter: which triggers it sets, then L2's effect and R2's */
typedef struct {
    uint8_t mask, pad[7];
    struct {
        uint32_t mode, pad;
        uint8_t p[48];
    } command[2];
} feel_param;
_Static_assert(sizeof(feel_param) == 120, "scePadSetTriggerEffect's parameter");

enum { FEEL_L2, FEEL_R2 };

/* what the game can say of a weapon that isn't in the table */
enum {
    HOLD_NOTHING, HOLD_REVOLVER, HOLD_PISTOL, HOLD_REPEATER, HOLD_RIFLE, HOLD_SHOTGUN,
    HOLD_BOW, HOLD_THROWN, HOLD_LASSO, HOLD_ROD, HOLD_KINDS
};

#define FEEL_EVERY_US 50000u /* each effect is sent to the controller: slow changes not more often */

typedef struct {
    uint32_t weapon; /* its hash */
    int hold;        /* HOLD_* */
    int in_control;  /* the player is playing: no menu, cutscene or loading screen */
    int empty;       /* no round in it */
    int uncocked;    /* R2 has to cock it or work its action first */
    float strain;    /* bow: how far drawn; rod and lasso: how hard it pulls; 0..1 */
    float strength;  /* the player's setting, 0 = off .. 1 */
    int fired;       /* a shot left since the last step */
} feel_in;

typedef struct {
    feel_fx now[2];
    uint64_t sent_us[2], shot_us, round_us;
    uint8_t rate; /* automatic fire's rounds a second, as measured */
    int kick; /* which of the shot's strengths R2 has, from 1; 0 = none */
} feel_state;

static inline float feel_unit(float v) { return v > 0 ? (v < 1 ? v : 1) : 0; } /* NaN gives 0 */

/* a strength of `most` steps (1..8) at the player's setting; never none */
static inline uint8_t feel_steps(float setting, float most)
{
    const int v = (int)(feel_unit(setting) * most + 0.5f);
    return (uint8_t)(v < 1 ? 1 : v > 8 ? 8 : v);
}

static inline int feel_same(const feel_fx *a, const feel_fx *b)
{
    int same = a->mode == b->mode;
    for (int i = 0; i < 10; i++)
        same &= a->p[i] == b->p[i];
    return same;
}

static inline const feel_gun *feel_by_hash(uint32_t hash)
{
    for (unsigned i = 0; i < FEEL_GUNS; i++)
        if (feel_guns[i].hash == hash)
            return &feel_guns[i];
    return 0;
}

/* The weapon's own feel, or its kind's plainest member's. */
static inline const feel_gun *feel_gun_of(uint32_t hash, int hold)
{
    static const uint32_t plain[HOLD_KINDS] = {
        [HOLD_REVOLVER] = 0x169f59f7, /* Cattleman */
        [HOLD_PISTOL] = 0x657065d6,   /* Semi-Automatic */
        [HOLD_REPEATER] = 0xf5175ba1, /* Carbine */
        [HOLD_RIFLE] = 0x772c8dd6,    /* Bolt Action */
        [HOLD_SHOTGUN] = 0x31b7b9fe,  /* Pump-Action */
        [HOLD_BOW] = 0x88a8505c,      /* Bow */
        [HOLD_THROWN] = 0xd2718d48,   /* Throwing Knives */
        [HOLD_LASSO] = 0x7a8a724a,    /* Lasso */
        [HOLD_ROD] = 0xaba87754,      /* Fishing Rod */
    };
    const feel_gun *gun = feel_by_hash(hash);
    return gun || hold <= HOLD_NOTHING || hold >= HOLD_KINDS ? gun : feel_by_hash(plain[hold]);
}

/* the table's strengths at the player's setting; nothing at all is the trigger let go */
static inline feel_fx feel_zones(float setting, const uint8_t strength[10])
{
    feel_fx fx = {FX_OFF, {0}};
    for (int i = 0; i < 10; i++)
        if (strength[i])
            fx.p[i] = feel_steps(setting, strength[i]), fx.mode = FX_ZONES;
    return fx;
}

static inline void feel_want(const feel_in *in, int kick, feel_fx out[2])
{
    const float s = in->strength, strain = feel_unit(in->strain);
    const feel_gun *gun = feel_gun_of(in->weapon, in->hold);
    uint8_t pull[10] = {0};
    out[FEEL_L2] = out[FEEL_R2] = (feel_fx){FX_OFF, {0}};
    if (!in->in_control || !(s > 0) || !gun)
        return;
    out[FEEL_L2] = feel_zones(s, gun->aim);
    if (kick) {
        out[FEEL_R2] = (feel_fx){FX_VIBRATION, {0, feel_steps(s, gun->kick[kick - 1]), gun->kick_hz}};
        return;
    }
    switch (gun->kind) {
    case FEEL_BOW: /* heavier the further it is drawn */
        for (int i = 1; i < 10; i++)
            pull[i] = (uint8_t)(gun->slack + (float)(gun->tense - gun->slack) * strain + 0.5f);
        break;
    case FEEL_TENSION: /* thrown, then the rope or the line pulls */
        for (int i = 1; i < 10; i++)
            pull[i] = strain > 0 ? (uint8_t)(gun->slack + (float)(gun->tense - gun->slack) * strain + 0.5f)
                                 : gun->pull[i];
        break;
    default: {
        const uint8_t *way = in->uncocked && !in->empty ? gun->work : gun->pull;
        for (int i = 0; i < 10 && !(in->empty && gun->dead); i++)
            pull[i] = way[i];
    }
    }
    out[FEEL_R2] = feel_zones(s, pull);
}

/* Every frame. Fills `e` and gives 1 when there is something to send. */
static inline int feel_step(feel_state *f, const feel_in *in, uint64_t now, feel_param *e)
{
    feel_fx want[2];
    const feel_gun *gun = feel_gun_of(in->weapon, in->hold);
    int kick = 0;
    if (in->fired && gun && in->in_control)
        f->round_us = now - f->shot_us, f->shot_us = now, f->kick = 1;
    if (f->kick && gun && in->in_control && gun->kick_ms) {
        const int burst = f->round_us >= 25000 && f->round_us < 250000;
        const uint64_t since = now - f->shot_us, step = since / (gun->kick_ms * 1000u);
        if (gun->kind == FEEL_AUTO) { /* one knock a round until it stops */
            const int rate = burst ? (int)(1000000 / f->round_us) : gun->kick_hz;
            if (rate > f->rate + 1 || rate + 1 < f->rate)
                f->rate = (uint8_t)rate;
            kick = since < (burst ? f->round_us * 3 / 2 : 150000);
        } else if (step < sizeof(gun->kick) && gun->kick[step])
            kick = (int)step + 1;
    }
    if (!kick)
        f->rate = 0;
    const int kicks = kick != f->kick || in->fired; /* the shot's steps, and its end, don't wait */
    f->kick = kick;
    feel_want(in, kick, want);
    if (f->rate && want[FEEL_R2].mode == FX_VIBRATION)
        want[FEEL_R2].p[2] = f->rate;
    *e = (feel_param){0};
    for (int i = 0; i < 2; i++) {
        const int urgent = want[i].mode == FX_OFF || (kicks && i == FEEL_R2);
        if (feel_same(&want[i], &f->now[i]) || (!urgent && now - f->sent_us[i] < FEEL_EVERY_US))
            continue;
        f->now[i] = want[i], f->sent_us[i] = now;
        e->mask |= (uint8_t)(1 << i);
        e->command[i].mode = want[i].mode;
        for (int k = 0; k < 10; k++)
            e->command[i].p[k] = want[i].p[k];
    }
    return e->mask != 0;
}

/* The controller refused it or came back: everything is sent again. */
static inline void feel_forget(feel_state *f)
{
    f->now[0].mode = f->now[1].mode = 0xffffffffu;
    f->sent_us[0] = f->sent_us[1] = 0;
}

/* The light bar, 0xRRGGBB: wanted flashes red and blue, Dead Eye is amber, else health from white
 * to red. */
static inline uint32_t feel_light(float health, int wanted, int dead_eye, uint64_t now)
{
    if (wanted)
        return now / 400000 % 2 ? 0x0000ff : 0xff0000;
    if (dead_eye)
        return 0xff9000;
    const uint32_t c = (uint32_t)(feel_unit(health) * 200 + 0.5f);
    return 0xc80000 | c << 8 | c;
}

#endif
