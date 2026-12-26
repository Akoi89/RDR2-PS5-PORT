/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * src/pictures.h: the name found in a made-up pair of pictures, what is made of it, and broken files. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../../src/pictures.h"

static int g_all, g_bad;
#define CHECK(ok) (g_all++, (ok) ? (void)0 : (g_bad++, (void)printf("FAIL line %d: %s\n", __LINE__, #ok)))
enum { W = 960, H = 540, X0 = 60, X1 = 420, Y0 = 130, Y1 = 260 };
static char g_dir[256];
static const char *in(const char *name)
{
    static char path[4][300];
    static int k;
    snprintf(path[k = (k + 1) % 4], sizeof(path[0]), "%s/%s", g_dir, name);
    return path[k];
}
static void save(const char *name, const picture *p)
{
    FILE *f = fopen(in(name), "wb");
    CHECK(f && !pic_png(f, p));
    fclose(f);
}
static uint8_t *at(const picture *p, int x, int y) { return p->px + 4 * (y * p->w + x); }
static int alike(const uint8_t *a, const uint8_t *b, int by)
{
    return abs(a[0] - b[0]) <= by && abs(a[1] - b[1]) <= by && abs(a[2] - b[2]) <= by;
}

int main(void)
{
    picture plain = pic_new(W, H), with = pic_new(W, H), got, name;
    snprintf(g_dir, sizeof(g_dir), "%s/pictures-XXXXXX", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
    CHECK(mkdtemp(g_dir) != NULL);
    mkdir(in("assets"), 0777), mkdir(in("assets/game"), 0777);
    srand(5);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint8_t *p = at(&plain, x, y), *q = at(&with, x, y);
            const int rim = x == X0 || x == X1 || y == Y0 || y == Y1; /* half as strong as the paint inside it */
            p[0] = (uint8_t)(190 + rand() % 12), p[1] = (uint8_t)(rand() % 12), p[2] = 18, p[3] = 255;
            memcpy(q, p, 4);
            if (x < X0 || x > X1 || y < Y0 || y > Y1)
                continue;
            if (rim)
                q[0] /= 2, q[1] /= 2, q[2] /= 2;
            else if (x > 380 && x < 400 && y > 150 && y < 240)
                continue; /* a letter in just the artwork's red */
            else
                q[0] = q[1] = q[2] = x > 80 && x < 360 && y > 150 && y < 240 ? 250 : 0;
        }
    for (int i = 0; i < 9; i++) /* a speck far off, and one in the name's rows */
        at(&with, 900 + i % 3, 500 + i / 3)[1] = 250, at(&with, 700 + i % 3, 200 + i / 3)[1] = 250;

    /* a PNG of ours reads back as it was */
    save("pic0.png", &plain), save("pic1.png", &with);
    got = pic_read(in("pic1.png"));
    CHECK(got.px && got.w == W && got.h == H && !memcmp(got.px, with.px, W * H * 4));
    free(got.px);

    name = pic_name(&plain, &with);
    CHECK(name.px && name.w == X1 - X0 + 1 && name.h == Y1 - Y0 + 1);
    CHECK(at(&name, 100, 60)[3] == 255 && at(&name, 100, 60)[0] == 250);
    CHECK(at(&name, 330, 60)[3] == 255 && alike(at(&name, 330, 60), at(&plain, 390, 190), 0)); /* the red letter stays */
    CHECK(at(&name, 0, 60)[3] > 120 && at(&name, 0, 60)[3] < 136 && at(&name, 0, 60)[0] == 0);  /* the rim lets half through */
    { /* and put back where it was it gives the second picture */
        picture back = pic_new(W, H);
        int off = 0;
        memcpy(back.px, plain.px, W * H * 4);
        pic_over(&back, &name, X0, Y0);
        for (int y = Y0; y <= Y1; y++)
            for (int x = X0; x <= X1; x++)
                off += !alike(at(&back, x, y), at(&with, x, y), 8);
        CHECK(off == 0);
        pic_over(&back, &name, W - 20, H - 20), pic_over(&back, &name, -300, -100); /* over the edges */
        free(back.px);
    }
    free(name.px);
    name = pic_name(&plain, &plain);
    CHECK(!name.px);

    /* no word for the tile: nothing is made */
    CHECK(pictures_make(g_dir, g_dir) != 0 && access(in(PICTURES_FILE), F_OK) && access(in(PICTURES_ICON), F_OK));
    {
        static uint8_t word[512 * 96];
        FILE *f = fopen(in("assets/game/label"), "wb");
        memset(word + 512 * 40, 255, 512 * 10);
        CHECK(f && fwrite(word, 1, sizeof(word), f) == sizeof(word));
        fclose(f);
    }
    CHECK(pictures_make(g_dir, g_dir) == 0);
    got = pic_read(in(PICTURES_ICON));
    CHECK(got.px && got.w == ICON && got.h == ICON);
    if (got.px) {
        CHECK(at(&got, 100, ICON - 96 + 45)[0] == 255 && at(&got, 100, ICON - 96 + 45)[1] == 180); /* the word */
        CHECK(at(&got, 20, 20)[0] > 180 && at(&got, 20, ICON - 5)[0] < 20);
        free(got.px);
    }
    {
        struct stat st;
        CHECK(!stat(in(PICTURES_FILE), &st) &&
              st.st_size == 20 + PICTURES_WIDE * PICTURES_HIGH * 3 + (off_t)PICTURES_NAME * (PICTURES_NAME * (Y1 - Y0 + 1) / (X1 - X0 + 1)) * 4);
        CHECK((st.st_mode & 0777) == 0777);
    }

    /* files cut short, and with bytes changed */
    unlink(in(PICTURES_FILE));
    for (int i = 0; i < 40; i++) {
        static uint8_t all[3 << 20];
        FILE *f;
        size_t n;
        save("pic1.png", &with);
        f = fopen(in("pic1.png"), "rb"), n = fread(all, 1, sizeof(all), f), fclose(f);
        for (int k = 0; k < 6; k++)
            all[rand() % (i % 2 ? 60 : (int)n)] = (uint8_t)rand();
        f = fopen(in("pic1.png"), "wb"), fwrite(all, 1, i % 4 ? n : (size_t)rand() % n, f), fclose(f);
        got = pic_read(in("pic1.png"));
        free(got.px);
    }
    CHECK(access(in(PICTURES_FILE), F_OK) != 0);
    free(plain.px), free(with.px);
    {
        char gone[300];
        snprintf(gone, sizeof(gone), "rm -r '%s'", g_dir);
        CHECK(system(gone) == 0);
    }
    printf("pictures: %d/%d checks passed\n", g_all - g_bad, g_all);
    return g_bad != 0;
}
