/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * files.h: the player's own files instead of the game's. What the payload (src/files.h) hands to the
 * part that runs inside the game (core/files.c).
 *
 * The game opens everything by a name like common:/data/visualsettings.dat and asks one function
 * which device has it. A folder is such a device too: a table of functions, a parent, a path, and how
 * much of the asked name to leave out. We make one for each file, whose path is the whole file, so it
 * doesn't matter how the game writes the name. Textures and models are streamed out of archives; right
 * after an archive has announced one that we have, ours is announced the way the game does its own
 * loose files, and the later one counts. */
#ifndef PORT_FILES_H
#define PORT_FILES_H

#include <stdint.h>

/* the game's own folder device, rage::fiDeviceRelative in 1.32 */
typedef struct {
    uint64_t table, parent;
    char path[256];
    int32_t skip;
    uint8_t read_only, pad[3];
} files_folder;
_Static_assert(sizeof(files_folder) == 0x118, "as big as the game's");

/* The game's texts: a table for each language and part of the game, which it loads, moves and frees whole.
 * Every one goes through one function that turns the distances in it into addresses. */
typedef struct {
    uint64_t table, more, chars;
} files_text;
typedef struct files_entry {
    uint32_t key, pad;
    files_text *text;
    struct files_entry *next;
} files_entry;
typedef struct {
    uint64_t table, more;
    files_entry **first; /* key % count */
    uint32_t count, uses, used, pad;
} files_book;
/* Where the parts of a table were, and where they are now. */
typedef struct {
    const uint64_t *list; /* three numbers for each: [2] where it was, [3] where it is */
    uint64_t more[2];
    struct {
        uint64_t from, size; /* the top 8 bits: its number in the list */
    } part[4], now[4];
    uint8_t parts;
} files_moves;
_Static_assert(sizeof(files_text) == 24 && sizeof(files_entry) == 24 && __builtin_offsetof(files_moves, parts) == 0x98, "as the game's");

/* one of its loose resources */
typedef struct {
    uint32_t name; /* the game's number for the name without its ending */
    int32_t kind;  /* the game's number for the ending, -1 until it was asked */
    uint64_t path, as, ending; /* text */
    uint32_t uses, pad;
} files_loose;

typedef struct {
    /* the game's functions, both without our hook */
    void *(*device)(const char *path, int read_only, int root, int more);
    int (*object)(uint32_t name, int kind, uint32_t handle, uint32_t image, int a, int b);
    int (*announce)(const char *path, const char *as, int must, int over);
    int (*kind)(const char *ending);
    _Bool (*known)(const char *path); /* does it start with a place that is there, like common:/ */
    void (*texts)(files_book *book, const files_moves *moves);
    /* sorted by key; the device with the same number belongs to it */
    const uint64_t *keys;
    files_folder *folders;
    uint32_t *uses;
    files_loose *loose; /* sorted by name */
    uint32_t count, loose_count;
    /* every name the game asks for, one after the other, while there is room: settings.ini, list_files */
    char *names;
    uint32_t names_room, names_used;
    /* the player's own words, sorted by key, and where each text is in words */
    const uint32_t *word_keys, *word_at;
    const char *words;
    uint32_t word_count, words_size;
    int32_t controller; /* 1: the DualShock 4 in the texts is a DualSense */
    uint32_t books, words_put, controllers; /* how many so far */
} files_table_t;

static inline char files_letter(char c)
{
    return c == '\\' ? '/' : c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
}
/* a name's number for our own list: the same for any mix of letters and slashes */
static inline uint64_t files_key(const char *s)
{
    uint64_t h = 0xcbf29ce484222325u;
    while (*s)
        h = (h ^ (uint8_t)files_letter(*s++)) * 0x100000001b3u;
    return h;
}
/* the game's own number for a resource's name (Jenkins, one at a time) */
static inline uint32_t files_name(const char *s, uint32_t len)
{
    uint32_t h = 0;
    while (len--)
        h += (uint8_t)files_letter(*s++), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}

#endif
