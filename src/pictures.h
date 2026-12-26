/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * pictures.h: the launcher in the game's own artwork. Nothing of the game comes with this port, so the
 * pictures are made here, once, out of the copy that is installed: the one behind the launcher, the
 * game's name to go on it, and the launcher's tile. The console keeps two pictures of every PS4 title,
 * the artwork without the name on it (pic0) and with it (pic1): what differs is the name. */
#ifndef PORT_PICTURES_H
#define PORT_PICTURES_H

#include <sys/stat.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_NO_THREAD_LOCALS
#define STBI_ASSERT(x) ((void)0)
#include "stb_image.h"
#pragma GCC diagnostic pop

#define PICTURES_FILE "/assets/game1.pic" /* what launcher/pictures.hpp reads; a new look gets a new number */
#define PICTURES_ICON "/assets/game1.png"
enum { PICTURES_WIDE = 1920, PICTURES_HIGH = 1080, PICTURES_NAME = 660, ICON = 512, ICON_NAME = 384 };

typedef struct {
    int w, h;
    uint8_t *px; /* red, green, blue, how solid */
} picture;

/* Not access(): under /user that says no on firmware 14.23, to files that open. */
static int pic_there(const char *path)
{
    FILE *f = fopen(path, "rb");
    return f ? !fclose(f) : 0;
}

static picture pic_new(int w, int h)
{
    picture p = {w, h, w > 0 && h > 0 ? calloc((size_t)w * (size_t)h, 4) : NULL};
    return p;
}

static picture pic_read(const char *path)
{
    picture p = {0, 0, NULL};
    struct stat st;
    uint8_t *data = NULL;
    FILE *f = fopen(path, "rb");
    if (f && !fstat(fileno(f), &st) && st.st_size > 0 && st.st_size < 32 << 20 && (data = malloc((size_t)st.st_size)) &&
        fread(data, 1, (size_t)st.st_size, f) == (size_t)st.st_size)
        p.px = stbi_load_from_memory(data, (int)st.st_size, &p.w, &p.h, NULL, 4);
    if (f)
        fclose(f);
    free(data);
    return p;
}

/* The part at x, y as a picture of w times h: each pixel the mean of what it covers. */
static picture pic_part(const picture *from, double x, double y, double pw, double ph, int w, int h)
{
    picture to = pic_new(w, h);
    const double sx = pw / w, sy = ph / h;
    for (int j = 0; to.px && j < h; j++)
        for (int i = 0; i < w; i++) {
            const double x0 = x + i * sx, x1 = x0 + sx, y0 = y + j * sy, y1 = y0 + sy;
            double sum[4] = {0}, all = 0;
            uint8_t *out = to.px + 4 * ((size_t)j * (size_t)w + (size_t)i);
            for (int v = (int)y0; v < y1 && v < from->h; v++)
                for (int u = (int)x0; u < x1 && u < from->w; u++) {
                    const double l = u > x0 ? u : x0, r = u + 1 < x1 ? u + 1 : x1, t = v > y0 ? v : y0, b = v + 1 < y1 ? v + 1 : y1;
                    const uint8_t *in = from->px + 4 * ((size_t)v * (size_t)from->w + (size_t)u);
                    const double part = (r - l) * (b - t), solid = part * in[3];
                    all += part, sum[3] += solid;
                    for (int k = 0; k < 3; k++)
                        sum[k] += solid * in[k];
                }
            for (int k = 0; k < 3 && sum[3] > 0; k++)
                out[k] = (uint8_t)(sum[k] / sum[3] + 0.5);
            out[3] = all > 0 ? (uint8_t)(sum[3] / all + 0.5) : 0;
        }
    return to;
}

static void pic_over(picture *to, const picture *from, int x, int y)
{
    for (int j = 0; j < from->h; j++)
        for (int i = 0; i < from->w; i++) {
            const uint8_t *in = from->px + 4 * ((size_t)j * (size_t)from->w + (size_t)i);
            uint8_t *out;
            if (x + i < 0 || x + i >= to->w || y + j < 0 || y + j >= to->h)
                continue;
            out = to->px + 4 * ((size_t)(y + j) * (size_t)to->w + (size_t)(x + i));
            for (int k = 0; k < 3; k++)
                out[k] = (uint8_t)((in[k] * in[3] + out[k] * (255 - in[3]) + 127) / 255);
        }
}

