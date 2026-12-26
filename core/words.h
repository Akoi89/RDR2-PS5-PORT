/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * words.h: the player's own words for the game's texts, from settings beside the game:
 *
 *     # a comment
 *     PM_PANE_CFX = My words      a text's name
 *     0x1A2B3C4D = Two\nlines     or its number, as the "find this text" tool shows it
 *
 * A name's number is the engine's usual hash (one-at-a-time, lower case). The new texts stay in
 * the table's own memory, so the game can keep a pointer to one.
 * Freestanding C11; test/core/test_words.c. */
#ifndef PORT_WORDS_H
#define PORT_WORDS_H

#include <stddef.h>
#include <stdint.h>

#define WORDS_MAX 1024
#define WORDS_BYTES 65536

typedef struct {
    struct {
        uint32_t key, at;
    } word[WORDS_MAX]; /* sorted by key */
    uint32_t count, used, bad_line; /* bad_line: the first line left out, 0 = none */
    char text[WORDS_BYTES];
} words;

static inline uint32_t words_hash(const char *s, size_t n)
{
    uint32_t h = 0;
    for (size_t i = 0; i < n; i++) {
        const char c = s[i];
        h += (uint8_t)(c >= 'A' && c <= 'Z' ? c + 32 : c);
        h += h << 10, h ^= h >> 6;
    }
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}

static inline int words_hex(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
         : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

static inline int words_space(char c) { return c == ' ' || c == '\t' || c == '\r'; }

/* "0x" and up to 8 digits, or a name without spaces. 0 = neither. */
static inline int words_key(const char *s, size_t n, uint32_t *key)
{
    if (n > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        uint32_t v = 0;
        if (n > 10)
            return 0;
        for (size_t i = 2; i < n; i++) {
            const int d = words_hex(s[i]);
            if (d < 0)
                return 0;
            v = v << 4 | (uint32_t)d;
        }
        *key = v;
        return 1;
    }
    for (size_t i = 0; i < n; i++)
        if (words_space(s[i]))
            return 0;
    *key = words_hash(s, n);
    return n > 0;
}

/* where the key is, or where it belongs */
static inline uint32_t words_place(const words *w, uint32_t key)
{
    uint32_t lo = 0, hi = w->count;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2;
        if (w->word[mid].key < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

/* One line's text into the table; a key that is there already gets the later text. */
static inline int words_add(words *w, uint32_t key, const char *s, size_t n)
{
    const uint32_t at = w->used, i = words_place(w, key);
    const int there = i < w->count && w->word[i].key == key;
    if (n + 1 > WORDS_BYTES - w->used || (!there && w->count == WORDS_MAX))
        return 0;
    for (size_t k = 0; k < n; k++) {
        char c = s[k];
        if (c == '\\' && k + 1 < n && (s[k + 1] == 'n' || s[k + 1] == '\\'))
            c = s[++k] == 'n' ? '\n' : '\\';
        w->text[w->used++] = c;
    }
    w->text[w->used++] = 0;
    if (!there) {
        for (uint32_t k = w->count++; k > i; k--)
            w->word[k] = w->word[k - 1];
        w->word[i].key = key;
    }
    w->word[i].at = at;
    return 1;
}

/* Reads the whole file. Gives the number of texts; a line that makes no sense is left out. */
static inline uint32_t words_read(words *w, const char *s, size_t n)
{
    size_t at = 0;
    uint32_t line = 0;
    w->count = w->used = w->bad_line = 0;
    if (n >= 3 && (uint8_t)s[0] == 0xef && (uint8_t)s[1] == 0xbb && (uint8_t)s[2] == 0xbf)
        at = 3; /* some editors put a mark at the start */
    while (at < n) {
        size_t end = at, eq, a, b;
        uint32_t key;
        line++;
        while (end < n && s[end] != '\n')
            end++;
        a = at, b = end, at = end + 1;
        while (a < b && words_space(s[a]))
            a++;
        while (b > a && words_space(s[b - 1]))
            b--;
        if (a == b || s[a] == '#')
            continue;
        for (eq = a; eq < b && s[eq] != '=';)
            eq++;
        size_t kend = eq, v = eq + 1;
        while (kend > a && words_space(s[kend - 1]))
            kend--;
        while (v < b && words_space(s[v]))
            v++;
        if (eq == b || !words_key(s + a, kend - a, &key) || !words_add(w, key, s + v, v < b ? b - v : 0)) {
            if (!w->bad_line)
                w->bad_line = line;
        }
    }
    return w->count;
}

/* The player's text for this one, or NULL: the game's own. */
static inline const char *words_find(const words *w, uint32_t key)
{
    const uint32_t i = words_place(w, key);
    return i < w->count && w->word[i].key == key ? w->text + w->word[i].at : NULL;
}

#endif
