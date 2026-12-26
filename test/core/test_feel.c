#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../../core/feel.h"
static int bad, all;
#define CHECK(c) do { all++; if (!(c)) bad++, printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } while (0)
/* every effect has to be one the controller accepts */
static int legal(const feel_fx *f)
{
    const uint8_t *p = f->p;
    int any = 0, fits = 1;
    switch (f->mode) {
    case FX_OFF: return 1;
    case FX_VIBRATION: return p[0] <= 9 && p[1] >= 1 && p[1] <= 8 && p[2];
    case FX_ZONES:
        for (int i = 0; i < 10; i++)
            any |= p[i], fits &= p[i] <= 8;
        return any && fits;
    }
    return 0;
}
static int most(const feel_fx *f)
{
    int v = 0;
    for (int i = 0; i < 10; i++)
        v = f->p[i] > v ? f->p[i] : v;
    return v;
}
#define CATTLEMAN 0x169f59f7u
#define DOUBLEBARREL 0x6dfa071bu
int main(void)
{
    feel_fx w[2];
    const float odd[] = {0, 0.01f, 0.3f, 0.5f, 1, 7, -3, NAN};
    for (unsigned gun = 0; gun <= FEEL_GUNS; gun++) /* and one that isn't in the table */
        for (int hold = -1; hold <= HOLD_KINDS; hold += gun < FEEL_GUNS ? 4 : 1)
            for (int i = 0; i < 8; i++)
                for (int k = 0; k < 8; k++)
                    for (int c = 0; c < 8; c++) {
                        feel_in in = {gun < FEEL_GUNS ? feel_guns[gun].hash : 1, hold, c & 1, c >> 1 & 1, c >> 2 & 1,
                                      odd[k], odd[i], 0};
                        const feel_gun *g = feel_gun_of(in.weapon, hold);
                        feel_want(&in, 0, w);
                        CHECK(legal(&w[0]) && legal(&w[1]));
                        if (!g || !in.in_control || !(in.strength > 0)) CHECK(!w[0].mode && !w[1].mode);
                        for (int n = 1; g && n <= 8 && g->kick[n - 1]; n++)
                            { feel_want(&in, n, w); CHECK(legal(&w[1])); }
                    }
    for (unsigned i = 0; i < FEEL_GUNS; i++) {
        CHECK(!i || feel_guns[i - 1].hash < feel_guns[i].hash);
        CHECK(!feel_guns[i].kick[0] || (feel_guns[i].kick_ms && feel_guns[i].kick_hz));
        CHECK(!feel_guns[i].kick[7]);
    }
    for (int hold = 1; hold < HOLD_KINDS; hold++)
        CHECK(feel_gun_of(0, hold));
    CHECK(!feel_gun_of(0, HOLD_NOTHING) && feel_gun_of(CATTLEMAN, HOLD_BOW)->hash == CATTLEMAN);

    /* a shotgun breaks harder than a target rifle; cocking a hammer isn't firing it */
    feel_in in = {.weapon = DOUBLEBARREL, .in_control = 1, .strength = 1};
    feel_want(&in, 0, w);
    CHECK(most(&w[1]) == 8);
    in.weapon = 0xe1d2b317, feel_want(&in, 0, w); /* Rolling Block */
    CHECK(most(&w[1]) == 4);
    in.weapon = CATTLEMAN, feel_want(&in, 0, w);
    const feel_fx fire = w[1];
    in.uncocked = 1, feel_want(&in, 0, w);
    CHECK(!feel_same(&fire, &w[1]));
    /* empty: a revolver's hammer still falls, a self-loader's slide is back and its trigger dead */
    in.empty = 1, feel_want(&in, 0, w);
    CHECK(feel_same(&fire, &w[1]));
    in.weapon = 0x657065d6, feel_want(&in, 0, w);
    CHECK(!w[1].mode && w[0].mode);
    /* the bow gets heavier as it is drawn */
    in = (feel_in){.hold = HOLD_BOW, .in_control = 1, .strength = 1};
    feel_want(&in, 0, w);
    const int slack = most(&w[1]);
    in.strain = 1, feel_want(&in, 0, w);
    CHECK(most(&w[1]) == 8 && slack < 8);

    /* over time: one send per change; a shot kicks at once, dies down and is over */
    feel_state f = {0};
    feel_param e;
    uint64_t t = 1000000;
    in = (feel_in){.weapon = DOUBLEBARREL, .in_control = 1, .strength = 1};
    CHECK(feel_step(&f, &in, t, &e) && e.mask == 3 && e.command[1].mode == FX_ZONES);
    CHECK(!feel_step(&f, &in, t += 16000, &e));
    in.fired = 1;
    CHECK(feel_step(&f, &in, t += 1000, &e) && e.mask == 2 && e.command[1].mode == FX_VIBRATION);
    CHECK(e.command[1].p[1] == 8 && e.command[1].p[2] == 25);
    in.fired = 0;
    int sends = 0, last = 8;
    for (int i = 0; i < 20; i++)
        if (feel_step(&f, &in, t += 8000, &e)) {
            sends++;
            if (e.command[1].mode == FX_VIBRATION) { CHECK(e.command[1].p[1] < last); last = e.command[1].p[1]; }
        }
    CHECK(sends == 3 && e.mask == 0 && f.now[1].mode == FX_ZONES);
    /* a second barrel right after the first kicks from the start again */
    in.fired = 1, feel_step(&f, &in, t += 60000, &e), in.fired = 0, feel_step(&f, &in, t += 70000, &e);
    in.fired = 1;
    CHECK(feel_step(&f, &in, t += 1000, &e) && e.command[1].p[1] == 8);
    /* a cutscene lets go of both at once, even mid-kick */
    in.fired = 0, in.in_control = 0;
    CHECK(feel_step(&f, &in, t += 1000, &e) && e.mask == 3 && !e.command[0].mode && !e.command[1].mode);
    feel_forget(&f);
    CHECK(feel_step(&f, &in, t += 1000, &e) && e.mask == 3);
    /* changing weapon mid-kick doesn't carry the kick over */
    in.in_control = in.fired = 1, feel_step(&f, &in, t += 60000, &e);
    in.fired = 0, in.weapon = 0, in.hold = HOLD_NOTHING;
    CHECK(feel_step(&f, &in, t += 1000, &e) && !e.command[1].mode);

    /* the Gatling, a round every 143 ms, seen from 60 fps: one steady rattle at its rate */
    unsigned mounted = 0;
    for (unsigned i = 0; i < FEEL_GUNS; i++)
        if (feel_guns[i].kind == FEEL_AUTO && !mounted) mounted = feel_guns[i].hash;
    in = (feel_in){.weapon = mounted, .in_control = 1, .strength = 1};
    f = (feel_state){0};
    int rattles = 0, rounds = 0;
    for (int i = 0; i < 300; i++) {
        t += 16667, in.fired = i * 16667 / 143000 > (i - 1) * 16667 / 143000 && i;
        rounds += in.fired;
        if (feel_step(&f, &in, t, &e) && e.mask & 2) {
            rattles++;
            CHECK(i < 10 || (e.command[1].mode == FX_VIBRATION && e.command[1].p[2] >= 6 && e.command[1].p[2] <= 8));
        }
    }
    CHECK(rounds > 30 && rattles < 6 && f.now[1].mode == FX_VIBRATION);
    in.fired = 0;
    CHECK(feel_step(&f, &in, t += 300000, &e) && e.command[1].mode == FX_ZONES);

    /* drawing a bow is a stream of changes: never more than 20 a second */
    in = (feel_in){.hold = HOLD_BOW, .in_control = 1, .strength = 1};
    f = (feel_state){0};
    int sent = 0;
    for (int i = 0; i < 1000; i++)
        in.strain = (float)(i % 100) / 100, sent += feel_step(&f, &in, t += 1000, &e);
    CHECK(sent > 3 && sent <= 21);

    CHECK(feel_light(1, 0, 0, 0) == 0xc8c8c8 && feel_light(0, 0, 0, 0) == 0xc80000);
    CHECK(feel_light(1, 1, 1, 0) == 0xff0000 && feel_light(1, 1, 0, 400000) == 0x0000ff);
    CHECK(feel_light(1, 0, 1, 0) == 0xff9000 && feel_light(NAN, 0, 0, 0) == 0xc80000);
    printf("feel: %d/%d checks passed\n", all - bad, all);
    return bad != 0;
}
