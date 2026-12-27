/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * files.h: the player's own files instead of the game's (lighting, weather, textures), and their own
 * words in its texts. Reads the mods folder and words.txt, shows the folder to the game read-only, and
 * puts core/files.c in with a list of what is there. Nothing of the game's own files is changed.
 *
 *   mods/<any name>/common/data/visualsettings.dat    one of the files the game opens by its name:
 *   mods/<any name>/platform/...  .../update/...      common:/, platform:/ and update:/
 *   mods/<any name>/stream/anything.otd               a texture or model out of the archives
 *
 * Later names win over earlier ones; a folder whose name starts with "-" is left out.
 *
 * Part of rdr2-60fps.c, after inject.h. */
#ifndef PORT_FILES_IN_H
#define PORT_FILES_IN_H

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "../core/files.h"
#include "../core/words.h"

#ifndef MODS_DIR
#define MODS_DIR "/data/rdr2-ps5-port/mods"
#define FILES_LIST "/data/rdr2-ps5-port/files.txt" /* what the game asked for: list_files=1 */
#define WORDS_PATH "/data/rdr2-ps5-port/words.txt" /* the player's own words */
#define TEXTS_PATH "/data/rdr2-ps5-port/texts.txt" /* the game's, to find the one to change: words=2 */
#endif
/* Where the game sees the mods. It puts /host in front of any path it doesn't know the start of; /usb it knows. */
#define FILES_SEEN "/usbrdr2"

#define FILES_MOST 4096 /* files in all mods */
#define FILES_OURS "dlcmods:/%u.%.3s" /* the game takes any place that starts with dlc for one that is there */
#define FILES_OURS_ROOM 24
#define FILES_NAMES 0x80000u

/* where 1.32 has the functions, and how they begin */
#define FILES_PLACE 0x52d6b90u  /* GetDevice */
#define FILES_OBJECT_PLACE 0x5f6ca50u
#define FILES_ANNOUNCE 0x5f6f730u
#define FILES_KIND 0x52d1c10u
#define FILES_KNOWN 0x52da640u
#define FILES_FOLDER_TABLE 0x77e4e48u
#define FILES_PARENT 0x90fd9a0u /* the device for plain files */
#define FILES_CAVE 0x7548a00u
#define FILES_OBJECT_CAVE 0x7548c00u
#define FILES_TEXTS_PLACE 0x5ea2bd0u
#define FILES_TEXTS_CAVE 0x7548e00u
#define FILES_BOOKS 0x9420ac0u /* the list of the tables that are loaded: address, flags, how many, how far apart */
static const uint8_t FILES_START[32] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xe4,
                                        0xe0, 0x48, 0x81, 0xec, 0x40, 0x01, 0x00, 0x00, 0x48, 0x8b, 0x05, 0x61, 0xd2, 0x5c, 0x02, 0x41};
static const uint8_t FILES_OBJECT_START[32] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x81, 0xec,
                                               0x88, 0x00, 0x00, 0x00, 0x48, 0x8b, 0x05, 0xa5, 0x73, 0x93, 0x01, 0x44, 0x89, 0x45, 0xb0, 0x89};
