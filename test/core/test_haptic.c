#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../../core/haptic.h"
static int bad, all;
#define CHECK(c) do { all++; if (!(c)) bad++, printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } while (0)
#define N 256
static haptic_mix m;
static int16_t b[2 * N];

/* plays until it is over: how loud each side got, and for how many ms */
static int play(int id, float gain, float peak[2])
{
    int blocks = 0;
    peak[0] = peak[1] = 0;
    haptic_play(&m, id, gain);
    for (; haptic_block(&m, b, N) && blocks < 8000; blocks++)
        for (int i = 0; i < 2 * N; i++)
            peak[i & 1] = fmaxf(peak[i & 1], fabsf(b[i] / 32767.0f));
    return blocks * N * 1000 / HAPTIC_RATE;
}

int main(void)
{
    float p[2];
    for (float t = 0; t < 3; t += 0.0101f)
        CHECK(fabsf(haptic_sin(t) - sinf(t * 6.2831853f)) < 2e-5f);
    for (int id = 1; id < HAPTIC_COUNT; id++)
        for (int take = 0; take < haptic_recipes[id].takes; take++) {
            const int ms = play(id, 1, p);
            CHECK(ms > 0 && ms < 8000);
            CHECK(p[0] + p[1] > 0.02f);
        }
    /* deep noise isn't blown up by its filters (once 22 dB too loud) */
    play(HAPTIC_EXPLOSION_ROLL, 1, p);
    CHECK(p[0] > 0.15f && p[0] < 0.7f);
    play(HAPTIC_WIND_GUST, 1, p);
    CHECK(p[0] > 0.15f && p[0] < 0.7f);
    /* half the strength is half as loud, a shot is in the hand that fires it */
    float half[2];
    memset(&m, 0, sizeof(m)), play(HAPTIC_SHOT_PISTOL_LIGHT, 0.5f, half);
    memset(&m, 0, sizeof(m)), play(HAPTIC_SHOT_PISTOL_LIGHT, 1, p);
    CHECK(fabsf(half[1] / p[1] - 0.5f) < 0.03f && p[1] > 1.5f * p[0]);
    /* nonsense plays nothing */
    haptic_play(&m, 0, 1), haptic_play(&m, -1, 1), haptic_play(&m, HAPTIC_COUNT, 1), haptic_play(&m, 1, NAN);
    haptic_play(&m, 1, -1);
    CHECK(!haptic_block(&m, b, N));
    for (int i = 0; i < 2 * N; i++)
        CHECK(!b[i]);
    /* more than it can hold, asked at once and again: no overrun, and it ends */
    for (int i = 0; i < 100; i++) {
        haptic_play(&m, 1 + i % (HAPTIC_COUNT - 1), 5);
        if (i % 7 == 0)
            haptic_block(&m, b, N);
    }
    int blocks = 0;
    while (haptic_block(&m, b, N) && blocks < 8000)
        blocks++;
    CHECK(blocks > 0 && blocks < 8000);
    /* the game's rumble: comes in, stays, goes */
    uint8_t motor[2];
    haptic_rumble(&m, 255, 0);
    for (int i = 0; i < 20; i++)
        CHECK(haptic_block(&m, b, N));
    haptic_motors(b, N, motor);
    CHECK(motor[0] > 150 && motor[0] > motor[1]);
    haptic_rumble(&m, 0, 0);
    for (blocks = 0; haptic_block(&m, b, N) && blocks < 1000;)
        blocks++;
    CHECK(blocks > 1 && blocks < 60);
    haptic_motors(b, N, motor);
    CHECK(motor[0] < 5 && motor[1] < 5);
    /* every weapon's shot and action are recipes that exist */
    for (unsigned i = 0; i < FEEL_GUNS; i++)
        CHECK(feel_guns[i].shot > 0 && feel_guns[i].shot < HAPTIC_COUNT && feel_guns[i].action < HAPTIC_COUNT);
    printf("haptic: %d/%d checks passed\n", all - bad, all);
    return bad != 0;
}
