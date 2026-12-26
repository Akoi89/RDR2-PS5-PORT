/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * haptic.h: what the DualSense's two actuators play, as 48 kHz stereo (left grip, right grip). One
 * thread asks for a recipe, another fills the blocks it writes to the controller's sound port.
 * That port takes over from the plain motors, so the game's own rumble is played here as well.
 * The recipes and their shapes are OldKrab's (feel_data.h); rumble as sound is ZiZc3/XPSemu's idea.
 * No library needed; test/core/test_haptic.c. */
#ifndef PORT_HAPTIC_H
#define PORT_HAPTIC_H

#include <stdatomic.h>
#include <stdint.h>
#include "feel_data.h"

#define HAPTIC_RATE 48000
#define HAPTIC_VOICES 12
#define HAPTIC_ASKED 16 /* a power of two */

typedef struct {
    float b0, b1, b2, a1, a2, x1, x2, y1, y2;
} haptic_filter;

typedef struct {
    int32_t from, attack, to; /* frames: silent before, rising for, over at */
    float phase, hz, end_hz, left, right, level, fade;
    haptic_filter band[4];
} haptic_shape;

typedef struct {
    int id;
    int32_t frame;
    uint32_t noise;
    haptic_shape shape[HAPTIC_MOST_LAYERS];
} haptic_voice;

typedef struct {
    struct {
        int id;
        float gain;
    } asked[HAPTIC_ASKED];
    atomic_uint put, got;
    atomic_uint rumble; /* the game's: large motor << 8 | small motor */
    /* the playing thread's own */
    haptic_voice voice[HAPTIC_VOICES];
    float large, small, large_phase, small_phase;
    uint32_t takes;
} haptic_mix;

/* a full turn is 1 */
static inline float haptic_sin(float turn)
{
    turn -= (float)(int)turn;
    if (turn < 0)
        turn += 1;
    if (turn > 0.5f)
        return -haptic_sin(turn - 0.5f);
    const float x = (turn > 0.25f ? 0.5f - turn : turn) * 6.2831853f, y = x * x;
    return x * (1 - y / 6 * (1 - y / 20 * (1 - y / 42 * (1 - y / 72))));
}

/* e^-x for the small x of one frame's fade */
static inline float haptic_fade(float x) { return 1 / (1 + x * (1 + x / 2 * (1 + x / 3))); }

static inline float haptic_root(float v)
{
    float r = v > 1 ? v : 1;
    for (int i = 0; i < 20; i++)
        r = (r + v / r) / 2;
    return r;
}

static inline haptic_filter haptic_pass(float hz, int high)
{
    /* 1 - cos by its half angle: at a few Hz it would be lost in the rounding of cos */
    const float turn = hz / HAPTIC_RATE, h = haptic_sin(turn / 2), k = 2 * h * h;
    const float q = haptic_sin(turn) * 0.70711f, a0 = 1 + q, b = (high ? 2 - k : k) / a0;
    return (haptic_filter){b / 2, high ? -b : b, b / 2, -2 * (1 - k) / a0, (1 - q) / a0, 0, 0, 0, 0};
}

static inline float haptic_run(haptic_filter *f, float x)
{
    const float y = f->b0 * x + f->b1 * f->x1 + f->b2 * f->x2 - f->a1 * f->y1 - f->a2 * f->y2;
    f->x2 = f->x1, f->x1 = x, f->y2 = f->y1, f->y1 = y;
    return y;
}

static inline float haptic_noise(uint32_t *n)
{
    *n = *n * 1664525u + 1013904223u;
    return (float)(int32_t)*n / 2147483648.0f;
}

/* Any thread, one at a time. Lost when too many wait: late is worse than never. */
static inline void haptic_play(haptic_mix *m, int id, float gain)
{
    const unsigned put = atomic_load_explicit(&m->put, memory_order_relaxed);
    if (id <= HAPTIC_NONE || id >= HAPTIC_COUNT || !(gain > 0) ||
        put - atomic_load_explicit(&m->got, memory_order_acquire) >= HAPTIC_ASKED)
        return;
    m->asked[put % HAPTIC_ASKED].id = id;
    m->asked[put % HAPTIC_ASKED].gain = gain < 2 ? gain : 2;
    atomic_store_explicit(&m->put, put + 1, memory_order_release);
}

/* what the game sends to the two motors, 0..255 */
static inline void haptic_rumble(haptic_mix *m, uint8_t large, uint8_t small)
{
    atomic_store_explicit(&m->rumble, (unsigned)large << 8 | small, memory_order_relaxed);
}

