/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * tile.h: the game's own PS5 tile. A tile's name, pictures and PS4 or PS5 mark belong to its title, so
 * this makes a PS5 title of the game: the launcher's program told to start the game at once (or to show
 * its pages, when Triangle is held), with the
 * name, pictures and music of the copy that is installed here. ShadowMountPlus puts the folder on the
 * home screen, as it did the launcher's. The game itself stays as it is. */
#ifndef PORT_TILE_H
#define PORT_TILE_H

#include <sys/stat.h>
#include "pictures.h"

#ifndef TILE_DIR
#define TILE_DIR "/data/homebrew/PPSA91898"
#endif
#ifndef TILE_ART
#define TILE_ART "/user/appmeta" /* the home screen's pictures of every title */
#endif
#ifndef LAUNCHER_APP
#define LAUNCHER_APP "/user/app/PPSA91899"
#endif
#define LAUNCHER_LINK LAUNCHER_APP "/mount.lnk" /* holds the path of the launcher's folder */

enum { TILE_NOTHING, TILE_MADE, TILE_RENEWED, TILE_FAILED };

static int tile_same(const char *a, const char *b)
{
    static char one[65536], two[65536];
    FILE *f = fopen(a, "rb"), *g = fopen(b, "rb");
    int same = f && g;
    while (same) {
        const size_t n = fread(one, 1, sizeof one, f), m = fread(two, 1, sizeof two, g);
        same = n == m && !memcmp(one, two, n);
        if (n < sizeof one)
            break;
    }
    if (f)
        fclose(f);
    if (g)
        fclose(g);
    return same;
}

/* Whole or not at all, and open to every user: the home screen reads it. */
static int tile_copy(const char *from, const char *to)
{
    static char part[256], buf[65536];
    size_t n;
    int bad;
    FILE *f = fopen(from, "rb"), *g;
    if (!f)
        return -1;
    snprintf(part, sizeof part, "%s.part", to);
    g = fopen(part, "wb");
    bad = !g;
    while (!bad && (n = fread(buf, 1, sizeof buf, f)) > 0)
        bad = fwrite(buf, 1, n, g) != n;
    bad |= ferror(f) != 0;
    fclose(f);
    if (g)
        bad |= fclose(g) != 0;
    if (!bad)
        bad = chmod(part, 0777) || rename(part, to);
    if (bad)
        unlink(part);
    return bad ? -1 : 0;
}

/* The launcher's folder; 0 when it isn't installed. */
static int launcher_dir(char ours[128])
{
    FILE *f = fopen(LAUNCHER_LINK, "r");
    ours[0] = 0;
    if (!f)
        return 0;
    if (!fgets(ours, 128, f))
        ours[0] = 0;
    fclose(f);
    ours[strcspn(ours, "\r\n")] = 0;
    return ours[0] == '/';
}

/* The game's own artwork on the launcher's tile too: in its folder, and where the console keeps what it
 * shows. The home screen takes a new picture up when it next starts. */
static void tile_dress(const char *art, const char *ours)
{
    static const char *const TO[] = {LAUNCHER_APP "/icon0.png", LAUNCHER_APP "/sce_sys/icon0.png", TILE_ART "/PPSA91899/icon0.png",
                                     LAUNCHER_APP "/sce_sys/pic0.dds", LAUNCHER_APP "/sce_sys/pic1.dds",
                                     TILE_ART "/PPSA91899/pic0.dds", TILE_ART "/PPSA91899/pic1.dds"};
    static const char *const OURS[] = {"/sce_sys/icon0.png", "/sce_sys/pic0.dds", "/sce_sys/pic1.dds"};
    char icon[256], back[256], to[256];
    snprintf(icon, sizeof icon, "%s" PICTURES_ICON, ours);
    snprintf(back, sizeof back, "%s/pic0.dds", art);
    for (unsigned i = 0; i < 10; i++) {
        const char *from = i < 3 ? (i ? back : icon) : i < 6 ? icon : back;
        snprintf(to, sizeof to, "%s%s", i < 3 ? ours : "", i < 3 ? OURS[i] : TO[i - 3]);
        if (pic_there(to) && pic_there(from) && !tile_same(from, to) && tile_copy(from, to))
            logmsg("WARN", "the picture %s stays as it is: %s", to, strerror(errno));
    }
}

/* `art`: the console's folder with the game's pictures. The program follows the launcher's; a picture
 * that is there stays, so yours does too. param.json comes last: only then is it a game to ShadowMountPlus. */
static int tile_make(const char *art, const char *ours)
{
    static const char *const DIRS[] = {"", "/sce_sys", "/sce_module", "/assets"};
    static const struct {
        const char *from, *to;
        char ours, must; /* from the launcher's folder; no tile without it */
    } FILES[] = {{"/eboot.bin", "/eboot.bin", 1, 1},
                 {"/sce_module/libc.prx", "/sce_module/libc.prx", 1, 1},
                 {"/assets/rdr2-ps5-port.elf", "/assets/rdr2-ps5-port.elf", 1, 1},
                 {"/assets/game/start", "/assets/start", 1, 1},
                 /* the launcher's pages, for when Triangle is held while it opens */
                 {"/assets/oswald-latin-700-normal.ttf", "/assets/oswald-latin-700-normal.ttf", 1, 1},
                 {"/assets/texgyreheroscn-bold.otf", "/assets/texgyreheroscn-bold.otf", 1, 1},
                 {"/assets/texgyreheroscn-regular.otf", "/assets/texgyreheroscn-regular.otf", 1, 1},
                 {PICTURES_FILE, PICTURES_FILE, 1, 0},
                 {"/icon0.png", "/sce_sys/icon0.png", 0, 1},
                 {"/pic0.dds", "/sce_sys/pic0.dds", 0, 0},
                 {"/pic0.dds", "/sce_sys/pic1.dds", 0, 0},
                 {"/snd0.at9", "/sce_sys/snd0.at9", 0, 0},
                 {"/assets/game/param.json", "/sce_sys/param.json", 1, 1}};
    char from[256], to[256];
    unsigned i, changed = 0;
    int fresh;
    fresh = !pic_there(TILE_DIR "/sce_sys/param.json");
    for (i = 0; i < sizeof DIRS / sizeof *DIRS; i++) {
        snprintf(to, sizeof to, TILE_DIR "%s", DIRS[i]);
        if (!mkdir(to, 0777))
            chmod(to, 0777);
    }
    for (i = 0; i < sizeof FILES / sizeof *FILES; i++) {
        snprintf(from, sizeof from, "%s%s", FILES[i].ours ? ours : art, FILES[i].from);
        snprintf(to, sizeof to, TILE_DIR "%s", FILES[i].to);
        if (FILES[i].ours ? tile_same(from, to) : pic_there(to))
            continue;
        if (!tile_copy(from, to))
            changed++;
        else if (FILES[i].must)
            return TILE_FAILED;
    }
    return !changed ? TILE_NOTHING : fresh ? TILE_MADE : TILE_RENEWED;
}
#endif
