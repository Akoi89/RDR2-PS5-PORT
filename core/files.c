/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * files.c: runs inside the game, on whichever of its threads opens a file. See files.h. */
#include "files.h"

void *files_device(const char *path, int read_only, int root, int more);
int files_object(uint32_t name, int kind, uint32_t handle, uint32_t image, int a, int b);
void files_texts(files_book *book, const files_moves *moves);

files_table_t files_table = {.count = 0}; /* filled by the payload */

static void files_note(const char *path)
{
    files_table_t *t = &files_table;
    uint32_t len = 0, at;
    while (path[len] && len < 255)
        len++;
    if (t->names_used >= t->names_room)
        return;
    at = __atomic_fetch_add(&t->names_used, len + 1, __ATOMIC_RELAXED);
    if (at + len + 1 <= t->names_room) /* the memory is zero: the end is there already */
        for (uint32_t i = 0; i < len; i++)
            t->names[at + i] = path[i];
}

/* instead of the game's GetDevice */
void *files_device(const char *path, int read_only, int root, int more)
{
    files_table_t *t = &files_table;
    if (path) {
        const uint64_t key = files_key(path);
        uint32_t low = 0, high = t->count;
        if (t->names_room)
            files_note(path);
        while (low < high) {
            const uint32_t mid = (low + high) / 2;
            if (t->keys[mid] < key)
                low = mid + 1;
            else
                high = mid;
        }
        /* A folder device leaves the path as it is, nothing at all, when the place it starts with isn't there. */
        if (low < t->count && t->keys[low] == key && t->known(path)) {
            t->uses[low]++;
            return &t->folders[low];
        }
    }
    return t->device(path, read_only, root, more);
}

/* instead of the function an archive announces each of its resources with */
int files_object(uint32_t name, int kind, uint32_t handle, uint32_t image, int a, int b)
{
    files_table_t *t = &files_table;
    const int object = t->object(name, kind, handle, image, a, b);
    if (object == -1 || handle < 0x10000 || handle >= 0x40000000) /* 0: loose files, ours too */
        return object;
    uint32_t low = 0, high = t->loose_count;
    while (low < high) {
        const uint32_t mid = (low + high) / 2;
        if (t->loose[mid].name < name)
            low = mid + 1;
        else
            high = mid;
    }
    for (; low < t->loose_count && t->loose[low].name == name; low++) { /* the same name, another ending */
        files_loose *l = &t->loose[low];
        if (l->kind < 0)
            l->kind = t->kind((const char *)l->ending);
        if (l->kind == kind) {
            l->uses++;
            t->announce((const char *)l->path, (const char *)l->as, 0, 0);
        }
    }
    return object;
}

/* ---- the game's texts ---- */

/* where something of the table is now; 0 = it isn't one of its parts */
static uint64_t files_moved(const files_moves *m, uint64_t at)
{
    for (int i = 0; i < m->parts && i < 4; i++)
        if (at - m->part[i].from < (m->part[i].size & 0xffffffffffffffu)) {
            const uint64_t *l = m->list + (m->part[i].size >> 56) * 3;
            return at + l[3] - l[2];
        }
    return 0;
}

/* The game only takes addresses inside the table itself when it moves one, so ours is taken out before.
 * Any address in it will do: afterwards the word is put in again. */
static void files_words_out(files_book *b, const files_moves *m)
{
    const files_table_t *t = &files_table;
    files_entry **first = (files_entry **)files_moved(m, (uint64_t)b->first);
    for (uint32_t i = 0; first && b->count && i < t->word_count; i++) {
        const uint32_t key = t->word_keys[i];
        files_entry *e = (files_entry *)files_moved(m, (uint64_t)first[key % b->count]);
        while (e && e->key != key)
            e = (files_entry *)files_moved(m, (uint64_t)e->next);
        files_text *text = e ? (files_text *)files_moved(m, (uint64_t)e->text) : 0;
        if (text && text->chars - (uint64_t)t->words < t->words_size)
            text->chars = (uint64_t)e->text;
    }
}
static void files_words_in(files_book *b)
{
    files_table_t *t = &files_table;
    for (uint32_t i = 0; b->first && b->count && i < t->word_count; i++) {
        const uint32_t key = t->word_keys[i];
        files_entry *e = b->first[key % b->count];
        while (e && e->key != key)
            e = e->next;
        if (e && e->text)
            e->text->chars = (uint64_t)(t->words + t->word_at[i]), t->words_put++;
    }
}

/* "DUALSHOCK(R)4" in any letters, with or without the sign and spaces, becomes "DualSense": never longer. */
static int files_shock(const char *s)
{
    static const char OLD[] = "dualshock";
    uint32_t i = 0;
    while (i < 9 && files_letter(s[i]) == OLD[i])
        i++;
    return i == 9;
}
static uint32_t files_controller(char *s)
{
    static const char NEW[] = "DualSense";
    uint32_t n = 0;
    while (*s && !files_shock(s))
        s++;
    if (!*s) /* nearly all of them: not written to */
        return 0;
    for (char *to = s;; n++) {
        while (*s && !files_shock(s))
            *to++ = *s++;
        if (!*s) {
            *to = 0;
            return n;
        }
        const char *end = s += 9;
        for (;; end++) {
            if (end[0] == (char)0xc2 && (end[1] == (char)0xae || end[1] == (char)0xa0)) /* (R), a fixed space */
                end++;
            else if (end[0] == (char)0xe2 && end[1] == (char)0x84 && end[2] == (char)0xa2) /* TM */
                end += 2;
            else if (*end != ' ')
                break;
        }
        if (*end == '4')
            s = (char *)end + 1;
        for (uint32_t i = 0; i < 9; i++)
            *to++ = NEW[i];
    }
}

/* instead of the function each table of texts goes through when it was loaded or moved */
void files_texts(files_book *b, const files_moves *moves)
{
    files_table_t *t = &files_table;
    if (t->words_put)
        files_words_out(b, moves);
    t->texts(b, moves);
    t->books++;
    if (t->controller)
        for (uint32_t i = 0; b->first && i < b->count; i++)
            for (files_entry *e = b->first[i]; e; e = e->next)
                if (e->text && e->text->chars)
                    t->controllers += files_controller((char *)e->text->chars);
    files_words_in(b);
}

/* the payload looks for all of them by name; this keeps the hooks in */
void *const files_hooks[3] = {(void *)files_device, (void *)files_object, (void *)files_texts};