static inline void haptic_start(haptic_mix *m, int id, float gain)
{
    static const float pitch[8] = {1, 0.96f, 1.04f, 0.98f, 1.03f, 0.95f, 1.05f, 1.01f};
    haptic_voice *v = m->voice;
    for (int i = 0; i < HAPTIC_VOICES; i++) { /* a free one, or the one that has played longest */
        if (!m->voice[i].id) {
            v = &m->voice[i];
            break;
        }
        if (m->voice[i].frame > v->frame)
            v = &m->voice[i];
    }
    const float ms = HAPTIC_RATE / 1000.0f, fm = pitch[m->takes % haptic_recipes[id].takes];
    v->id = id, v->frame = 0, v->noise = ++m->takes * 2654435761u;
    for (int i = 0; i < haptic_recipes[id].count; i++) {
        const haptic_layer *l = &haptic_layers[haptic_recipes[id].first + i];
        haptic_shape *s = &v->shape[i];
        const float fade = l->decay * ms, amp = l->amp * gain;
        *s = (haptic_shape){.from = (int32_t)(l->delay * ms), .attack = (int32_t)(l->attack * ms), .level = 1};
        s->hz = l->a * fm / HAPTIC_RATE, s->end_hz = l->b * fm / HAPTIC_RATE;
        s->left = l->pan > 0 ? amp * (1 - l->pan) : amp, s->right = l->pan < 0 ? amp * (1 + l->pan) : amp;
        if (l->type == LAYER_CLICK) {
            s->to = s->from + (int32_t)(l->b / s->hz);
            continue;
        }
        s->to = s->from + s->attack + (int32_t)(5 * fade);
        s->fade = haptic_fade(1 / (fade > 1 ? fade : 1));
        if (l->type == LAYER_NOISE) {
            const float lo = l->a * fm, hi = l->b * fm > lo + 10 ? l->b * fm : lo + 10;
            for (int k = 0; k < 4; k++)
                s->band[k] = haptic_pass(k < 2 ? lo : hi, k < 2);
            /* white noise's share in that band, brought up to peaks of 1 */
            const float up = haptic_root(3 * (HAPTIC_RATE / 2.0f) / (hi - lo)) / 2.6f;
            s->left *= up, s->right *= up;
            for (int k = 0; k < 1200; k++) { /* let the filters settle */
                float n = haptic_noise(&v->noise);
                for (int j = 0; j < 4; j++)
                    n = haptic_run(&s->band[j], n);
            }
        }
    }
}

static inline float haptic_limit(float v) { return v > 1 ? 1 : v > -1 ? v : -1; }

/* The playing thread: the next `frames` of left and right. 1 when there was anything in them. */
static inline int haptic_block(haptic_mix *m, int16_t *out, int frames)
{
    unsigned got = atomic_load_explicit(&m->got, memory_order_relaxed);
    while (got != atomic_load_explicit(&m->put, memory_order_acquire)) {
        haptic_start(m, m->asked[got % HAPTIC_ASKED].id, m->asked[got % HAPTIC_ASKED].gain);
        atomic_store_explicit(&m->got, ++got, memory_order_release);
    }
    const unsigned rumble = atomic_load_explicit(&m->rumble, memory_order_relaxed);
    const float large = (float)(rumble >> 8) / 255, small = (float)(rumble & 255) / 255;
    int any = 0;
    for (int f = 0; f < frames; f++) {
        float left = 0, right = 0;
        for (haptic_voice *v = m->voice; v < m->voice + HAPTIC_VOICES; v++) {
            if (!v->id)
                continue;
            int left_over = 0;
            for (int i = 0; i < haptic_recipes[v->id].count; i++) {
                const haptic_layer *l = &haptic_layers[haptic_recipes[v->id].first + i];
                haptic_shape *s = &v->shape[i];
                if (v->frame >= s->to)
                    continue;
                left_over = 1;
                const int32_t t = v->frame - s->from;
                if (t < 0)
                    continue;
                float x;
                if (l->type == LAYER_CLICK) {
                    x = haptic_sin(s->phase) * (0.5f - 0.5f * haptic_sin((float)t / (float)(s->to - s->from) + 0.25f));
                    s->phase += s->hz;
                } else {
                    if (l->type == LAYER_TONE) {
                        /* the pitch falls with the same fade, from the first frame on */
                        s->phase += s->hz;
                        s->hz = s->end_hz + (s->hz - s->end_hz) * s->fade;
                        x = haptic_sin(s->phase);
                    } else {
                        x = haptic_noise(&v->noise);
                        for (int k = 0; k < 4; k++)
                            x = haptic_run(&s->band[k], x);
                    }
                    if (t < s->attack)
                        x *= (float)t / (float)s->attack;
                    else
                        x *= s->level, s->level *= s->fade;
                }
                if (s->phase >= 1)
                    s->phase -= 1;
                left += x * s->left, right += x * s->right;
            }
            v->frame++;
            if (!left_over)
                v->id = HAPTIC_NONE;
            any |= left_over;
        }
        /* the motors: a slow heavy one on the left, a quick light one on the right */
        m->large += (large - m->large) * 0.002f, m->small += (small - m->small) * 0.004f;
        if (m->large > 0.001f || m->small > 0.001f) {
            any = 1;
            m->large_phase += 60.0f / HAPTIC_RATE, m->small_phase += 170.0f / HAPTIC_RATE;
            m->large_phase -= m->large_phase >= 1, m->small_phase -= m->small_phase >= 1;
            const float a = m->large * haptic_sin(m->large_phase), b = m->small * haptic_sin(m->small_phase);
            left += 0.8f * a + 0.25f * b, right += 0.4f * a + 0.6f * b;
        }
        out[2 * f] = (int16_t)(haptic_limit(left) * 32767);
        out[2 * f + 1] = (int16_t)(haptic_limit(right) * 32767);
    }
    return any;
}

/* For a controller that refuses the sound port: the plain motors' levels for a block, large then
 * small. */
static inline void haptic_motors(const int16_t *block, int frames, uint8_t level[2])
{
    int most[2] = {0, 0};
    for (int i = 0; i < 2 * frames; i++) {
        const int v = block[i] < 0 ? -block[i] : block[i];
        most[i & 1] = v > most[i & 1] ? v : most[i & 1];
    }
    level[0] = (uint8_t)(most[0] >> 7 > 255 ? 255 : most[0] >> 7);
    level[1] = (uint8_t)(most[1] >> 7 > 255 ? 255 : most[1] >> 7);
}

#endif
