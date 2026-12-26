/* Written by tools/make_feel.py: change that, not this.
 *
 * The feel of each weapon and the vibration recipes are OldKrab's, from
 * https://github.com/OldKrab/rdr2-dualsense (tools/trigger_lab/data):
 *
 * MIT License
 *
 * Copyright (c) 2026 OldKrab
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * Third-party components:
 * - nlohmann/json (mod/third_party/json.hpp) - MIT License, Copyright (c) 2013-2022 Niels Lohmann
 */
#ifndef PORT_FEEL_DATA_H
#define PORT_FEEL_DATA_H

#include <stdint.h>

/* sound shapes: a tap (a = Hz, b = cycles), a fading tone (from a to b Hz), noise (between a and b
 * Hz). Times in ms; pan -1 left .. 1 right */
enum { LAYER_CLICK, LAYER_TONE, LAYER_NOISE };
typedef struct {
    uint8_t type;
    float pan, delay, a, b, attack, decay, amp;
} haptic_layer;
static const haptic_layer haptic_layers[] = {
    /* shot_revolver */
    {LAYER_CLICK, 0.4f, 0.0f, 220.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.35f, 0.0f, 72.0f, 44.0f, 1.0f, 45.0f, 0.95f},
    {LAYER_NOISE, 0.35f, 0.0f, 70.0f, 240.0f, 0.5f, 22.0f, 0.35f},
    /* shot_pistol */
    {LAYER_CLICK, 0.5f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.5f, 0.0f, 95.0f, 62.0f, 1.0f, 26.0f, 0.75f},
    {LAYER_NOISE, 0.6f, 8.0f, 180.0f, 420.0f, 0.5f, 14.0f, 0.35f},
    /* shot_pistol_light */
    {LAYER_CLICK, 0.5f, 0.0f, 280.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_TONE, 0.5f, 0.0f, 105.0f, 75.0f, 1.0f, 20.0f, 0.55f},
    /* shot_repeater */
    {LAYER_CLICK, 0.15f, 0.0f, 200.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.0f, 0.0f, 62.0f, 40.0f, 1.5f, 60.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 200.0f, 0.5f, 35.0f, 0.4f},
    /* shot_rifle */
    {LAYER_CLICK, 0.1f, 0.0f, 180.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.0f, 0.0f, 54.0f, 32.0f, 2.0f, 95.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 160.0f, 0.5f, 55.0f, 0.45f},
    /* shot_sniper */
    {LAYER_CLICK, 0.1f, 0.0f, 170.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.0f, 0.0f, 50.0f, 29.0f, 2.0f, 120.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 45.0f, 150.0f, 0.5f, 70.0f, 0.5f},
    /* shot_elephant */
    {LAYER_CLICK, 0.0f, 0.0f, 150.0f, 2.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.0f, 0.0f, 40.0f, 24.0f, 3.0f, 170.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 35.0f, 130.0f, 0.5f, 110.0f, 0.7f},
    /* shot_shotgun */
    {LAYER_CLICK, 0.0f, 0.0f, 160.0f, 2.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.0f, 0.0f, 44.0f, 27.0f, 2.0f, 140.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 140.0f, 0.5f, 90.0f, 0.6f},
    {LAYER_TONE, 0.0f, 15.0f, 31.0f, 31.0f, 10.0f, 80.0f, 0.5f},
    /* shot_varmint */
    {LAYER_CLICK, 0.3f, 0.0f, 320.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    {LAYER_TONE, 0.2f, 0.0f, 120.0f, 90.0f, 1.0f, 14.0f, 0.3f},
    /* shot_gatling */
    {LAYER_CLICK, 0.0f, 0.0f, 220.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_TONE, 0.0f, 0.0f, 66.0f, 46.0f, 1.0f, 32.0f, 0.7f},
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 200.0f, 0.5f, 18.0f, 0.3f},
    /* shot_flare */
    {LAYER_CLICK, 0.4f, 0.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    {LAYER_TONE, 0.4f, 0.0f, 80.0f, 60.0f, 1.0f, 30.0f, 0.5f},
    {LAYER_NOISE, 0.2f, 0.0f, 120.0f, 400.0f, 20.0f, 150.0f, 0.15f},
    /* cannon */
    {LAYER_CLICK, 0.0f, 0.0f, 120.0f, 2.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 25.0f, 120.0f, 4.0f, 260.0f, 0.9f},
    {LAYER_TONE, 0.0f, 0.0f, 34.0f, 22.0f, 5.0f, 220.0f, 0.8f},
    /* dry_fire */
    {LAYER_CLICK, 0.6f, 0.0f, 320.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    {LAYER_TONE, 0.6f, 0.0f, 240.0f, 240.0f, 1.0f, 10.0f, 0.2f},
    /* reset_click */
    {LAYER_CLICK, 0.8f, 0.0f, 380.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    /* cylinder_index */
    {LAYER_CLICK, 0.6f, 0.0f, 300.0f, 1.0f, 0.0f, 0.0f, 0.35f},
    /* cylinder_gate */
    {LAYER_CLICK, 0.2f, 0.0f, 280.0f, 1.0f, 0.0f, 0.0f, 0.4f},
    {LAYER_NOISE, 0.2f, 4.0f, 200.0f, 450.0f, 0.5f, 10.0f, 0.12f},
    /* hammer_cock */
    {LAYER_CLICK, 0.6f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.4f},
    {LAYER_NOISE, 0.6f, 10.0f, 200.0f, 500.0f, 0.5f, 25.0f, 0.12f},
    {LAYER_CLICK, 0.6f, 60.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.75f},
    /* hammer_cock_auto */
    {LAYER_CLICK, 0.6f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.24f},
    {LAYER_NOISE, 0.6f, 10.0f, 200.0f, 500.0f, 0.5f, 25.0f, 0.072f},
    {LAYER_CLICK, 0.6f, 60.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    /* topbreak_open */
    {LAYER_CLICK, 0.2f, 0.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    {LAYER_NOISE, -0.2f, 60.0f, 250.0f, 600.0f, 5.0f, 40.0f, 0.35f},
    {LAYER_CLICK, -0.3f, 90.0f, 400.0f, 1.0f, 0.0f, 0.0f, 0.2f},
    {LAYER_CLICK, -0.3f, 115.0f, 380.0f, 1.0f, 0.0f, 0.0f, 0.2f},
    /* topbreak_close */
    {LAYER_CLICK, 0.2f, 0.0f, 210.0f, 1.0f, 0.0f, 0.0f, 0.9f},
    {LAYER_TONE, 0.2f, 0.0f, 95.0f, 95.0f, 1.0f, 18.0f, 0.35f},
    /* slide_cycle */
    {LAYER_NOISE, 0.6f, 0.0f, 180.0f, 450.0f, 0.5f, 12.0f, 0.35f},
    {LAYER_CLICK, 0.6f, 22.0f, 300.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    {LAYER_CLICK, 0.9f, 160.0f, 420.0f, 1.0f, 0.0f, 0.0f, 0.12f},
    /* long_recoil_cycle */
    {LAYER_NOISE, 0.0f, 0.0f, 100.0f, 320.0f, 5.0f, 30.0f, 0.45f},
    {LAYER_CLICK, 0.0f, 55.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    {LAYER_TONE, 0.0f, 55.0f, 80.0f, 80.0f, 1.0f, 25.0f, 0.35f},
    /* mag_out */
    {LAYER_CLICK, 0.4f, 0.0f, 300.0f, 1.0f, 0.0f, 0.0f, 0.35f},
    {LAYER_NOISE, 0.0f, 10.0f, 150.0f, 400.0f, 0.5f, 18.0f, 0.15f},
    /* mag_in */
    {LAYER_NOISE, -0.2f, 0.0f, 150.0f, 400.0f, 8.0f, 10.0f, 0.2f},
    {LAYER_CLICK, 0.2f, 20.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    /* slide_release */
    {LAYER_CLICK, 0.5f, 0.0f, 220.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_NOISE, 0.5f, 0.0f, 150.0f, 400.0f, 0.5f, 15.0f, 0.3f},
    /* stripper_clip */
    {LAYER_CLICK, -0.2f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    {LAYER_NOISE, -0.1f, 20.0f, 200.0f, 500.0f, 60.0f, 40.0f, 0.35f},
    {LAYER_CLICK, 0.0f, 200.0f, 320.0f, 1.0f, 0.0f, 0.0f, 0.3f},
    /* magazine_index */
    {LAYER_CLICK, 0.3f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.3f},
    {LAYER_NOISE, 0.0f, 0.0f, 150.0f, 350.0f, 0.5f, 12.0f, 0.12f},
    /* lever_open */
    {LAYER_CLICK, 0.6f, 0.0f, 220.0f, 1.0f, 0.0f, 0.0f, 0.55f},
    {LAYER_NOISE, 0.6f, 0.0f, 120.0f, 380.0f, 5.0f, 30.0f, 0.45f},
    /* lever_close */
    {LAYER_NOISE, 0.6f, 0.0f, 120.0f, 380.0f, 0.5f, 15.0f, 0.3f},
    {LAYER_CLICK, 0.4f, 6.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.9f},
    {LAYER_TONE, 0.4f, 6.0f, 90.0f, 90.0f, 1.0f, 20.0f, 0.4f},
    /* lever_cycle */
    {LAYER_CLICK, 0.6f, 0.0f, 220.0f, 1.0f, 0.0f, 0.0f, 0.44f},
    {LAYER_NOISE, 0.6f, 0.0f, 120.0f, 380.0f, 5.0f, 30.0f, 0.36f},
    {LAYER_NOISE, 0.6f, 170.0f, 120.0f, 380.0f, 0.5f, 15.0f, 0.24f},
    {LAYER_CLICK, 0.4f, 176.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.72f},
    {LAYER_TONE, 0.4f, 176.0f, 90.0f, 90.0f, 1.0f, 20.0f, 0.32f},
    /* lever_open_big */
    {LAYER_CLICK, 0.5f, 0.0f, 190.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    {LAYER_NOISE, 0.5f, 0.0f, 90.0f, 320.0f, 8.0f, 40.0f, 0.55f},
    {LAYER_CLICK, 0.2f, 70.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.4f},
    /* lever_close_big */
    {LAYER_NOISE, 0.5f, 0.0f, 90.0f, 320.0f, 0.5f, 18.0f, 0.35f},
    {LAYER_CLICK, 0.3f, 8.0f, 180.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.3f, 8.0f, 75.0f, 75.0f, 1.0f, 28.0f, 0.5f},
    /* lever_cycle_big */
    {LAYER_CLICK, 0.5f, 0.0f, 190.0f, 1.0f, 0.0f, 0.0f, 0.595f},
    {LAYER_NOISE, 0.5f, 0.0f, 90.0f, 320.0f, 8.0f, 40.0f, 0.4675f},
    {LAYER_CLICK, 0.2f, 70.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.34f},
    {LAYER_NOISE, 0.5f, 210.0f, 90.0f, 320.0f, 0.5f, 18.0f, 0.2975f},
    {LAYER_CLICK, 0.3f, 218.0f, 180.0f, 1.0f, 0.0f, 0.0f, 0.85f},
    {LAYER_TONE, 0.3f, 218.0f, 75.0f, 75.0f, 1.0f, 28.0f, 0.425f},
    /* bolt_open */
    {LAYER_CLICK, 0.6f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.6f},
    {LAYER_NOISE, 0.6f, 25.0f, 150.0f, 350.0f, 25.0f, 30.0f, 0.3f},
    {LAYER_CLICK, 0.6f, 95.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    /* bolt_close */
    {LAYER_NOISE, 0.6f, 0.0f, 150.0f, 350.0f, 20.0f, 25.0f, 0.3f},
    {LAYER_CLICK, 0.5f, 60.0f, 220.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_CLICK, 0.6f, 110.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.6f},
    /* bolt_cycle */
    {LAYER_CLICK, 0.6f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.48f},
    {LAYER_NOISE, 0.6f, 25.0f, 150.0f, 350.0f, 25.0f, 30.0f, 0.24f},
    {LAYER_CLICK, 0.6f, 95.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.4f},
    {LAYER_NOISE, 0.6f, 230.0f, 150.0f, 350.0f, 20.0f, 25.0f, 0.24f},
    {LAYER_CLICK, 0.5f, 290.0f, 220.0f, 1.0f, 0.0f, 0.0f, 0.64f},
    {LAYER_CLICK, 0.6f, 340.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.48f},
    /* pump_back */
    {LAYER_NOISE, -0.6f, 0.0f, 100.0f, 300.0f, 15.0f, 25.0f, 0.45f},
    {LAYER_CLICK, -0.5f, 55.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    /* pump_forward */
    {LAYER_NOISE, -0.6f, 0.0f, 100.0f, 300.0f, 10.0f, 20.0f, 0.4f},
    {LAYER_CLICK, -0.4f, 45.0f, 190.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, -0.4f, 45.0f, 85.0f, 85.0f, 1.0f, 20.0f, 0.4f},
    /* pump_cycle */
    {LAYER_NOISE, -0.6f, 0.0f, 100.0f, 300.0f, 15.0f, 25.0f, 0.36f},
    {LAYER_CLICK, -0.5f, 55.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.64f},
    {LAYER_NOISE, -0.6f, 180.0f, 100.0f, 300.0f, 10.0f, 20.0f, 0.32f},
    {LAYER_CLICK, -0.4f, 225.0f, 190.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_TONE, -0.4f, 225.0f, 85.0f, 85.0f, 1.0f, 20.0f, 0.32f},
    /* slide_small_back */
    {LAYER_NOISE, -0.6f, 0.0f, 100.0f, 300.0f, 15.0f, 25.0f, 0.315f},
    {LAYER_CLICK, -0.5f, 55.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.56f},
    /* slide_small_forward */
    {LAYER_NOISE, -0.6f, 0.0f, 100.0f, 300.0f, 10.0f, 20.0f, 0.28f},
    {LAYER_CLICK, -0.4f, 45.0f, 190.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    {LAYER_TONE, -0.4f, 45.0f, 85.0f, 85.0f, 1.0f, 20.0f, 0.28f},
    /* slide_small_cycle */
    {LAYER_NOISE, -0.6f, 0.0f, 100.0f, 300.0f, 15.0f, 25.0f, 0.216f},
    {LAYER_CLICK, -0.5f, 55.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.384f},
    {LAYER_NOISE, -0.6f, 180.0f, 100.0f, 300.0f, 10.0f, 20.0f, 0.192f},
    {LAYER_CLICK, -0.4f, 225.0f, 190.0f, 1.0f, 0.0f, 0.0f, 0.48f},
    {LAYER_TONE, -0.4f, 225.0f, 85.0f, 85.0f, 1.0f, 20.0f, 0.192f},
    /* breech_open */
    {LAYER_CLICK, 0.3f, 0.0f, 230.0f, 1.0f, 0.0f, 0.0f, 0.6f},
    {LAYER_NOISE, 0.0f, 10.0f, 120.0f, 320.0f, 0.5f, 25.0f, 0.25f},
    /* breech_close */
    {LAYER_CLICK, 0.0f, 0.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.9f},
    {LAYER_TONE, 0.0f, 0.0f, 80.0f, 80.0f, 1.0f, 25.0f, 0.4f},
    /* reload_round */
    {LAYER_CLICK, -0.2f, 0.0f, 280.0f, 1.0f, 0.0f, 0.0f, 0.35f},
    {LAYER_NOISE, -0.2f, 0.0f, 200.0f, 500.0f, 0.5f, 8.0f, 0.1f},
    /* reload_shell */
    {LAYER_NOISE, -0.3f, 0.0f, 150.0f, 400.0f, 8.0f, 12.0f, 0.2f},
    {LAYER_CLICK, -0.2f, 25.0f, 230.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    /* bow_release */
    {LAYER_CLICK, 0.7f, 0.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.6f},
    {LAYER_TONE, 0.7f, 0.0f, 145.0f, 120.0f, 1.0f, 40.0f, 0.7f},
    {LAYER_TONE, -0.7f, 0.0f, 72.0f, 55.0f, 3.0f, 65.0f, 0.85f},
    {LAYER_TONE, 0.0f, 5.0f, 110.0f, 110.0f, 1.0f, 160.0f, 0.25f},
    /* bow_nock */
    {LAYER_CLICK, 0.6f, 0.0f, 300.0f, 1.0f, 0.0f, 0.0f, 0.3f},
    {LAYER_NOISE, 0.6f, 0.0f, 200.0f, 400.0f, 0.5f, 10.0f, 0.1f},
    /* bow_creak */
    {LAYER_NOISE, -0.5f, 0.0f, 60.0f, 160.0f, 30.0f, 40.0f, 0.18f},
    /* bow_letdown */
    {LAYER_TONE, -0.3f, 0.0f, 90.0f, 90.0f, 1.0f, 40.0f, 0.3f},
    /* throw */
    {LAYER_NOISE, 0.6f, 0.0f, 80.0f, 260.0f, 60.0f, 50.0f, 0.4f},
    /* throw_flick */
    {LAYER_NOISE, 0.7f, 0.0f, 120.0f, 320.0f, 30.0f, 25.0f, 0.35f},
    /* bolas */
    {LAYER_NOISE, 0.6f, 0.0f, 80.0f, 200.0f, 40.0f, 40.0f, 0.3f},
    {LAYER_NOISE, 0.6f, 120.0f, 80.0f, 200.0f, 40.0f, 40.0f, 0.25f},
    /* fuse_light */
    {LAYER_CLICK, -0.3f, 0.0f, 400.0f, 1.0f, 0.0f, 0.0f, 0.2f},
    {LAYER_NOISE, -0.3f, 0.0f, 200.0f, 500.0f, 20.0f, 120.0f, 0.12f},
    /* rag_light */
    {LAYER_NOISE, -0.3f, 0.0f, 80.0f, 240.0f, 40.0f, 100.0f, 0.2f},
    /* explosion_far */
    {LAYER_TONE, 0.0f, 0.0f, 38.0f, 26.0f, 15.0f, 260.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 25.0f, 140.0f, 10.0f, 300.0f, 0.7f},
    {LAYER_TONE, 0.0f, 0.0f, 50.0f, 28.0f, 2.0f, 180.0f, 0.8f},
    /* explosion_roll */
    {LAYER_NOISE, 0.0f, 120.0f, 25.0f, 70.0f, 150.0f, 1100.0f, 0.45f},
    /* bottle_burst */
    {LAYER_CLICK, 0.0f, 0.0f, 380.0f, 2.0f, 0.0f, 0.0f, 0.4f},
    {LAYER_NOISE, 0.0f, 10.0f, 60.0f, 220.0f, 40.0f, 200.0f, 0.55f},
    /* melee_swing */
    {LAYER_NOISE, 0.6f, 0.0f, 90.0f, 260.0f, 50.0f, 30.0f, 0.25f},
    /* melee_swing_heavy */
    {LAYER_NOISE, 0.5f, 0.0f, 70.0f, 220.0f, 70.0f, 40.0f, 0.35f},
    /* impact_blade */
    {LAYER_CLICK, 0.6f, 0.0f, 180.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_NOISE, 0.6f, 0.0f, 80.0f, 250.0f, 0.5f, 30.0f, 0.5f},
    /* impact_chop */
    {LAYER_CLICK, 0.5f, 0.0f, 150.0f, 2.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.4f, 0.0f, 70.0f, 50.0f, 1.0f, 45.0f, 0.8f},
    /* impact_blunt */
    {LAYER_TONE, 0.4f, 0.0f, 60.0f, 42.0f, 1.0f, 50.0f, 0.9f},
    {LAYER_NOISE, 0.4f, 0.0f, 50.0f, 180.0f, 0.5f, 40.0f, 0.5f},
    /* punch_swing */
    {LAYER_NOISE, 0.0f, 0.0f, 80.0f, 220.0f, 35.0f, 22.0f, 0.22f},
    /* punch_impact */
    {LAYER_CLICK, 0.0f, 0.0f, 170.0f, 1.0f, 0.0f, 0.0f, 0.55f},
    {LAYER_TONE, 0.0f, 0.0f, 64.0f, 44.0f, 2.0f, 38.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 180.0f, 0.5f, 28.0f, 0.5f},
    /* punch_impact_face */
    {LAYER_CLICK, 0.0f, 0.0f, 230.0f, 1.0f, 0.0f, 0.0f, 0.85f},
    {LAYER_TONE, 0.0f, 0.0f, 82.0f, 56.0f, 1.0f, 26.0f, 0.85f},
    {LAYER_NOISE, 0.0f, 0.0f, 120.0f, 320.0f, 0.5f, 14.0f, 0.35f},
    /* punch_finisher */
    {LAYER_CLICK, 0.0f, 0.0f, 150.0f, 2.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.0f, 0.0f, 56.0f, 34.0f, 3.0f, 75.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 170.0f, 0.5f, 55.0f, 0.6f},
    {LAYER_TONE, 0.0f, 60.0f, 40.0f, 40.0f, 15.0f, 60.0f, 0.35f},
    /* punch_blocked */
    {LAYER_TONE, 0.0f, 0.0f, 52.0f, 44.0f, 4.0f, 30.0f, 0.6f},
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 110.0f, 0.5f, 25.0f, 0.3f},
    /* punch_miss */
    {LAYER_TONE, 0.0f, 0.0f, 46.0f, 38.0f, 12.0f, 30.0f, 0.28f},
    {LAYER_NOISE, 0.0f, 10.0f, 60.0f, 140.0f, 20.0f, 40.0f, 0.1f},
    /* melee_miss */
    {LAYER_TONE, 0.0f, 0.0f, 50.0f, 40.0f, 10.0f, 28.0f, 0.25f},
    /* melee_miss_heavy */
    {LAYER_TONE, 0.0f, 0.0f, 42.0f, 34.0f, 25.0f, 60.0f, 0.35f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 130.0f, 30.0f, 50.0f, 0.12f},
    /* melee_blocked */
    {LAYER_CLICK, 0.0f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    {LAYER_TONE, 0.0f, 0.0f, 58.0f, 48.0f, 1.0f, 30.0f, 0.55f},
    /* impact_blade_deep */
    {LAYER_CLICK, 0.0f, 0.0f, 160.0f, 1.0f, 0.0f, 0.0f, 0.6f},
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 200.0f, 5.0f, 45.0f, 0.6f},
    {LAYER_TONE, 0.0f, 0.0f, 60.0f, 46.0f, 1.0f, 40.0f, 0.5f},
    /* lasso_throw */
    {LAYER_NOISE, 0.6f, 0.0f, 80.0f, 220.0f, 80.0f, 60.0f, 0.3f},
    /* rope_catch */
    {LAYER_TONE, 0.0f, 0.0f, 55.0f, 40.0f, 4.0f, 60.0f, 0.9f},
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 180.0f, 0.5f, 40.0f, 0.4f},
    /* rope_jerk */
    {LAYER_TONE, -0.2f, 0.0f, 50.0f, 38.0f, 6.0f, 45.0f, 0.7f},
    /* cast */
    {LAYER_NOISE, 0.5f, 0.0f, 100.0f, 300.0f, 60.0f, 80.0f, 0.25f},
    {LAYER_CLICK, 0.5f, 150.0f, 400.0f, 1.0f, 0.0f, 0.0f, 0.15f},
    /* fish_bite */
    {LAYER_TONE, 0.3f, 0.0f, 90.0f, 90.0f, 1.0f, 25.0f, 0.6f},
    {LAYER_TONE, 0.3f, 90.0f, 90.0f, 90.0f, 1.0f, 25.0f, 0.6f},
    /* fish_tug */
    {LAYER_TONE, 0.2f, 0.0f, 75.0f, 60.0f, 5.0f, 35.0f, 0.55f},
    /* heartbeat */
    {LAYER_TONE, -0.5f, 0.0f, 48.0f, 36.0f, 6.0f, 35.0f, 0.6f},
    {LAYER_TONE, -0.5f, 240.0f, 44.0f, 34.0f, 6.0f, 30.0f, 0.4f},
    /* deadeye_in */
    {LAYER_TONE, 0.0f, 0.0f, 90.0f, 35.0f, 40.0f, 120.0f, 0.6f},
    /* deadeye_out */
    {LAYER_TONE, 0.0f, 0.0f, 35.0f, 90.0f, 20.0f, 60.0f, 0.4f},
    /* hoof_dirt */
    {LAYER_TONE, 0.0f, 0.0f, 58.0f, 46.0f, 2.0f, 30.0f, 0.9f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 160.0f, 1.0f, 22.0f, 0.35f},
    /* hoof_mud */
    {LAYER_TONE, 0.0f, 0.0f, 38.0f, 28.0f, 8.0f, 58.0f, 1.0925f},
    {LAYER_NOISE, 0.0f, 0.0f, 30.0f, 100.0f, 18.0f, 65.0f, 0.5175f},
    {LAYER_TONE, 0.0f, 125.0f, 82.0f, 40.0f, 10.0f, 34.0f, 0.552f},
    /* hoof_stone */
    {LAYER_CLICK, 0.0f, 0.0f, 360.0f, 2.0f, 0.0f, 0.0f, 1.2f},
    {LAYER_TONE, 0.0f, 0.0f, 108.0f, 86.0f, 1.0f, 14.0f, 1.02f},
    {LAYER_CLICK, 0.0f, 20.0f, 290.0f, 1.2f, 0.0f, 0.0f, 0.66f},
    /* hoof_wood */
    {LAYER_CLICK, 0.0f, 0.0f, 240.0f, 1.5f, 0.0f, 0.0f, 1.08f},
    {LAYER_TONE, 0.0f, 0.0f, 122.0f, 94.0f, 1.0f, 55.0f, 1.02f},
    {LAYER_TONE, 0.0f, 0.0f, 64.0f, 48.0f, 2.0f, 38.0f, 0.84f},
    /* hoof_snow */
    {LAYER_TONE, 0.0f, 0.0f, 44.0f, 34.0f, 6.0f, 42.0f, 0.935f},
    {LAYER_NOISE, 0.0f, 0.0f, 110.0f, 320.0f, 12.0f, 45.0f, 0.528f},
    {LAYER_CLICK, 0.0f, 18.0f, 270.0f, 1.2f, 0.0f, 0.0f, 0.385f},
    /* hoof_sand */
    {LAYER_NOISE, 0.0f, 0.0f, 55.0f, 175.0f, 14.0f, 48.0f, 0.65f},
    {LAYER_TONE, 0.0f, 0.0f, 48.0f, 38.0f, 10.0f, 34.0f, 0.55f},
    /* hoof_water */
    {LAYER_TONE, 0.0f, 0.0f, 42.0f, 30.0f, 3.0f, 52.0f, 0.84f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 230.0f, 3.0f, 65.0f, 0.78f},
    {LAYER_NOISE, 0.0f, 38.0f, 150.0f, 390.0f, 15.0f, 80.0f, 0.48f},
    /* horse_heartbeat */
    {LAYER_TONE, 0.0f, 0.0f, 38.0f, 30.0f, 8.0f, 40.0f, 0.75f},
    {LAYER_TONE, 0.0f, 170.0f, 36.0f, 30.0f, 8.0f, 35.0f, 0.5f},
    /* horse_breath */
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 120.0f, 150.0f, 120.0f, 0.3f},
    /* horse_rear */
    {LAYER_TONE, 0.0f, 0.0f, 40.0f, 30.0f, 80.0f, 120.0f, 0.8f},
    {LAYER_TONE, 0.0f, 600.0f, 55.0f, 38.0f, 5.0f, 60.0f, 1.0f},
    /* rail_clack */
    {LAYER_CLICK, 0.0f, 0.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.6f},
    {LAYER_TONE, 0.0f, 0.0f, 62.0f, 48.0f, 1.0f, 22.0f, 0.6f},
    {LAYER_CLICK, 0.0f, 55.0f, 190.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    /* wagon_rut */
    {LAYER_TONE, 0.0f, 0.0f, 48.0f, 36.0f, 4.0f, 45.0f, 0.8f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 160.0f, 0.5f, 35.0f, 0.35f},
    /* hit_bullet */
    {LAYER_CLICK, 0.0f, 0.0f, 170.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_TONE, 0.0f, 0.0f, 60.0f, 40.0f, 1.0f, 60.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 140.0f, 0.5f, 50.0f, 0.5f},
    /* hit_melee */
    {LAYER_TONE, 0.0f, 0.0f, 66.0f, 46.0f, 2.0f, 40.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 170.0f, 0.5f, 30.0f, 0.5f},
    /* hit_animal */
    {LAYER_CLICK, 0.0f, 0.0f, 210.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_TONE, 0.0f, 0.0f, 58.0f, 44.0f, 1.0f, 35.0f, 0.8f},
    {LAYER_NOISE, 0.0f, 40.0f, 60.0f, 220.0f, 30.0f, 120.0f, 0.45f},
    /* hit_fall */
    {LAYER_TONE, 0.0f, 0.0f, 44.0f, 28.0f, 3.0f, 90.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 30.0f, 130.0f, 0.5f, 70.0f, 0.6f},
    /* gunfire_near */
    {LAYER_TONE, 0.0f, 0.0f, 52.0f, 38.0f, 2.0f, 45.0f, 0.8f},
    {LAYER_CLICK, 0.0f, 0.0f, 160.0f, 1.0f, 0.0f, 0.0f, 0.3f},
    /* hit_confirm */
    {LAYER_CLICK, 0.0f, 0.0f, 320.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    /* shiver */
    {LAYER_TONE, 0.0f, 0.0f, 22.0f, 22.0f, 120.0f, 200.0f, 0.35f},
    {LAYER_NOISE, 0.0f, 0.0f, 18.0f, 40.0f, 100.0f, 220.0f, 0.25f},
    /* step_ground */
    {LAYER_TONE, 0.0f, 0.0f, 62.0f, 48.0f, 2.0f, 18.0f, 0.7225f},
    {LAYER_NOISE, 0.0f, 0.0f, 55.0f, 165.0f, 1.0f, 14.0f, 0.2125f},
    /* step_grass */
    {LAYER_TONE, 0.0f, 0.0f, 50.0f, 42.0f, 5.0f, 16.0f, 0.4675f},
    {LAYER_NOISE, 0.0f, 8.0f, 140.0f, 390.0f, 10.0f, 45.0f, 0.3825f},
    /* step_mud */
    {LAYER_TONE, 0.0f, 0.0f, 38.0f, 30.0f, 8.0f, 42.0f, 0.945f},
    {LAYER_NOISE, 0.0f, 0.0f, 35.0f, 110.0f, 14.0f, 48.0f, 0.4725f},
    {LAYER_TONE, 0.0f, 125.0f, 85.0f, 42.0f, 8.0f, 28.0f, 0.504f},
    /* step_stone */
    {LAYER_CLICK, 0.0f, 0.0f, 350.0f, 2.0f, 0.0f, 0.0f, 1.1f},
    {LAYER_TONE, 0.0f, 0.0f, 112.0f, 88.0f, 1.0f, 11.0f, 0.88f},
    {LAYER_CLICK, 0.0f, 24.0f, 270.0f, 1.5f, 0.0f, 0.0f, 0.715f},
    /* step_gravel */
    {LAYER_TONE, 0.0f, 0.0f, 62.0f, 62.0f, 2.0f, 13.0f, 0.5775f},
    {LAYER_CLICK, 0.0f, 0.0f, 340.0f, 1.2f, 0.0f, 0.0f, 0.63f},
    {LAYER_CLICK, 0.0f, 9.0f, 285.0f, 1.2f, 0.0f, 0.0f, 0.546f},
    {LAYER_CLICK, 0.0f, 18.0f, 370.0f, 1.2f, 0.0f, 0.0f, 0.504f},
    {LAYER_CLICK, 0.0f, 28.0f, 310.0f, 1.2f, 0.0f, 0.0f, 0.42f},
    {LAYER_NOISE, 0.0f, 0.0f, 160.0f, 440.0f, 2.0f, 30.0f, 0.525f},
    /* step_wood */
    {LAYER_CLICK, 0.0f, 0.0f, 230.0f, 1.5f, 0.0f, 0.0f, 0.9775f},
    {LAYER_TONE, 0.0f, 0.0f, 120.0f, 92.0f, 1.0f, 48.0f, 0.9775f},
    {LAYER_TONE, 0.0f, 0.0f, 64.0f, 48.0f, 2.0f, 34.0f, 0.805f},
    {LAYER_TONE, 0.0f, 26.0f, 98.0f, 76.0f, 1.0f, 26.0f, 0.483f},
    /* step_snow */
    {LAYER_TONE, 0.0f, 0.0f, 44.0f, 34.0f, 6.0f, 34.0f, 0.8f},
    {LAYER_NOISE, 0.0f, 0.0f, 110.0f, 320.0f, 12.0f, 42.0f, 0.48f},
    {LAYER_CLICK, 0.0f, 16.0f, 280.0f, 1.2f, 0.0f, 0.0f, 0.35f},
    {LAYER_CLICK, 0.0f, 28.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.28f},
    /* step_sand */
    {LAYER_NOISE, 0.0f, 0.0f, 55.0f, 180.0f, 14.0f, 48.0f, 0.585f},
    {LAYER_TONE, 0.0f, 0.0f, 46.0f, 36.0f, 10.0f, 28.0f, 0.45f},
    /* step_water */
    {LAYER_TONE, 0.0f, 0.0f, 44.0f, 32.0f, 3.0f, 36.0f, 0.66f},
    {LAYER_NOISE, 0.0f, 0.0f, 70.0f, 270.0f, 3.0f, 48.0f, 0.715f},
    {LAYER_NOISE, 0.0f, 28.0f, 160.0f, 400.0f, 12.0f, 62.0f, 0.44f},
    /* brush_in */
    {LAYER_NOISE, 0.0f, 0.0f, 150.0f, 400.0f, 15.0f, 90.0f, 0.27f},
    {LAYER_NOISE, 0.0f, 0.0f, 80.0f, 200.0f, 25.0f, 110.0f, 0.1125f},
    /* explosion_fire */
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 160.0f, 30.0f, 250.0f, 0.7f},
    {LAYER_TONE, 0.0f, 0.0f, 45.0f, 30.0f, 20.0f, 200.0f, 0.5f},
    {LAYER_NOISE, 0.0f, 60.0f, 150.0f, 350.0f, 80.0f, 300.0f, 0.25f},
    /* explosion_small */
    {LAYER_TONE, 0.0f, 0.0f, 55.0f, 38.0f, 3.0f, 70.0f, 0.8f},
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 180.0f, 2.0f, 90.0f, 0.5f},
    /* thunder_strike */
    {LAYER_CLICK, 0.0f, 0.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.6f},
    {LAYER_TONE, 0.0f, 0.0f, 40.0f, 28.0f, 5.0f, 300.0f, 0.9f},
    {LAYER_NOISE, 0.0f, 80.0f, 25.0f, 110.0f, 40.0f, 600.0f, 0.6f},
    {LAYER_NOISE, 0.0f, 300.0f, 30.0f, 90.0f, 200.0f, 900.0f, 0.35f},
    /* wade_push */
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 140.0f, 60.0f, 120.0f, 0.6f},
    {LAYER_TONE, 0.0f, 0.0f, 38.0f, 38.0f, 50.0f, 110.0f, 0.35f},
    /* brush */
    {LAYER_NOISE, 0.0f, 0.0f, 180.0f, 420.0f, 20.0f, 70.0f, 0.3f},
    {LAYER_NOISE, 0.0f, 25.0f, 120.0f, 260.0f, 30.0f, 90.0f, 0.12f},
    /* splash */
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 240.0f, 2.0f, 90.0f, 0.7f},
    {LAYER_TONE, 0.0f, 0.0f, 40.0f, 40.0f, 2.0f, 70.0f, 0.5f},
    {LAYER_NOISE, 0.0f, 50.0f, 150.0f, 400.0f, 20.0f, 120.0f, 0.3f},
    /* swim_pull */
    {LAYER_NOISE, 0.0f, 0.0f, 30.0f, 90.0f, 90.0f, 220.0f, 0.7f},
    {LAYER_TONE, 0.0f, 0.0f, 42.0f, 34.0f, 60.0f, 200.0f, 0.4f},
    /* swim_kick */
    {LAYER_NOISE, 0.0f, 0.0f, 25.0f, 60.0f, 40.0f, 160.0f, 0.6f},
    {LAYER_TONE, 0.0f, 0.0f, 36.0f, 28.0f, 20.0f, 120.0f, 0.5f},
    /* horse_paddle */
    {LAYER_NOISE, 0.0f, 0.0f, 30.0f, 80.0f, 60.0f, 180.0f, 0.6f},
    {LAYER_TONE, 0.0f, 0.0f, 40.0f, 30.0f, 30.0f, 150.0f, 0.35f},
    /* water_entry */
    {LAYER_TONE, 0.0f, 0.0f, 50.0f, 30.0f, 3.0f, 200.0f, 0.9f},
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 200.0f, 5.0f, 300.0f, 0.7f},
    {LAYER_NOISE, 0.0f, 60.0f, 120.0f, 400.0f, 20.0f, 400.0f, 0.3f},
    /* hoof_ground */
    {LAYER_TONE, 0.0f, 0.0f, 58.0f, 46.0f, 2.0f, 30.0f, 0.9f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 160.0f, 1.0f, 22.0f, 0.35f},
    /* hoof_grass */
    {LAYER_TONE, 0.0f, 0.0f, 58.0f, 46.0f, 2.0f, 30.0f, 0.6885f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 160.0f, 1.0f, 22.0f, 0.26775f},
    {LAYER_NOISE, 0.0f, 0.0f, 110.0f, 300.0f, 6.0f, 26.0f, 0.18f},
    /* hoof_gravel */
    {LAYER_TONE, 0.0f, 0.0f, 58.0f, 46.0f, 2.0f, 30.0f, 0.9f},
    {LAYER_NOISE, 0.0f, 0.0f, 50.0f, 160.0f, 1.0f, 22.0f, 0.35f},
    {LAYER_CLICK, 0.0f, 4.0f, 320.0f, 1.0f, 0.0f, 0.0f, 0.3f},
    {LAYER_CLICK, 0.0f, 12.0f, 270.0f, 1.0f, 0.0f, 0.0f, 0.26f},
    {LAYER_CLICK, 0.0f, 20.0f, 350.0f, 1.0f, 0.0f, 0.0f, 0.22f},
    {LAYER_NOISE, 0.0f, 0.0f, 140.0f, 400.0f, 3.0f, 24.0f, 0.3f},
    /* land */
    {LAYER_TONE, 0.0f, 0.0f, 50.0f, 34.0f, 3.0f, 55.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 140.0f, 0.5f, 35.0f, 0.4f},
    /* climb_grab */
    {LAYER_CLICK, 0.0f, 0.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    {LAYER_TONE, 0.0f, 60.0f, 48.0f, 40.0f, 80.0f, 90.0f, 0.45f},
    /* door_open */
    {LAYER_CLICK, 0.0f, 0.0f, 300.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    {LAYER_NOISE, 0.0f, 40.0f, 60.0f, 160.0f, 60.0f, 90.0f, 0.18f},
    /* whistle_ack */
    {LAYER_TONE, 0.0f, 0.0f, 72.0f, 60.0f, 3.0f, 30.0f, 1.0f},
    {LAYER_CLICK, 0.0f, 0.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_TONE, 0.0f, 170.0f, 72.0f, 60.0f, 3.0f, 30.0f, 1.0f},
    {LAYER_CLICK, 0.0f, 170.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    /* gun_draw */
    {LAYER_NOISE, 0.5f, 0.0f, 90.0f, 260.0f, 20.0f, 60.0f, 0.35f},
    {LAYER_CLICK, 0.5f, 110.0f, 230.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    /* gun_holster */
    {LAYER_NOISE, 0.5f, 0.0f, 80.0f, 220.0f, 15.0f, 50.0f, 0.3f},
    {LAYER_TONE, 0.5f, 70.0f, 70.0f, 70.0f, 3.0f, 45.0f, 0.55f},
    {LAYER_CLICK, 0.5f, 75.0f, 200.0f, 1.0f, 0.0f, 0.0f, 0.4f},
    /* fish_hooked */
    {LAYER_TONE, 0.0f, 0.0f, 85.0f, 55.0f, 2.0f, 70.0f, 0.9f},
    {LAYER_CLICK, 0.0f, 0.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    /* reel_click */
    {LAYER_CLICK, 0.35f, 0.0f, 320.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    /* line_snap */
    {LAYER_CLICK, 0.0f, 0.0f, 280.0f, 2.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_NOISE, 0.0f, 0.0f, 120.0f, 400.0f, 0.5f, 30.0f, 0.6f},
    {LAYER_TONE, 0.0f, 20.0f, 60.0f, 35.0f, 1.0f, 90.0f, 0.5f},
    /* line_slack */
    {LAYER_TONE, 0.0f, 0.0f, 55.0f, 35.0f, 10.0f, 120.0f, 0.45f},
    /* fish_landed */
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 250.0f, 10.0f, 90.0f, 0.5f},
    {LAYER_TONE, 0.0f, 60.0f, 70.0f, 45.0f, 1.0f, 80.0f, 0.7f},
    /* fish_flop */
    {LAYER_TONE, 0.0f, 0.0f, 95.0f, 60.0f, 2.0f, 35.0f, 0.6f},
    {LAYER_NOISE, 0.0f, 0.0f, 100.0f, 300.0f, 0.5f, 25.0f, 0.3f},
    /* deadeye_mark */
    {LAYER_CLICK, 0.6f, 0.0f, 300.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    /* honor_up */
    {LAYER_TONE, 0.0f, 0.0f, 60.0f, 85.0f, 40.0f, 120.0f, 0.5f},
    {LAYER_TONE, 0.0f, 170.0f, 80.0f, 110.0f, 40.0f, 160.0f, 0.45f},
    /* honor_down */
    {LAYER_TONE, 0.0f, 0.0f, 55.0f, 32.0f, 15.0f, 260.0f, 0.7f},
    /* knife_tap */
    {LAYER_CLICK, 0.6f, 0.0f, 260.0f, 1.0f, 0.0f, 0.0f, 0.8f},
    {LAYER_TONE, 0.6f, 0.0f, 110.0f, 80.0f, 1.0f, 22.0f, 0.5f},
    /* knife_finger */
    {LAYER_CLICK, -0.6f, 0.0f, 300.0f, 2.0f, 0.0f, 0.0f, 1.0f},
    {LAYER_NOISE, -0.6f, 0.0f, 150.0f, 450.0f, 0.5f, 40.0f, 0.6f},
    {LAYER_TONE, -0.6f, 15.0f, 70.0f, 45.0f, 1.0f, 120.0f, 0.6f},
    /* chips */
    {LAYER_CLICK, 0.4f, 0.0f, 330.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    {LAYER_CLICK, 0.4f, 45.0f, 310.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    {LAYER_CLICK, 0.4f, 85.0f, 340.0f, 1.0f, 0.0f, 0.0f, 0.4f},
    /* knock */
    {LAYER_TONE, 0.5f, 0.0f, 120.0f, 90.0f, 1.0f, 25.0f, 0.6f},
    {LAYER_TONE, 0.5f, 140.0f, 120.0f, 90.0f, 1.0f, 25.0f, 0.55f},
    /* card_slide */
    {LAYER_NOISE, 0.3f, 0.0f, 120.0f, 380.0f, 20.0f, 60.0f, 0.3f},
    /* card_riffle */
    {LAYER_CLICK, 0.4f, 0.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, -0.4f, 30.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, 0.4f, 60.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, -0.4f, 90.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, 0.4f, 120.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, -0.4f, 150.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, 0.4f, 180.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, -0.4f, 210.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, 0.4f, 240.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, -0.4f, 270.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, 0.4f, 300.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    {LAYER_CLICK, -0.4f, 330.0f, 360.0f, 1.0f, 0.0f, 0.0f, 0.25f},
    /* domino_clack */
    {LAYER_CLICK, 0.4f, 0.0f, 280.0f, 1.0f, 0.0f, 0.0f, 0.7f},
    {LAYER_CLICK, 0.4f, 35.0f, 250.0f, 1.0f, 0.0f, 0.0f, 0.35f},
    /* horse_pat */
    {LAYER_TONE, 0.0f, 0.0f, 65.0f, 50.0f, 8.0f, 60.0f, 0.5f},
    {LAYER_TONE, 0.0f, 260.0f, 65.0f, 50.0f, 8.0f, 60.0f, 0.45f},
    /* rein_pull */
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 180.0f, 60.0f, 150.0f, 0.45f},
    {LAYER_TONE, 0.0f, 0.0f, 50.0f, 50.0f, 60.0f, 160.0f, 0.4f},
    /* rain_drop */
    {LAYER_CLICK, 0.0f, 0.0f, 220.0f, 1.5f, 0.0f, 0.0f, 0.35f},
    {LAYER_TONE, 0.0f, 0.0f, 150.0f, 150.0f, 0.5f, 6.0f, 0.175f},
    /* bite */
    {LAYER_CLICK, 0.0f, 0.0f, 240.0f, 1.0f, 0.0f, 0.0f, 0.45f},
    {LAYER_NOISE, 0.0f, 10.0f, 90.0f, 260.0f, 0.5f, 45.0f, 0.35f},
    /* gulp */
    {LAYER_TONE, 0.0f, 0.0f, 70.0f, 55.0f, 25.0f, 70.0f, 0.45f},
    {LAYER_TONE, 0.0f, 260.0f, 65.0f, 50.0f, 25.0f, 70.0f, 0.35f},
    /* puff */
    {LAYER_NOISE, 0.0f, 0.0f, 40.0f, 120.0f, 350.0f, 250.0f, 0.3f},
    /* brush_stroke */
    {LAYER_NOISE, 0.3f, 0.0f, 140.0f, 420.0f, 60.0f, 260.0f, 0.35f},
    /* horse_feed */
    {LAYER_TONE, 0.3f, 0.0f, 55.0f, 55.0f, 40.0f, 90.0f, 0.4f},
    {LAYER_NOISE, 0.3f, 120.0f, 60.0f, 160.0f, 0.5f, 80.0f, 0.25f},
    /* stow */
    {LAYER_TONE, 0.0f, 0.0f, 55.0f, 35.0f, 5.0f, 160.0f, 0.85f},
    {LAYER_NOISE, 0.0f, 0.0f, 60.0f, 200.0f, 0.5f, 90.0f, 0.4f},
    /* heave */
    {LAYER_TONE, 0.0f, 0.0f, 45.0f, 60.0f, 250.0f, 120.0f, 0.55f},
    /* pluck */
    {LAYER_CLICK, 0.35f, 0.0f, 310.0f, 1.8f, 0.0f, 0.0f, 1.035f},
    {LAYER_TONE, 0.35f, 0.0f, 88.0f, 52.0f, 2.0f, 38.0f, 0.9775f},
    {LAYER_NOISE, 0.3f, 14.0f, 110.0f, 340.0f, 4.0f, 45.0f, 0.7475f},
    {LAYER_CLICK, 0.25f, 52.0f, 240.0f, 1.2f, 0.0f, 0.0f, 0.69f},
    {LAYER_TONE, 0.2f, 55.0f, 64.0f, 42.0f, 3.0f, 48.0f, 0.805f},
    /* cloth_rub */
    {LAYER_NOISE, 0.0f, 0.0f, 110.0f, 330.0f, 70.0f, 180.0f, 0.3f},
    /* skin_cut */
    {LAYER_NOISE, 0.0f, 0.0f, 180.0f, 520.0f, 40.0f, 280.0f, 0.35f},
    {LAYER_TONE, 0.0f, 0.0f, 90.0f, 70.0f, 40.0f, 240.0f, 0.2f},
    /* scrub */
    {LAYER_NOISE, 0.0f, 0.0f, 160.0f, 450.0f, 40.0f, 160.0f, 0.3f},
    /* craft_tap */
    {LAYER_CLICK, 0.0f, 0.0f, 250.0f, 1.0f, 0.0f, 0.0f, 0.35f},
    {LAYER_NOISE, 0.0f, 60.0f, 100.0f, 300.0f, 0.5f, 50.0f, 0.2f},
    /* sizzle */
    {LAYER_CLICK, 0.0f, 0.0f, 400.0f, 1.0f, 0.0f, 0.0f, 0.18f},
    /* spur */
    {LAYER_TONE, -0.7f, 0.0f, 60.0f, 42.0f, 3.0f, 45.0f, 0.55f},
    {LAYER_TONE, 0.7f, 0.0f, 60.0f, 42.0f, 3.0f, 45.0f, 0.55f},
    /* wheel_tick */
    {LAYER_CLICK, 0.0f, 0.0f, 300.0f, 1.0f, 0.0f, 0.0f, 0.55f},
    /* hail_drop */
    {LAYER_CLICK, 0.0f, 0.0f, 290.0f, 1.5f, 0.0f, 0.0f, 0.55f},
    {LAYER_TONE, 0.0f, 0.0f, 170.0f, 110.0f, 0.5f, 12.0f, 0.33f},
    /* wind_gust */
    {LAYER_NOISE, 0.0f, 0.0f, 32.0f, 115.0f, 220.0f, 380.0f, 0.3575f},
    {LAYER_TONE, 0.0f, 0.0f, 38.0f, 28.0f, 180.0f, 320.0f, 0.195f},
    /* thunder_roll */
    {LAYER_TONE, 0.0f, 0.0f, 44.0f, 26.0f, 120.0f, 520.0f, 0.7225f},
    {LAYER_NOISE, 0.0f, 0.0f, 24.0f, 90.0f, 90.0f, 480.0f, 0.425f},
    /* train_pass */
    {LAYER_TONE, 0.0f, 0.0f, 42.0f, 34.0f, 30.0f, 180.0f, 0.7225f},
    {LAYER_NOISE, 0.0f, 0.0f, 28.0f, 110.0f, 25.0f, 160.0f, 0.425f},
    /* carry_shift */
    {LAYER_TONE, 0.35f, 0.0f, 44.0f, 36.0f, 55.0f, 95.0f, 0.455f},
    {LAYER_NOISE, 0.35f, 0.0f, 40.0f, 120.0f, 40.0f, 80.0f, 0.175f},
    /* horse_mount */
    {LAYER_NOISE, -0.25f, 0.0f, 80.0f, 240.0f, 15.0f, 75.0f, 0.45f},
    {LAYER_CLICK, 0.0f, 35.0f, 210.0f, 1.0f, 0.0f, 0.0f, 0.5f},
    {LAYER_TONE, 0.0f, 55.0f, 58.0f, 36.0f, 5.0f, 115.0f, 0.95f},
    /* wagon_mount */
    {LAYER_CLICK, 0.2f, 0.0f, 240.0f, 1.5f, 0.0f, 0.0f, 0.65f},
    {LAYER_TONE, 0.0f, 25.0f, 85.0f, 48.0f, 4.0f, 110.0f, 0.9f},
    {LAYER_NOISE, 0.0f, 30.0f, 65.0f, 210.0f, 8.0f, 75.0f, 0.5f},
};

#define HAPTIC_MOST_LAYERS 12
enum {
    HAPTIC_NONE,
    HAPTIC_SHOT_REVOLVER,
    HAPTIC_SHOT_PISTOL,
    HAPTIC_SHOT_PISTOL_LIGHT,
    HAPTIC_SHOT_REPEATER,
    HAPTIC_SHOT_RIFLE,
    HAPTIC_SHOT_SNIPER,
    HAPTIC_SHOT_ELEPHANT,
    HAPTIC_SHOT_SHOTGUN,
    HAPTIC_SHOT_VARMINT,
    HAPTIC_SHOT_GATLING,
    HAPTIC_SHOT_FLARE,
    HAPTIC_CANNON,
    HAPTIC_DRY_FIRE,
    HAPTIC_RESET_CLICK,
    HAPTIC_CYLINDER_INDEX,
    HAPTIC_CYLINDER_GATE,
    HAPTIC_HAMMER_COCK,
    HAPTIC_HAMMER_COCK_AUTO,
    HAPTIC_TOPBREAK_OPEN,
    HAPTIC_TOPBREAK_CLOSE,
    HAPTIC_SLIDE_CYCLE,
    HAPTIC_LONG_RECOIL_CYCLE,
    HAPTIC_MAG_OUT,
    HAPTIC_MAG_IN,
    HAPTIC_SLIDE_RELEASE,
    HAPTIC_STRIPPER_CLIP,
    HAPTIC_MAGAZINE_INDEX,
    HAPTIC_LEVER_OPEN,
    HAPTIC_LEVER_CLOSE,
    HAPTIC_LEVER_CYCLE,
    HAPTIC_LEVER_OPEN_BIG,
    HAPTIC_LEVER_CLOSE_BIG,
    HAPTIC_LEVER_CYCLE_BIG,
    HAPTIC_BOLT_OPEN,
    HAPTIC_BOLT_CLOSE,
    HAPTIC_BOLT_CYCLE,
    HAPTIC_PUMP_BACK,
    HAPTIC_PUMP_FORWARD,
    HAPTIC_PUMP_CYCLE,
    HAPTIC_SLIDE_SMALL_BACK,
    HAPTIC_SLIDE_SMALL_FORWARD,
    HAPTIC_SLIDE_SMALL_CYCLE,
    HAPTIC_BREECH_OPEN,
    HAPTIC_BREECH_CLOSE,
    HAPTIC_RELOAD_ROUND,
    HAPTIC_RELOAD_SHELL,
    HAPTIC_BOW_RELEASE,
    HAPTIC_BOW_NOCK,
    HAPTIC_BOW_CREAK,
    HAPTIC_BOW_LETDOWN,
    HAPTIC_THROW,
    HAPTIC_THROW_FLICK,
    HAPTIC_BOLAS,
    HAPTIC_FUSE_LIGHT,
    HAPTIC_RAG_LIGHT,
    HAPTIC_EXPLOSION_FAR,
    HAPTIC_EXPLOSION_ROLL,
    HAPTIC_BOTTLE_BURST,
    HAPTIC_MELEE_SWING,
    HAPTIC_MELEE_SWING_HEAVY,
    HAPTIC_IMPACT_BLADE,
    HAPTIC_IMPACT_CHOP,
    HAPTIC_IMPACT_BLUNT,
    HAPTIC_PUNCH_SWING,
    HAPTIC_PUNCH_IMPACT,
    HAPTIC_PUNCH_IMPACT_FACE,
    HAPTIC_PUNCH_FINISHER,
    HAPTIC_PUNCH_BLOCKED,
    HAPTIC_PUNCH_MISS,
    HAPTIC_MELEE_MISS,
    HAPTIC_MELEE_MISS_HEAVY,
    HAPTIC_MELEE_BLOCKED,
    HAPTIC_IMPACT_BLADE_DEEP,
    HAPTIC_LASSO_THROW,
    HAPTIC_ROPE_CATCH,
    HAPTIC_ROPE_JERK,
    HAPTIC_CAST,
    HAPTIC_FISH_BITE,
    HAPTIC_FISH_TUG,
    HAPTIC_HEARTBEAT,
    HAPTIC_DEADEYE_IN,
    HAPTIC_DEADEYE_OUT,
    HAPTIC_HOOF_DIRT,
    HAPTIC_HOOF_MUD,
    HAPTIC_HOOF_STONE,
    HAPTIC_HOOF_WOOD,
    HAPTIC_HOOF_SNOW,
    HAPTIC_HOOF_SAND,
    HAPTIC_HOOF_WATER,
    HAPTIC_HORSE_HEARTBEAT,
    HAPTIC_HORSE_BREATH,
    HAPTIC_HORSE_REAR,
    HAPTIC_RAIL_CLACK,
    HAPTIC_WAGON_RUT,
    HAPTIC_HIT_BULLET,
    HAPTIC_HIT_MELEE,
    HAPTIC_HIT_ANIMAL,
    HAPTIC_HIT_FALL,
    HAPTIC_GUNFIRE_NEAR,
    HAPTIC_HIT_CONFIRM,
    HAPTIC_SHIVER,
    HAPTIC_STEP_GROUND,
    HAPTIC_STEP_GRASS,
    HAPTIC_STEP_MUD,
    HAPTIC_STEP_STONE,
    HAPTIC_STEP_GRAVEL,
    HAPTIC_STEP_WOOD,
    HAPTIC_STEP_SNOW,
    HAPTIC_STEP_SAND,
    HAPTIC_STEP_WATER,
    HAPTIC_BRUSH_IN,
    HAPTIC_EXPLOSION_FIRE,
    HAPTIC_EXPLOSION_SMALL,
    HAPTIC_THUNDER_STRIKE,
    HAPTIC_WADE_PUSH,
    HAPTIC_BRUSH,
    HAPTIC_SPLASH,
    HAPTIC_SWIM_PULL,
    HAPTIC_SWIM_KICK,
    HAPTIC_HORSE_PADDLE,
    HAPTIC_WATER_ENTRY,
    HAPTIC_HOOF_GROUND,
    HAPTIC_HOOF_GRASS,
    HAPTIC_HOOF_GRAVEL,
    HAPTIC_LAND,
    HAPTIC_CLIMB_GRAB,
    HAPTIC_DOOR_OPEN,
    HAPTIC_WHISTLE_ACK,
    HAPTIC_GUN_DRAW,
    HAPTIC_GUN_HOLSTER,
    HAPTIC_FISH_HOOKED,
    HAPTIC_REEL_CLICK,
    HAPTIC_LINE_SNAP,
    HAPTIC_LINE_SLACK,
    HAPTIC_FISH_LANDED,
    HAPTIC_FISH_FLOP,
    HAPTIC_DEADEYE_MARK,
    HAPTIC_HONOR_UP,
    HAPTIC_HONOR_DOWN,
    HAPTIC_KNIFE_TAP,
    HAPTIC_KNIFE_FINGER,
    HAPTIC_CHIPS,
    HAPTIC_KNOCK,
    HAPTIC_CARD_SLIDE,
    HAPTIC_CARD_RIFFLE,
    HAPTIC_DOMINO_CLACK,
    HAPTIC_HORSE_PAT,
    HAPTIC_REIN_PULL,
    HAPTIC_RAIN_DROP,
    HAPTIC_BITE,
    HAPTIC_GULP,
    HAPTIC_PUFF,
    HAPTIC_BRUSH_STROKE,
    HAPTIC_HORSE_FEED,
    HAPTIC_STOW,
    HAPTIC_HEAVE,
    HAPTIC_PLUCK,
    HAPTIC_CLOTH_RUB,
    HAPTIC_SKIN_CUT,
    HAPTIC_SCRUB,
    HAPTIC_CRAFT_TAP,
    HAPTIC_SIZZLE,
    HAPTIC_SPUR,
    HAPTIC_WHEEL_TICK,
    HAPTIC_HAIL_DROP,
    HAPTIC_WIND_GUST,
    HAPTIC_THUNDER_ROLL,
    HAPTIC_TRAIN_PASS,
    HAPTIC_CARRY_SHIFT,
    HAPTIC_HORSE_MOUNT,
    HAPTIC_WAGON_MOUNT,
    HAPTIC_COUNT
};
/* takes: how many versions there are, so that no two steps feel the same */
static const struct {
    uint16_t first;
    uint8_t count, takes;
} haptic_recipes[HAPTIC_COUNT] = {
    [HAPTIC_SHOT_REVOLVER] = {0, 3, 1},
    [HAPTIC_SHOT_PISTOL] = {3, 3, 1},
    [HAPTIC_SHOT_PISTOL_LIGHT] = {6, 2, 1},
    [HAPTIC_SHOT_REPEATER] = {8, 3, 1},
    [HAPTIC_SHOT_RIFLE] = {11, 3, 1},
    [HAPTIC_SHOT_SNIPER] = {14, 3, 1},
    [HAPTIC_SHOT_ELEPHANT] = {17, 3, 1},
    [HAPTIC_SHOT_SHOTGUN] = {20, 4, 1},
    [HAPTIC_SHOT_VARMINT] = {24, 2, 1},
    [HAPTIC_SHOT_GATLING] = {26, 3, 1},
    [HAPTIC_SHOT_FLARE] = {29, 3, 1},
    [HAPTIC_CANNON] = {32, 3, 1},
    [HAPTIC_DRY_FIRE] = {35, 2, 1},
    [HAPTIC_RESET_CLICK] = {37, 1, 1},
    [HAPTIC_CYLINDER_INDEX] = {38, 1, 1},
    [HAPTIC_CYLINDER_GATE] = {39, 2, 1},
    [HAPTIC_HAMMER_COCK] = {41, 3, 1},
    [HAPTIC_HAMMER_COCK_AUTO] = {44, 3, 1},
    [HAPTIC_TOPBREAK_OPEN] = {47, 4, 1},
    [HAPTIC_TOPBREAK_CLOSE] = {51, 2, 1},
    [HAPTIC_SLIDE_CYCLE] = {53, 3, 1},
    [HAPTIC_LONG_RECOIL_CYCLE] = {56, 3, 1},
    [HAPTIC_MAG_OUT] = {59, 2, 1},
    [HAPTIC_MAG_IN] = {61, 2, 1},
    [HAPTIC_SLIDE_RELEASE] = {63, 2, 1},
    [HAPTIC_STRIPPER_CLIP] = {65, 3, 1},
    [HAPTIC_MAGAZINE_INDEX] = {68, 2, 1},
    [HAPTIC_LEVER_OPEN] = {70, 2, 1},
    [HAPTIC_LEVER_CLOSE] = {72, 3, 1},
    [HAPTIC_LEVER_CYCLE] = {75, 5, 1},
    [HAPTIC_LEVER_OPEN_BIG] = {80, 3, 1},
    [HAPTIC_LEVER_CLOSE_BIG] = {83, 3, 1},
    [HAPTIC_LEVER_CYCLE_BIG] = {86, 6, 1},
    [HAPTIC_BOLT_OPEN] = {92, 3, 1},
    [HAPTIC_BOLT_CLOSE] = {95, 3, 1},
    [HAPTIC_BOLT_CYCLE] = {98, 6, 1},
    [HAPTIC_PUMP_BACK] = {104, 2, 1},
    [HAPTIC_PUMP_FORWARD] = {106, 3, 1},
    [HAPTIC_PUMP_CYCLE] = {109, 5, 1},
    [HAPTIC_SLIDE_SMALL_BACK] = {114, 2, 1},
    [HAPTIC_SLIDE_SMALL_FORWARD] = {116, 3, 1},
    [HAPTIC_SLIDE_SMALL_CYCLE] = {119, 5, 1},
    [HAPTIC_BREECH_OPEN] = {124, 2, 1},
    [HAPTIC_BREECH_CLOSE] = {126, 2, 1},
    [HAPTIC_RELOAD_ROUND] = {128, 2, 1},
    [HAPTIC_RELOAD_SHELL] = {130, 2, 1},
    [HAPTIC_BOW_RELEASE] = {132, 4, 1},
    [HAPTIC_BOW_NOCK] = {136, 2, 1},
    [HAPTIC_BOW_CREAK] = {138, 1, 1},
    [HAPTIC_BOW_LETDOWN] = {139, 1, 1},
    [HAPTIC_THROW] = {140, 1, 1},
    [HAPTIC_THROW_FLICK] = {141, 1, 1},
    [HAPTIC_BOLAS] = {142, 2, 1},
    [HAPTIC_FUSE_LIGHT] = {144, 2, 1},
    [HAPTIC_RAG_LIGHT] = {146, 1, 1},
    [HAPTIC_EXPLOSION_FAR] = {147, 3, 1},
    [HAPTIC_EXPLOSION_ROLL] = {150, 1, 2},
    [HAPTIC_BOTTLE_BURST] = {151, 2, 1},
    [HAPTIC_MELEE_SWING] = {153, 1, 1},
    [HAPTIC_MELEE_SWING_HEAVY] = {154, 1, 1},
    [HAPTIC_IMPACT_BLADE] = {155, 2, 1},
    [HAPTIC_IMPACT_CHOP] = {157, 2, 1},
    [HAPTIC_IMPACT_BLUNT] = {159, 2, 1},
    [HAPTIC_PUNCH_SWING] = {161, 1, 1},
    [HAPTIC_PUNCH_IMPACT] = {162, 3, 1},
    [HAPTIC_PUNCH_IMPACT_FACE] = {165, 3, 1},
    [HAPTIC_PUNCH_FINISHER] = {168, 4, 1},
    [HAPTIC_PUNCH_BLOCKED] = {172, 2, 1},
    [HAPTIC_PUNCH_MISS] = {174, 2, 1},
    [HAPTIC_MELEE_MISS] = {176, 1, 1},
    [HAPTIC_MELEE_MISS_HEAVY] = {177, 2, 1},
    [HAPTIC_MELEE_BLOCKED] = {179, 2, 1},
    [HAPTIC_IMPACT_BLADE_DEEP] = {181, 3, 1},
    [HAPTIC_LASSO_THROW] = {184, 1, 1},
    [HAPTIC_ROPE_CATCH] = {185, 2, 1},
    [HAPTIC_ROPE_JERK] = {187, 1, 1},
    [HAPTIC_CAST] = {188, 2, 1},
    [HAPTIC_FISH_BITE] = {190, 2, 1},
    [HAPTIC_FISH_TUG] = {192, 1, 1},
    [HAPTIC_HEARTBEAT] = {193, 2, 1},
    [HAPTIC_DEADEYE_IN] = {195, 1, 1},
    [HAPTIC_DEADEYE_OUT] = {196, 1, 1},
    [HAPTIC_HOOF_DIRT] = {197, 2, 4},
    [HAPTIC_HOOF_MUD] = {199, 3, 4},
    [HAPTIC_HOOF_STONE] = {202, 3, 4},
    [HAPTIC_HOOF_WOOD] = {205, 3, 4},
    [HAPTIC_HOOF_SNOW] = {208, 3, 4},
    [HAPTIC_HOOF_SAND] = {211, 2, 4},
    [HAPTIC_HOOF_WATER] = {213, 3, 4},
    [HAPTIC_HORSE_HEARTBEAT] = {216, 2, 1},
    [HAPTIC_HORSE_BREATH] = {218, 1, 1},
    [HAPTIC_HORSE_REAR] = {219, 2, 1},
    [HAPTIC_RAIL_CLACK] = {221, 3, 1},
    [HAPTIC_WAGON_RUT] = {224, 2, 1},
    [HAPTIC_HIT_BULLET] = {226, 3, 1},
    [HAPTIC_HIT_MELEE] = {229, 2, 1},
    [HAPTIC_HIT_ANIMAL] = {231, 3, 1},
    [HAPTIC_HIT_FALL] = {234, 2, 1},
    [HAPTIC_GUNFIRE_NEAR] = {236, 2, 1},
    [HAPTIC_HIT_CONFIRM] = {238, 1, 1},
    [HAPTIC_SHIVER] = {239, 2, 1},
    [HAPTIC_STEP_GROUND] = {241, 2, 4},
    [HAPTIC_STEP_GRASS] = {243, 2, 4},
    [HAPTIC_STEP_MUD] = {245, 3, 4},
    [HAPTIC_STEP_STONE] = {248, 3, 4},
    [HAPTIC_STEP_GRAVEL] = {251, 6, 4},
    [HAPTIC_STEP_WOOD] = {257, 4, 4},
    [HAPTIC_STEP_SNOW] = {261, 4, 4},
    [HAPTIC_STEP_SAND] = {265, 2, 4},
    [HAPTIC_STEP_WATER] = {267, 3, 4},
    [HAPTIC_BRUSH_IN] = {270, 2, 3},
    [HAPTIC_EXPLOSION_FIRE] = {272, 3, 2},
    [HAPTIC_EXPLOSION_SMALL] = {275, 2, 3},
    [HAPTIC_THUNDER_STRIKE] = {277, 4, 2},
    [HAPTIC_WADE_PUSH] = {281, 2, 4},
    [HAPTIC_BRUSH] = {283, 2, 4},
    [HAPTIC_SPLASH] = {285, 3, 2},
    [HAPTIC_SWIM_PULL] = {288, 2, 3},
    [HAPTIC_SWIM_KICK] = {290, 2, 3},
    [HAPTIC_HORSE_PADDLE] = {292, 2, 3},
    [HAPTIC_WATER_ENTRY] = {294, 3, 2},
    [HAPTIC_HOOF_GROUND] = {297, 2, 4},
    [HAPTIC_HOOF_GRASS] = {299, 3, 4},
    [HAPTIC_HOOF_GRAVEL] = {302, 6, 4},
    [HAPTIC_LAND] = {308, 2, 1},
    [HAPTIC_CLIMB_GRAB] = {310, 2, 1},
    [HAPTIC_DOOR_OPEN] = {312, 2, 1},
    [HAPTIC_WHISTLE_ACK] = {314, 4, 1},
    [HAPTIC_GUN_DRAW] = {318, 2, 1},
    [HAPTIC_GUN_HOLSTER] = {320, 3, 1},
    [HAPTIC_FISH_HOOKED] = {323, 2, 1},
    [HAPTIC_REEL_CLICK] = {325, 1, 1},
    [HAPTIC_LINE_SNAP] = {326, 3, 1},
    [HAPTIC_LINE_SLACK] = {329, 1, 1},
    [HAPTIC_FISH_LANDED] = {330, 2, 1},
    [HAPTIC_FISH_FLOP] = {332, 2, 1},
    [HAPTIC_DEADEYE_MARK] = {334, 1, 1},
    [HAPTIC_HONOR_UP] = {335, 2, 1},
    [HAPTIC_HONOR_DOWN] = {337, 1, 1},
    [HAPTIC_KNIFE_TAP] = {338, 2, 1},
    [HAPTIC_KNIFE_FINGER] = {340, 3, 1},
    [HAPTIC_CHIPS] = {343, 3, 1},
    [HAPTIC_KNOCK] = {346, 2, 1},
    [HAPTIC_CARD_SLIDE] = {348, 1, 1},
    [HAPTIC_CARD_RIFFLE] = {349, 12, 1},
    [HAPTIC_DOMINO_CLACK] = {361, 2, 1},
    [HAPTIC_HORSE_PAT] = {363, 2, 1},
    [HAPTIC_REIN_PULL] = {365, 2, 1},
    [HAPTIC_RAIN_DROP] = {367, 2, 4},
    [HAPTIC_BITE] = {369, 2, 1},
    [HAPTIC_GULP] = {371, 2, 1},
    [HAPTIC_PUFF] = {373, 1, 1},
    [HAPTIC_BRUSH_STROKE] = {374, 1, 1},
    [HAPTIC_HORSE_FEED] = {375, 2, 1},
    [HAPTIC_STOW] = {377, 2, 1},
    [HAPTIC_HEAVE] = {379, 1, 1},
    [HAPTIC_PLUCK] = {380, 5, 3},
    [HAPTIC_CLOTH_RUB] = {385, 1, 1},
    [HAPTIC_SKIN_CUT] = {386, 2, 1},
    [HAPTIC_SCRUB] = {388, 1, 1},
    [HAPTIC_CRAFT_TAP] = {389, 2, 1},
    [HAPTIC_SIZZLE] = {391, 1, 1},
    [HAPTIC_SPUR] = {392, 2, 1},
    [HAPTIC_WHEEL_TICK] = {394, 1, 1},
    [HAPTIC_HAIL_DROP] = {395, 2, 4},
    [HAPTIC_WIND_GUST] = {397, 2, 3},
    [HAPTIC_THUNDER_ROLL] = {399, 2, 2},
    [HAPTIC_TRAIN_PASS] = {401, 2, 2},
    [HAPTIC_CARRY_SHIFT] = {403, 2, 1},
    [HAPTIC_HORSE_MOUNT] = {405, 3, 1},
    [HAPTIC_WAGON_MOUNT] = {408, 3, 1},
};

/* a weapon, by its name's hash. Strengths are 0 (free) .. 8 along the trigger's ten zones */
enum { FEEL_GUN, FEEL_AUTO, FEEL_BOW, FEEL_THROW, FEEL_TENSION };
typedef struct {
    uint32_t hash;
    uint8_t kind;
    uint8_t dead;          /* empty, its trigger does nothing; other guns' hammer falls */
    uint8_t aim[10];       /* L2 */
    uint8_t pull[10];      /* R2 up to the shot */
    uint8_t work[10];      /* R2 to cock it or work its action before the next shot */
    uint8_t kick[8];       /* the shot in R2: strength by strength, 0 ends it */
    uint8_t kick_ms, kick_hz;
    uint8_t slack, tense;  /* bow, lasso, rod: R2 at no strain and at full strain */
    uint8_t shot, action;  /* HAPTIC_* */
    uint16_t action_ms;    /* the action's, this long after the shot */
} feel_gun;
static const feel_gun feel_guns[] = { /* by hash */
    /* WEAPON_PISTOL_VOLCANIC */
    {0x020d13ff, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 1, 3, 6, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 3, 3, 4, 0, 0, 0}, {5, 3, 1}, 12, 70, 0, 0, HAPTIC_SHOT_PISTOL_LIGHT, HAPTIC_LEVER_CYCLE, 120},
    /* WEAPON_REVOLVER_DOUBLEACTION_MICAH */
    {0x02300c65, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 2, 3, 3, 4, 5, 6, 8, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 6, 3, 1}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_SCHOFIELD_CALLOWAY */
    {0x0247e783, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 5, 7, 0, 0, 0, 0, 0}, {0, 2, 3, 4, 5, 6, 7, 0, 0, 0}, {8, 7, 4, 2}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_HAMMER_COCK_AUTO, 160},
    /* WEAPON_BOW_IMPROVED */
    {0x06e0f12b, FEEL_BOW, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {6, 3, 1}, 14, 130, 4, 8, HAPTIC_BOW_RELEASE, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_DOUBLEACTION */
    {0x0797fbf5, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 2, 3, 4, 6, 7, 8, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 6, 3, 1}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_NAVY */
    {0x07e945c8, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 5, 6, 0, 0, 0, 0, 0}, {0, 2, 3, 4, 5, 6, 7, 0, 0, 0}, {7, 5, 2, 1}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_HAMMER_COCK_AUTO, 160},
    /* WEAPON_REVOLVER_CATTLEMAN */
    {0x169f59f7, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 6, 7, 0, 0, 0, 0, 0}, {0, 2, 3, 4, 5, 6, 7, 0, 0, 0}, {8, 7, 4, 2}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_HAMMER_COCK_AUTO, 160},
    /* WEAPON_REVOLVER_CATTLEMAN_MEXICAN */
    {0x16d655f7, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 5, 6, 0, 0, 0, 0, 0}, {0, 2, 3, 4, 5, 6, 7, 0, 0, 0}, {8, 7, 4, 2}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_HAMMER_COCK_AUTO, 160},
    /* WEAPON_SHOTGUN_SAWEDOFF */
    {0x1765a8f8, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 0, 1, 2, 6, 8, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 7, 4, 1}, 18, 28, 0, 0, HAPTIC_SHOT_SHOTGUN, HAPTIC_NONE, 0},
    /* WEAPON_SHOTGUN_DOUBLEBARREL_EXOTIC */
    {0x2250e150, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 0, 1, 2, 6, 8, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 8, 5, 2}, 22, 25, 0, 0, HAPTIC_SHOT_SHOTGUN, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_DOUBLEACTION_EXOTIC */
    {0x23c706cd, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 2, 3, 4, 5, 6, 7, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 6, 3, 1}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_NONE, 0},
    /* WEAPON_SHOTGUN_PUMP */
    {0x31b7b9fe, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 2, 6, 8, 0, 0, 0, 0}, {0, 3, 4, 4, 4, 4, 5, 0, 0, 0}, {8, 8, 7, 4, 2}, 22, 25, 0, 0, HAPTIC_SHOT_SHOTGUN, HAPTIC_PUMP_CYCLE, 250},
    /* WEAPON_THROWN_BOLAS */
    {0x44a09550, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_BOLAS, HAPTIC_NONE, 0},
    /* WEAPON_SNIPERRIFLE_ROLLINGBLOCK_EXOTIC */
    {0x4e328256, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 0, 0, 1, 3, 0, 0, 0, 0, 0}, {0, 3, 4, 5, 6, 7, 0, 0, 0, 0}, {8, 8, 6, 3, 1}, 22, 28, 0, 0, HAPTIC_SHOT_SNIPER, HAPTIC_HAMMER_COCK_AUTO, 300},
    /* WEAPON_SNIPERRIFLE_CARCANO */
    {0x53944780, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 1, 2, 6, 8, 0, 0, 0}, {0, 6, 5, 1, 1, 2, 4, 6, 0, 0}, {8, 8, 5, 3, 1}, 20, 30, 0, 0, HAPTIC_SHOT_RIFLE, HAPTIC_BOLT_CYCLE, 250},
    /* WEAPON_THROWN_THROWING_KNIVES_POISON */
    {0x53f7666f, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW_FLICK, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_LEMAT */
    {0x5b2d26b5, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 7, 8, 0, 0, 0, 0, 0}, {0, 3, 4, 5, 6, 7, 8, 0, 0, 0}, {8, 8, 5, 2}, 16, 36, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_HAMMER_COCK_AUTO, 160},
    /* WEAPON_PISTOL_M1899 */
    {0x5b78b8dd, FEEL_GUN, 1, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 1, 3, 5, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {7, 4, 1}, 12, 60, 0, 0, HAPTIC_SHOT_PISTOL, HAPTIC_SLIDE_CYCLE, 15},
    /* WEAPON_THROWN_THROWING_KNIVES_IMPROVED */
    {0x5f4bd661, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW_FLICK, HAPTIC_NONE, 0},
    /* WEAPON_TURRET_CANNON */
    {0x5fe99c93, FEEL_GUN, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 4, 6, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 8, 7, 5, 3, 1}, 30, 18, 0, 0, HAPTIC_CANNON, HAPTIC_NONE, 0},
    /* WEAPON_SHOTGUN_REPEATING */
    {0x63ca782a, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 2, 6, 8, 0, 0, 0, 0}, {0, 3, 5, 6, 6, 6, 7, 0, 0, 0}, {8, 8, 7, 4, 2}, 22, 25, 0, 0, HAPTIC_SHOT_SHOTGUN, HAPTIC_LEVER_CYCLE_BIG, 230},
    /* WEAPON_RIFLE_SPRINGFIELD */
    {0x63f46de6, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 0, 1, 2, 6, 0, 0, 0, 0, 0}, {0, 3, 4, 5, 6, 7, 0, 0, 0, 0}, {8, 8, 6, 3, 1}, 22, 28, 0, 0, HAPTIC_SHOT_SNIPER, HAPTIC_HAMMER_COCK_AUTO, 300},
    /* WEAPON_PISTOL_SEMIAUTO */
    {0x657065d6, FEEL_GUN, 1, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 1, 2, 4, 6, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {7, 4, 1}, 12, 60, 0, 0, HAPTIC_SHOT_PISTOL, HAPTIC_SLIDE_CYCLE, 15},
    /* WEAPON_SHOTGUN_SEMIAUTO */
    {0x6d9bb970, FEEL_GUN, 1, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 2, 4, 7, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 7, 5, 2}, 20, 28, 0, 0, HAPTIC_SHOT_SHOTGUN, HAPTIC_LONG_RECOIL_CYCLE, 30},
    /* WEAPON_SHOTGUN_DOUBLEBARREL */
    {0x6dfa071b, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 0, 1, 2, 6, 8, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 8, 5, 2}, 22, 25, 0, 0, HAPTIC_SHOT_SHOTGUN, HAPTIC_NONE, 0},
    /* WEAPON_THROWN_MOLOTOV */
    {0x7067e7a7, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 3, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_REPEATER_EVANS */
    {0x7194721e, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 2, 6, 7, 0, 0, 0, 0}, {0, 3, 5, 6, 7, 5, 6, 0, 0, 0}, {8, 6, 4, 2, 1}, 18, 36, 0, 0, HAPTIC_SHOT_REPEATER, HAPTIC_LEVER_CYCLE, 200},
    /* WEAPON_RIFLE_BOLTACTION */
    {0x772c8dd6, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 1, 2, 6, 8, 0, 0, 0}, {0, 6, 5, 1, 1, 2, 4, 6, 0, 0}, {8, 8, 5, 3, 1}, 20, 30, 0, 0, HAPTIC_SHOT_RIFLE, HAPTIC_BOLT_CYCLE, 250},
    /* WEAPON_LASSO */
    {0x7a8a724a, FEEL_TENSION, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 1, 2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 3, 7, HAPTIC_LASSO_THROW, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_SCHOFIELD */
    {0x7bbd1ff6, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 6, 8, 0, 0, 0, 0, 0}, {0, 2, 3, 4, 5, 6, 7, 0, 0, 0}, {8, 7, 4, 2}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_HAMMER_COCK_AUTO, 160},
    /* WEAPON_THROWN_TOMAHAWK_ANCIENT */
    {0x7f23b6c7, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 4, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_DOUBLEACTION_GAMBLER */
    {0x83dd5617, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 2, 3, 4, 5, 6, 7, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 6, 3, 1}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_NONE, 0},
    /* WEAPON_PISTOL_MAUSER */
    {0x8580c63e, FEEL_GUN, 1, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 2, 2, 3, 4, 6, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {7, 4, 1}, 12, 60, 0, 0, HAPTIC_SHOT_PISTOL, HAPTIC_SLIDE_CYCLE, 15},
    /* WEAPON_BOW */
    {0x88a8505c, FEEL_BOW, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {6, 3, 1}, 14, 130, 3, 8, HAPTIC_BOW_RELEASE, HAPTIC_NONE, 0},
    /* WEAPON_PISTOL_FLAREGUN */
    {0x8baa77b4, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 3, 4, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {5, 3, 1}, 16, 45, 0, 0, HAPTIC_SHOT_FLARE, HAPTIC_NONE, 0},
    /* WEAPON_REPEATER_HENRY */
    {0x95b24592, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 3, 7, 8, 0, 0, 0, 0}, {0, 2, 4, 5, 5, 5, 6, 0, 0, 0}, {8, 8, 5, 2, 1}, 18, 36, 0, 0, HAPTIC_SHOT_REPEATER, HAPTIC_LEVER_CYCLE, 200},
    /* WEAPON_RIFLE_ELEPHANT */
    {0x99a23408, FEEL_GUN, 0, {1, 1, 1, 2, 3, 3, 3, 3, 3, 3}, {0, 0, 1, 2, 6, 8, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {8, 8, 8, 6, 3, 1}, 24, 22, 0, 0, HAPTIC_SHOT_ELEPHANT, HAPTIC_NONE, 0},
    /* WEAPON_THROWN_TOMAHAWK */
    {0xa5e972d7, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 4, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_THROWN_DYNAMITE */
    {0xa64daa5e, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 3, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_REPEATER_WINCHESTER */
    {0xa84762ec, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 2, 6, 7, 0, 0, 0, 0}, {0, 2, 4, 5, 5, 5, 6, 0, 0, 0}, {8, 7, 5, 2, 1}, 18, 36, 0, 0, HAPTIC_SHOT_REPEATER, HAPTIC_LEVER_CYCLE, 200},
    /* WEAPON_FISHINGROD */
    {0xaba87754, FEEL_TENSION, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 1, 1, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 2, 7, HAPTIC_CAST, HAPTIC_NONE, 0},
    /* WEAPON_THROWN_MOLOTOV_VOLATILE */
    {0xb274389e, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 3, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_TURRET_MAXIM */
    {0xb8da7676, FEEL_AUTO, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 3, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {6}, 20, 9, 0, 0, HAPTIC_SHOT_GATLING, HAPTIC_NONE, 0},
    /* WEAPON_THROWN_THROWING_KNIVES */
    {0xd2718d48, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW_FLICK, HAPTIC_NONE, 0},
    /* WEAPON_LASSO_REINFORCED */
    {0xd7736a50, FEEL_TENSION, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 1, 2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 4, 8, HAPTIC_LASSO_THROW, HAPTIC_NONE, 0},
    /* WEAPON_TURRET_GATLING */
    {0xda8580ed, FEEL_AUTO, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 3, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {6}, 20, 7, 0, 0, HAPTIC_SHOT_GATLING, HAPTIC_NONE, 0},
    /* WEAPON_THROWN_POISONBOTTLE */
    {0xdd8e0d05, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 3, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_RIFLE_VARMINT */
    {0xddf7bc1e, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 1, 3, 6, 0, 0, 0, 0, 0}, {0, 1, 2, 2, 2, 2, 3, 0, 0, 0}, {3, 1}, 10, 80, 0, 0, HAPTIC_SHOT_VARMINT, HAPTIC_SLIDE_SMALL_CYCLE, 150},
    /* WEAPON_THROWN_DYNAMITE_VOLATILE */
    {0xde1196f6, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 3, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_THROWN_TOMAHAWK_IMPROVED */
    {0xe0ce459c, FEEL_THROW, 0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 2, 3, 4, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0}, 0, 0, 0, 0, HAPTIC_THROW, HAPTIC_NONE, 0},
    /* WEAPON_REVOLVER_SCHOFIELD_GOLDEN */
    {0xe195d259, FEEL_GUN, 0, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 1, 5, 7, 0, 0, 0, 0, 0}, {0, 2, 3, 4, 5, 6, 7, 0, 0, 0}, {8, 7, 4, 2}, 16, 40, 0, 0, HAPTIC_SHOT_REVOLVER, HAPTIC_HAMMER_COCK_AUTO, 160},
    /* WEAPON_SNIPERRIFLE_ROLLINGBLOCK */
    {0xe1d2b317, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 0, 0, 1, 4, 0, 0, 0, 0, 0}, {0, 3, 4, 5, 6, 7, 0, 0, 0, 0}, {8, 8, 6, 3, 1}, 22, 28, 0, 0, HAPTIC_SHOT_SNIPER, HAPTIC_HAMMER_COCK_AUTO, 300},
    /* WEAPON_REPEATER_CARBINE */
    {0xf5175ba1, FEEL_GUN, 0, {1, 1, 1, 2, 2, 2, 2, 2, 2, 2}, {0, 1, 1, 2, 6, 7, 0, 0, 0, 0}, {0, 2, 4, 5, 5, 5, 6, 0, 0, 0}, {8, 6, 4, 2, 1}, 18, 36, 0, 0, HAPTIC_SHOT_REPEATER, HAPTIC_LEVER_CYCLE, 200},
};
#define FEEL_GUNS (sizeof(feel_guns) / sizeof(*feel_guns))

#endif