static const uint8_t FILES_TEXTS_START[32] = {0x55, 0x48, 0x89, 0xe5, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x53, 0x48, 0x83, 0xec,
                                              0x28, 0x49, 0x89, 0xf6, 0x48, 0x89, 0xfb, 0x49, 0xbf, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

/* one file under one of the names the game may use */
typedef struct {
    uint64_t key;
    char *path; /* as the game sees it */
    int skip;
    unsigned order;
} files_one;
typedef struct {
    files_one *names;
    unsigned count, room;
    struct files_res {
        uint32_t name;
        char *path;
        const char *as, *ending; /* in path */
        unsigned order;
    } *res;
    unsigned res_count, res_room;
    unsigned mods, files, foreign, order;
    int bad; /* too many, or out of memory */
} files_found;

static void files_add(files_found *f, const char *root, const char *rest, const char *path) {
    char asked[512];
    files_one *one;
    if (f->count == f->room) {
        const unsigned room = f->room ? f->room * 2 : 256;
        void *more = realloc(f->names, room * sizeof(*f->names));
        if (!more) {
            f->bad = 1;
            return;
        }
        f->names = more, f->room = room;
    }
    snprintf(asked, sizeof(asked), "%s%s", root, rest);
    one = &f->names[f->count];
    *one = (files_one){files_key(asked), strdup(path), (int)strlen(asked), f->order};
    if (one->path)
        f->count++;
    else
        f->bad = 1;
}

/* the other names for the same file: the game's update lies over common:/ and platform:/, and the
 * ones ending in crc are the same places */
static const struct {
    const char *folder, *roots[4];
} FILES_ROOTS[] = {
    {"common/", {"common:/", "commoncrc:/", "update:/common/", "update_common:/"}},
    {"platform/", {"platform:/", "platformcrc:/", "update:/ps4/", "update_platform:/"}},
    {"update/common/", {"common:/", "commoncrc:/", "update:/common/", "update_common:/"}},
    {"update/ps4/", {"platform:/", "platformcrc:/", "update:/ps4/", "update_platform:/"}},
    {"update/", {"update:/"}},
};

/* `inside`: the path from the mod's own folder on */
static void files_take(files_found *f, const char *real, const char *seen, const char *inside, off_t size) {
    const char *dot = strrchr(inside, '.'), *last = strrchr(inside, '/');
    unsigned i, k;
    if (strlen(seen) >= sizeof(((files_folder *)0)->path)) {
        logmsg("WARN", "mods: %s: the name is too long", inside);
        return;
    }
    if (f->files >= FILES_MOST) {
        f->bad = 1;
        return;
    }
    if (!strncasecmp(inside, "stream/", 7)) {
        struct files_res *r;
        char head[4] = "";
        FILE *in = fopen(real, "rb");
        const size_t got = in ? fread(head, 1, 4, in) : 0;
        if (in)
            fclose(in);
        /* the PS4's endings begin with o where the PC's begin with y */
        if (!dot || strlen(dot) != 4 || (dot[1] | 32) != 'o' || got != 4 || memcmp(head, "RSC8", 4) || size <= 16) {
            logmsg("WARN", "mods: %s isn't a PS4 file of this game", inside);
            f->foreign++;
            return;
        }
        if (f->res_count == f->res_room) {
            const unsigned room = f->res_room ? f->res_room * 2 : 64;
            void *more = realloc(f->res, room * sizeof(*f->res));
            if (!more) {
                f->bad = 1;
                return;
            }
            f->res = more, f->res_room = room;
        }
        r = &f->res[f->res_count];
        if (!(r->path = strdup(seen))) {
            f->bad = 1;
            return;
        }
        r->as = strrchr(r->path, '/') + 1, r->ending = strrchr(r->path, '.') + 1;
        r->name = files_name(r->as, (uint32_t)(r->ending - 1 - r->as)), r->order = f->order;
        f->res_count++, f->files++;
        return;
    }
    for (i = 0; i < sizeof(FILES_ROOTS) / sizeof(FILES_ROOTS[0]); i++) {
        const size_t len = strlen(FILES_ROOTS[i].folder);
        if (strncasecmp(inside, FILES_ROOTS[i].folder, len))
            continue;
        if (dot && dot > last && !strcasecmp(dot, ".rpf")) {
            logmsg("WARN", "mods: %s: whole archives aren't supported", inside);
            f->foreign++;
            return;
        }
        for (k = 0; k < 4 && FILES_ROOTS[i].roots[k]; k++)
            files_add(f, FILES_ROOTS[i].roots[k], inside + len, seen);
        f->files++;
        return;
    }
}

static int files_order(const struct dirent **a, const struct dirent **b) { return strcasecmp((*a)->d_name, (*b)->d_name); }
static int files_shown(const struct dirent *e) { return e->d_name[0] != '.'; }

/* `depth` 0: the folder with the mods in it */
static void files_scan(files_found *f, const char *real, const char *seen, size_t mod, unsigned depth) {
    struct dirent **list;
    int i, n = scandir(real, &list, files_shown, files_order);
    for (i = 0; i < n; i++) {
        char r[1024], s[1024];
        struct stat st;
        snprintf(r, sizeof(r), "%s/%s", real, list[i]->d_name);
        snprintf(s, sizeof(s), "%s/%s", seen, list[i]->d_name);
        if (strlen(s) < sizeof(s) - 1 && !stat(r, &st)) {
            if (S_ISDIR(st.st_mode)) {
                if (depth || list[i]->d_name[0] != '-') {
                    if (!depth)
                        f->mods++, f->order++, mod = strlen(s) + 1;
                    if (depth < 24)
                        files_scan(f, r, s, mod, depth + 1);
                }
            } else if (depth && S_ISREG(st.st_mode)) {
                files_take(f, r, s, s + mod, st.st_size);
            }
        }
        free(list[i]);
    }
    if (n >= 0)
        free(list);
}

static int files_by_key(const void *a, const void *b) {
    const files_one *x = a, *y = b;
    return x->key < y->key ? -1 : x->key > y->key ? 1 : x->order < y->order ? -1 : x->order > y->order;
}
static int files_by_name(const void *a, const void *b) {
    const struct files_res *x = a, *y = b;
    const int c = x->name < y->name ? -1 : x->name > y->name ? 1 : strcasecmp(x->ending, y->ending);
    return c ? c : x->order < y->order ? -1 : x->order > y->order;
}
/* Everything in the mods folder, sorted, and of files with one name only the last. */
static void files_find(files_found *f, const char *dir) {
    unsigned i, n;
    memset(f, 0, sizeof(*f));
    files_scan(f, dir, FILES_SEEN, 0, 0);
    if (f->res_count)
        qsort(f->res, f->res_count, sizeof(*f->res), files_by_name);
    for (i = n = 0; i < f->res_count; i++) {
        if (i + 1 < f->res_count && f->res[i + 1].name == f->res[i].name && !strcasecmp(f->res[i + 1].ending, f->res[i].ending))
            free(f->res[i].path);
        else
            f->res[n++] = f->res[i];
    }
    f->res_count = n;
    /* The game writes a loose file's path in small letters, which would miss "My Mod/Foo.otd": it gets
     * a name of ours, and that name leads to the path as it is. */
    for (i = 0; i < f->res_count; i++) {
        char ours[32];
        snprintf(ours, sizeof(ours), FILES_OURS, i, f->res[i].ending);
        files_add(f, "", ours, f->res[i].path);
    }
    if (f->count)
        qsort(f->names, f->count, sizeof(*f->names), files_by_key);
    for (i = n = 0; i < f->count; i++) {
        if (i + 1 < f->count && f->names[i + 1].key == f->names[i].key)
            free(f->names[i].path);
        else
            f->names[n++] = f->names[i];
    }
    f->count = n;
}

/* what goes into the game's memory, and where each part of it is */
typedef struct {
    uint32_t keys, folders, uses, loose, text, word_keys, word_at, words, names, size;
} files_parts;
static files_parts files_layout(const files_found *f, const words *w, int list) {
    files_parts p;
    unsigned i;
    uint32_t at = (FILES_SIZE + 63) & ~63u;
    p.keys = at, at += f->count * 8;
    p.folders = at, at += f->count * (uint32_t)sizeof(files_folder);
    p.uses = at, at += (f->count * 4 + 7) & ~7u;
    p.loose = at, at += f->res_count * (uint32_t)sizeof(files_loose);
    p.text = at;
    for (i = 0; i < f->res_count; i++)
        at += FILES_OURS_ROOM + (uint32_t)strlen(f->res[i].as) + 1;
    p.word_keys = at = (at + 7) & ~7u, at += w->count * 4;
    p.word_at = at, at += w->count * 4;
    p.words = at, at += w->used;
    p.names = (at + 7) & ~7u, at = p.names + (list ? FILES_NAMES : 0);
    p.size = at;
    return p;
}
static uint8_t *files_image(const files_found *f, const words *w, int controller, const files_parts *p, uint64_t at, uint64_t base,
                            uint64_t device, uint64_t object, uint64_t texts) {
    uint8_t *image = calloc(1, p->size);
    files_table_t *t = image ? (files_table_t *)(void *)(image + FILES_TABLE) : NULL;
    uint32_t text = p->text;
    unsigned i;
    if (!image)
        return NULL;
    memcpy(image, FILES_BYTES, sizeof(FILES_BYTES));
    t->device = (__typeof__(t->device))(uintptr_t)device;
    t->object = (__typeof__(t->object))(uintptr_t)object;
    t->announce = (__typeof__(t->announce))(uintptr_t)(base + FILES_ANNOUNCE);
    t->kind = (__typeof__(t->kind))(uintptr_t)(base + FILES_KIND);
    t->known = (__typeof__(t->known))(uintptr_t)(base + FILES_KNOWN);
    t->keys = (const uint64_t *)(uintptr_t)(at + p->keys), t->folders = (files_folder *)(uintptr_t)(at + p->folders);
    t->uses = (uint32_t *)(uintptr_t)(at + p->uses), t->loose = (files_loose *)(uintptr_t)(at + p->loose);
    t->count = f->count, t->loose_count = f->res_count;
    t->texts = (__typeof__(t->texts))(uintptr_t)texts, t->controller = controller;
    t->word_keys = (const uint32_t *)(uintptr_t)(at + p->word_keys), t->word_at = (const uint32_t *)(uintptr_t)(at + p->word_at);
    t->words = (const char *)(uintptr_t)(at + p->words), t->words_size = w->used, t->word_count = w->count;
    for (i = 0; i < w->count; i++) {
        memcpy(image + p->word_keys + i * 4, &w->word[i].key, 4);
        memcpy(image + p->word_at + i * 4, &w->word[i].at, 4);
    }
    memcpy(image + p->words, w->text, w->used);
    t->names = (char *)(uintptr_t)(at + p->names), t->names_room = p->size - p->names;
    for (i = 0; i < f->count; i++) {
        files_folder *d = (files_folder *)(void *)(image + p->folders) + i;
        memcpy(image + p->keys + i * 8, &f->names[i].key, 8);
        d->table = base + FILES_FOLDER_TABLE, d->parent = base + FILES_PARENT;
        strcpy(d->path, f->names[i].path);
        d->skip = f->names[i].skip, d->read_only = 1;
    }
    for (i = 0; i < f->res_count; i++) {
        files_loose *l = (files_loose *)(void *)(image + p->loose) + i;
        const struct files_res *r = &f->res[i];
        const uint64_t as = at + text + FILES_OURS_ROOM;
        snprintf((char *)image + text, FILES_OURS_ROOM, FILES_OURS, i, r->ending);
        strcpy((char *)image + text + FILES_OURS_ROOM, r->as);
        *l = (files_loose){r->name, -1, at + text, as, as + (uint32_t)(r->ending - r->as), 0, 0};
        for (char *c = (char *)image + text + FILES_OURS_ROOM; *c; c++)
            *c = files_letter(*c); /* the game compares the ending as it is */
        text += FILES_OURS_ROOM + (uint32_t)strlen(r->as) + 1;
    }
    return image;
}

/* ---- in the game ---- */

static struct {
    files_found found;
    words words;
    files_parts parts;
    uint64_t at;
    char seen[128]; /* the mount, while there is one */
} g_files;

/* Shows the mods folder to the game, in its own part of the file system. */
static const char *files_show(const char *title);
static void files_hide(void);

/* words.txt; the first time one is made that says how it works. */
static void files_words(words *w) {
    static const char FIRST[] =
        "# Your own words in the game. One line for each text:\n"
        "#   the text's name or number = your words\n"
        "# To find the number of a text, set words=2 in settings.ini, start story mode once\n"
        "# and look for it in texts.txt. \\n is a new line. Restart the game after a change.\n"
        "#   0x1A2B3C4D = My words\n";
    static char text[WORDS_BYTES * 4];
    FILE *f = fopen(WORDS_PATH, "r");
    if (!f) {
        if ((f = fopen(WORDS_PATH, "w")))
            fputs(FIRST, f), fclose(f);
        return;
    }
    words_read(w, text, fread(text, 1, sizeof(text), f));
    fclose(f);
    if (w->bad_line)
        logmsg("WARN", "words.txt: line %u is left out: a name or number, =, and the words", w->bad_line);
}

typedef struct {
    const char *title;
    int mods, list, words, controller; /* what is wanted */
} files_want;
static const char *files_in(uint32_t pid, uint64_t base, const files_want *want, int (*waiting)(uint32_t pid)) {
    inj_way way = {"mods", FILES_PLACE, FILES_CAVE, FILES_START, 0, 1};
    const inj_way object = {"mods", FILES_OBJECT_PLACE, FILES_OBJECT_CAVE, FILES_OBJECT_START, 0, 0};
    const inj_way texts = {"words", FILES_TEXTS_PLACE, FILES_TEXTS_CAVE, FILES_TEXTS_START, 0, 0};
    files_found *f = &g_files.found;
    words *w = &g_files.words;
    const int list = want->list;
    int reads;
    inj_in in, in2 = {0}, in3 = {0};
    uint8_t *image;
    const char *wrong;
    mkdir(MODS_DIR, 0777); /* so there is a place to put them */
    if (want->mods)
        files_find(f, MODS_DIR);
    if (want->words)
        files_words(w);
    reads = w->count || want->controller;
    if (f->bad)
        logmsg("WARN", "mods: more than %d files, the rest is left out", FILES_MOST);
    logmsg("INFO", "mods: %u folders, %u files%s; %u words", f->mods, f->files, list ? ", and a list of what the game opens" : "", w->count);
    if (!f->count && !f->res_count && !list && !reads)
        return NULL;
    g_files.parts = files_layout(f, w, list);
    way.size = INJ_PAGES((uint64_t)g_files.parts.size);
    if ((f->count || f->res_count) && (wrong = files_show(want->title)))
        return wrong;
    if ((wrong = inj_look(pid, base, &way, &in)))
        goto hide;
    if (f->res_count && (wrong = inj_look(pid, base, &object, &in2))) {
        inj_undo(pid, base, &way, &in);
        goto hide;
    }
    if (reads && (wrong = inj_look(pid, base, &texts, &in3))) { /* the files work without */
        logmsg("WARN", "words: %s", wrong);
        reads = 0;
    }
    if ((wrong = inj_memory(pid, base, &way, &in, waiting)))
        goto hide2;
    image = files_image(f, w, want->controller, &g_files.parts, in.at, base, in.moved, in2.moved, in3.moved);
    wrong = image ? inj_fill(pid, base, &way, &in, image, g_files.parts.size) : "out of memory";
    if (!image)
        inj_undo(pid, base, &way, &in);
    free(image);
    if (wrong)
        goto hide2;
    /* the archives' way before the game goes on */
    if (f->res_count && inj_jump(pid, base + object.place, base + object.cave, in.at + FILES_OBJECT)) {
        inj_undo(pid, base, &object, &in2);
        logmsg("WARN", "mods: no textures and models: the game's code can't be written");
    }
    if (reads && inj_jump(pid, base + texts.place, base + texts.cave, in.at + FILES_TEXTS)) {
        inj_undo(pid, base, &texts, &in3);
        logmsg("WARN", "words: the game's code can't be written");
    }
    if ((wrong = inj_start(pid, base, &way, &in, FILES_DEVICE)))
        goto hide2;
    g_files.at = in.at;
    return NULL;
hide2:
    if (f->res_count)
        inj_undo(pid, base, &object, &in2);
    if (reads)
        inj_undo(pid, base, &texts, &in3);
hide:
    files_hide();
    return wrong;
}

/* One look at what became of them, once story mode runs: which files the game has used. */
static void files_report(uint32_t pid, const char *list_path) {
    const files_found *f = &g_files.found;
    const files_parts *p = &g_files.parts;
    uint32_t uses, used = 0, res_used = 0, taken = 0;
    unsigned i;
    files_table_t t;
    if (!g_files.at)
        return;
    for (i = 0; i < f->count; i++)
        if (!proc_read(pid, g_files.at + p->uses + i * 4, (uint8_t *)&uses, 4) && uses) {
            used++;
            logmsg("OK", "mods: used %s (%u times)", f->names[i].path + sizeof(FILES_SEEN), uses);
        }
    for (i = 0; i < f->res_count; i++) {
        files_loose l;
        if (!proc_read(pid, g_files.at + p->loose + i * sizeof(l), (uint8_t *)&l, sizeof(l)) && l.uses) {
            res_used++;
            logmsg("OK", "mods: put in %s", f->res[i].path + sizeof(FILES_SEEN));
        }
    }
    if (f->count || f->res_count)
        logmsg("INFO", "mods: %u files opened so far, %u of %u textures and models put in", used, res_used, f->res_count);
    if (proc_read(pid, g_files.at + FILES_TABLE, (uint8_t *)&t, sizeof(t)))
        return;
    if (g_files.words.count || t.controllers)
        logmsg("INFO", "words: %u put in, the controller's name changed %u times, in %u tables of texts", t.words_put, t.controllers, t.books);
    if (p->size > p->names) {
        static char names[FILES_NAMES];
        FILE *out;
        taken = t.names_used < FILES_NAMES ? t.names_used : FILES_NAMES;
        for (i = 0; i < taken; i += 4096)
            if (proc_read(pid, g_files.at + p->names + i, (uint8_t *)names + i, taken - i < 4096 ? taken - i : 4096))
                memset(names + i, 0, taken - i < 4096 ? taken - i : 4096);
        if ((out = fopen(list_path, "w"))) {
            for (i = 0; i < taken; i += (uint32_t)strnlen(names + i, taken - i) + 1)
                if (names[i])
                    fprintf(out, "%.*s\n", (int)strnlen(names + i, taken - i), names + i);
            fclose(out);
            logmsg("INFO", "mods: what the game opened is in %s", list_path);
        }
    }
}

/* Every text the game has loaded, as "number = text": what words.txt takes. */
static void files_texts_list(uint32_t pid, uint64_t base, const char *path) {
    struct {
        uint64_t at, flags;
        int32_t count, apart;
    } books;
    unsigned n = 0, i, k;
    FILE *out;
    if (proc_read(pid, base + FILES_BOOKS, (uint8_t *)&books, sizeof(books)) || !books.at || books.count < 1 || books.count > 4096 ||
        books.apart < 8 || books.apart > 256 || !(out = fopen(path, "w"))) {
        logmsg("WARN", "the game's texts can't be listed");
        return;
    }
    for (i = 0; i < (unsigned)books.count; i++) {
        uint64_t at = 0;
        uint8_t flag = 0x80;
        files_book b;
        if (proc_read(pid, books.flags + i, &flag, 1) || flag & 0x80 || proc_read(pid, books.at + i * (unsigned)books.apart, (uint8_t *)&at, 8) ||
            !at || proc_read(pid, at, (uint8_t *)&b, sizeof(b)) || b.count > 1u << 20)
            continue;
        for (k = 0; k < b.count; k++) {
            uint64_t next = 0;
            files_entry e;
            files_text t;
            unsigned steps = 0;
            if (proc_read(pid, (uint64_t)(uintptr_t)b.first + k * 8, (uint8_t *)&next, 8))
                break;
            for (; next && steps < 1000 && !proc_read(pid, next, (uint8_t *)&e, sizeof(e)); next = (uint64_t)(uintptr_t)e.next, steps++) {
                char s[2048];
                unsigned len = 0;
                if (proc_read(pid, (uint64_t)(uintptr_t)e.text, (uint8_t *)&t, sizeof(t)) || !t.chars)
                    continue;
                while (len < sizeof(s) - 1) { /* up to the end of a page at a time: the next one may not be there */
                    unsigned part = 0x100 - (unsigned)((t.chars + len) & 0xff);
                    part = part < sizeof(s) - 1 - len ? part : (unsigned)sizeof(s) - 1 - len;
                    if (proc_read(pid, t.chars + len, (uint8_t *)s + len, part))
                        break;
                    const unsigned got = (unsigned)strnlen(s + len, part);
                    len += got;
                    if (got < part)
                        break;
                }
                fprintf(out, "0x%08X = ", e.key);
                for (unsigned c = 0; c < len; c++)
                    if (s[c] == '\n')
                        fputs("\\n", out);
                    else if (s[c] == '\\')
                        fputs("\\\\", out);
                    else if (s[c] != '\r')
                        fputc(s[c], out);
                fputc('\n', out);
                n++;
            }
        }
    }
    fclose(out);
    logmsg("INFO", "words: %u texts of the game are in %s", n, path);
}

#ifndef FAKE_GAME
#include <sys/mount.h>
#include <sys/uio.h>

static const char *files_show(const char *title) {
    static char root[96];
    char fstype[] = "fstype", nullfs[] = "nullfs", fspath[] = "fspath", target[] = "target", dir[] = MODS_DIR;
    struct dirent *e;
    time_t newest = 0;
    DIR *d = opendir("/mnt/sandbox");
    root[0] = 0;
    while (d && (e = readdir(d))) { /* CUSA08519_000; the newest one is the running game's */
        char path[96];
        struct stat st;
        if (strncmp(e->d_name, title, strlen(title)) || e->d_name[strlen(title)] != '_' || strlen(e->d_name) > 32)
            continue;
        snprintf(path, sizeof(path), "/mnt/sandbox/%s", e->d_name);
        if (!stat(path, &st) && st.st_mtime >= newest)
            newest = st.st_mtime, strcpy(root, path);
    }
    if (d)
        closedir(d);
    if (!root[0])
        return "the game's folder wasn't found";
    snprintf(g_files.seen, sizeof(g_files.seen), "%s" FILES_SEEN, root);
    if (mkdir(g_files.seen, 0755) && errno != EEXIST) {
        logmsg("WARN", "mods: mkdir %s: errno %d", g_files.seen, errno);
        g_files.seen[0] = 0;
        return "the game's folder can't be changed";
    }
    struct iovec v[] = {{fstype, sizeof(fstype)}, {nullfs, sizeof(nullfs)}, {fspath, sizeof(fspath)},
                        {g_files.seen, strlen(g_files.seen) + 1}, {target, sizeof(target)}, {dir, sizeof(dir)}};
    if (nmount(v, 6, MNT_RDONLY)) {
        logmsg("WARN", "mods: mount on %s: errno %d", g_files.seen, errno);
        rmdir(g_files.seen);
        g_files.seen[0] = 0;
        return "the mods folder can't be shown to the game";
    }
    return NULL;
}
/* The game is gone, or never got to see it. This runs just as the console takes the game's sandbox down,
 * so a plain unmount can report the mount busy for a moment. Retry it gently rather than force it: a
 * forced unmount here would race the console's own teardown of the same sandbox. Only after the retries,
 * as a last resort, force it. */
static void files_hide(void) {
    int i, gone = 0;
    if (!g_files.seen[0])
        return;
    for (i = 0; i < 10 && !gone; i++) {
        if (i)
            usleep(100000);
        gone = !unmount(g_files.seen, 0) || errno == EINVAL; /* EINVAL: already unmounted */
        if (!gone && errno != EBUSY) /* not "busy for a moment": waiting won't help */
            break;
    }
    if (!gone && unmount(g_files.seen, MNT_FORCE)) /* last resort, once the sandbox should be down */
        logmsg("WARN", "mods: unmount %s: errno %d", g_files.seen, errno);
    else
        rmdir(g_files.seen);
    g_files.seen[0] = 0;
}
#endif

#endif