/* The game's name, cut out of the picture that has it. Its rim is dark paint of uneven strength on the
 * artwork; everything inside the rim is solid, also where it happens to have the artwork's colour. */
static picture pic_name(const picture *plain, const picture *with)
{
    const size_t n = (size_t)plain->w * (size_t)plain->h;
    picture name = {0, 0, NULL};
    uint8_t *out = calloc(n, 1); /* 1: outside the name */
    uint32_t *todo = malloc(n * sizeof(*todo));
    int x0 = plain->w, x1 = -1, y0 = plain->h, y1 = -1;
    size_t left = 0;
#define APART(i) (abs(plain->px[4 * (i)] - with->px[4 * (i)]) + abs(plain->px[4 * (i) + 1] - with->px[4 * (i) + 1]) + \
                  abs(plain->px[4 * (i) + 2] - with->px[4 * (i) + 2]) > 36)
    /* the rows where the pictures differ most, then the columns there: single specks elsewhere don't count */
    for (int y = 0, from = -1, most = 0, sum = 0; out && todo && y <= plain->h; y++) {
        int here = 0;
        for (int x = 0; y < plain->h && x < plain->w; x++)
            here += APART((size_t)y * (size_t)plain->w + (size_t)x);
        if (here >= 10) {
            from = from < 0 ? y : from, sum += here;
        } else if (from >= 0) {
            if (sum > most)
                most = sum, y0 = from, y1 = y - 1;
            from = -1, sum = 0;
        }
    }
    for (int x = 0; x < plain->w && y1 >= y0; x++) {
        int here = 0;
        for (int y = y0; y <= y1; y++)
            here += APART((size_t)y * (size_t)plain->w + (size_t)x);
        if (here >= 10)
            x0 = x < x0 ? x : x0, x1 = x;
    }
    if (x1 - x0 < 64 || y1 - y0 < 16 || !(name = pic_new(x1 - x0 + 1, y1 - y0 + 1)).px)
        goto end;
#define VISIT(x, y) do { \
        const size_t at = (size_t)(y) * (size_t)plain->w + (size_t)(x); \
        if ((x) >= x0 && (x) <= x1 && (y) >= y0 && (y) <= y1 && !out[at] && !APART(at)) \
            out[at] = 1, todo[left++] = (uint32_t)at; \
    } while (0)
    for (int x = x0; x <= x1; x++) {
        VISIT(x, y0);
        VISIT(x, y1);
    }
    for (int y = y0; y <= y1; y++) {
        VISIT(x0, y);
        VISIT(x1, y);
    }
    while (left) {
        const uint32_t at = todo[--left];
        const int x = (int)(at % (uint32_t)plain->w), y = (int)(at / (uint32_t)plain->w);
        VISIT(x - 1, y);
        VISIT(x + 1, y);
        VISIT(x, y - 1);
        VISIT(x, y + 1);
    }
    for (int y = 0; y < name.h; y++)
        for (int x = 0; x < name.w; x++) {
            const size_t at = (size_t)(y + y0) * (size_t)plain->w + (size_t)(x + x0);
            uint8_t *to = name.px + 4 * ((size_t)y * (size_t)name.w + (size_t)x);
            int rim = 0;
            if (out[at])
                continue;
            for (int v = -2; v <= 2; v++)
                for (int u = -2; u <= 2; u++)
                    rim |= x + u < 0 || x + u >= name.w || y + v < 0 || y + v >= name.h ||
                           out[(size_t)(y + y0 + v) * (size_t)plain->w + (size_t)(x + x0 + u)];
            memcpy(to, with->px + 4 * at, 3);
            to[3] = 255;
            if (rim && plain->px[4 * at] > 32 && with->px[4 * at] < plain->px[4 * at]) {
                to[3] = (uint8_t)(255 - 255 * with->px[4 * at] / plain->px[4 * at]);
                to[0] = to[1] = to[2] = 0;
            }
        }
#undef VISIT
#undef APART
end:
    free(out);
    free(todo);
    return name;
}

/* The launcher's tile: the artwork close up, the game's name, and the word below it that tells this tile
 * from the game's. `label`: that word as launcher/preview.cpp wrote it, how solid each pixel is. */
static picture pic_icon(const picture *plain, const picture *name, const char *label)
{
    static uint8_t word[ICON * 96];
    const double side = plain->h * 0.80;
    picture icon = pic_part(plain, plain->w * 0.455, plain->h * 0.03, side, side, ICON, ICON), small;
    FILE *f = fopen(label, "rb");
    const size_t got = f ? fread(word, 1, sizeof(word), f) : 0;
    if (f)
        fclose(f);
    small = pic_part(name, 0, 0, name->w, name->h, ICON_NAME, ICON_NAME * name->h / name->w);
    if (!icon.px || !small.px || got != sizeof(word)) {
        free(icon.px);
        icon.px = NULL;
    } else {
        for (int y = 0; y < ICON; y++) { /* dark below, for the letters */
            const double t = (y - 210) / 170.0, k = t <= 0 ? 1 : t >= 1 ? 0.0 : 1 - t * t * (3 - 2 * t);
            for (int x = 0; x < ICON; x++) {
                uint8_t *p = icon.px + 4 * (y * ICON + x);
                p[0] = (uint8_t)(p[0] * k + 14 * (1 - k)), p[1] = (uint8_t)(p[1] * k + 4 * (1 - k)), p[2] = (uint8_t)(p[2] * k + 5 * (1 - k));
            }
        }
        pic_over(&icon, &small, (ICON - ICON_NAME) / 2, 414 - small.h);
        for (int i = 0; i < ICON * 96; i++) {
            static const uint8_t GOLD[3] = {255, 180, 60};
            uint8_t *p = icon.px + 4 * ((ICON - 96) * ICON + i);
            for (int k = 0; k < 3; k++)
                p[k] = (uint8_t)((GOLD[k] * word[i] + p[k] * (255 - word[i]) + 127) / 255);
        }
    }
    free(small.px);
    return icon;
}

static uint32_t pic_crc(uint32_t c, const uint8_t *p, size_t n)
{
    for (c = ~c; n--; p++) {
        c ^= *p;
        for (int k = 0; k < 8; k++)
            c = c >> 1 ^ (0xedb88320u & (0u - (c & 1)));
    }
    return ~c;
}
static int pic_chunk(FILE *f, const char *kind, const uint8_t *data, uint32_t n)
{
    const uint32_t c = pic_crc(pic_crc(0, (const uint8_t *)kind, 4), data, n);
    const uint8_t size[4] = {(uint8_t)(n >> 24), (uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n};
    const uint8_t sum[4] = {(uint8_t)(c >> 24), (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c};
    return fwrite(size, 1, 4, f) != 4 || fwrite(kind, 1, 4, f) != 4 || fwrite(data, 1, n, f) != n || fwrite(sum, 1, 4, f) != 4;
}
/* A PNG file, not packed. */
static int pic_png(FILE *f, const picture *p)
{
    const uint32_t row = 1 + 3 * (uint32_t)p->w, n = 2 + (row + 5) * (uint32_t)p->h + 4;
    const uint8_t head[13] = {(uint8_t)(p->w >> 24), (uint8_t)(p->w >> 16), (uint8_t)(p->w >> 8), (uint8_t)p->w,
                              (uint8_t)(p->h >> 24), (uint8_t)(p->h >> 16), (uint8_t)(p->h >> 8), (uint8_t)p->h, 8, 2};
    uint8_t *data = malloc(n), *to = data;
    uint32_t a = 1, b = 0;
    int bad = !data || row > 65535;
    if (!bad) {
        *to++ = 0x78, *to++ = 1;
        for (int y = 0; y < p->h; y++) {
            *to++ = y == p->h - 1;
            *to++ = (uint8_t)row, *to++ = (uint8_t)(row >> 8), *to++ = (uint8_t)~row, *to++ = (uint8_t)(~row >> 8);
            for (uint32_t i = 0; i < row; i++) {
                *to = i ? p->px[4 * ((size_t)y * (size_t)p->w + (i - 1) / 3) + (i - 1) % 3] : 0;
                a = (a + *to++) % 65521, b = (b + a) % 65521;
            }
        }
        *to++ = (uint8_t)(b >> 8), *to++ = (uint8_t)b, *to++ = (uint8_t)(a >> 8), *to++ = (uint8_t)a;
        bad = fwrite("\x89PNG\r\n\x1a\n", 1, 8, f) != 8 || pic_chunk(f, "IHDR", head, 13) || pic_chunk(f, "IDAT", data, n) ||
              pic_chunk(f, "IEND", head, 0);
    }
    free(data);
    return bad;
}

/* For the launcher: "PIC1", four sizes, the artwork without its fourth bytes, the name with them. */
static int pic_raw(FILE *f, const picture *art, const picture *name)
{
    const int32_t size[4] = {art->w, art->h, name->w, name->h};
    static uint8_t row[3 * PICTURES_WIDE];
    int bad = fwrite("PIC1", 1, 4, f) != 4 || fwrite(size, 4, 4, f) != 4;
    for (int y = 0; !bad && y < art->h; y++) {
        for (int x = 0; x < art->w; x++)
            memcpy(row + 3 * x, art->px + 4 * ((size_t)y * (size_t)art->w + (size_t)x), 3);
        bad = fwrite(row, 3, (size_t)art->w, f) != (size_t)art->w;
    }
    return bad || fwrite(name->px, 4, (size_t)name->w * (size_t)name->h, f) != (size_t)name->w * (size_t)name->h;
}

/* `art`: the console's folder with the game's pictures, `ours`: the launcher's. 0 when they are there. */
static int pictures_make(const char *art, const char *ours)
{
    char path[2][256], part[2][264], from[256];
    picture plain, with, name = {0, 0, NULL}, small = {0, 0, NULL}, back = {0, 0, NULL}, icon = {0, 0, NULL};
    int bad = 1;
    for (int i = 0; i < 2; i++) {
        snprintf(path[i], sizeof(path[i]), "%s%s", ours, i ? PICTURES_ICON : PICTURES_FILE);
        snprintf(part[i], sizeof(part[i]), "%s.part", path[i]);
    }
    if (pic_there(path[0]) && pic_there(path[1]))
        return 0;
    snprintf(from, sizeof(from), "%s/pic0.png", art);
    plain = pic_read(from);
    snprintf(from, sizeof(from), "%s/pic1.png", art);
    with = pic_read(from);
    if (plain.px && with.px && plain.w == with.w && plain.h == with.h && plain.w >= 640 && plain.h >= 360 && (name = pic_name(&plain, &with)).px) {
        snprintf(from, sizeof(from), "%s/assets/game/label", ours);
        icon = pic_icon(&plain, &name, from);
        small = pic_part(&name, 0, 0, name.w, name.h, PICTURES_NAME, PICTURES_NAME * name.h / name.w);
        back = pic_part(&plain, 0, 0, plain.w, plain.h, PICTURES_WIDE, PICTURES_HIGH);
    }
    if (icon.px && small.px && back.px) {
        bad = 0;
        for (int i = 0; i < 2 && !bad; i++) {
            FILE *f = fopen(part[i], "wb");
            bad = !f || (i ? pic_png(f, &icon) : pic_raw(f, &back, &small));
            if (f)
                bad |= fclose(f) != 0;
            if (!bad)
                bad = chmod(part[i], 0777) || rename(part[i], path[i]);
            if (bad)
                unlink(part[i]);
        }
    }
    free(plain.px), free(with.px), free(name.px), free(small.px), free(back.px), free(icon.px);
    return bad;
}
#endif
