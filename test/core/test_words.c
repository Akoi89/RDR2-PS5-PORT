#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/words.h"
static int bad, all;
#define CHECK(c) do { all++; if (!(c)) bad++, printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } while (0)
static words w;
static const char *of(uint32_t k) { const char *s = words_find(&w, k); return s ? s : "(none)"; }
int main(void)
{
    CHECK(words_hash("a", 1) == 0xca2e9442 && words_hash("A", 1) == 0xca2e9442); /* the hash's published value */
    const char *file = "\xef\xbb\xbf# mine\r\n  MENU_ONE = Ride on \r\n0x1A2B3C4D=Two\\nlines = ok\n\n"
                       "0x5 =\nmenu_one = Later wins\nno sign here\n0xZZ = bad\ntwo words = bad\n = bad\n"
                       "0x123456789 = too long\nLAST = \xc3\xa9t\xc3\xa9 \\\\ end";
    CHECK(words_read(&w, file, strlen(file)) == 4);
    CHECK(!strcmp(of(words_hash("menu_one", 8)), "Later wins"));
    CHECK(!strcmp(of(0x1a2b3c4d), "Two\nlines = ok"));
    CHECK(!strcmp(of(5), ""));
    CHECK(!strcmp(of(words_hash("last", 4)), "\xc3\xa9t\xc3\xa9 \\ end"));
    CHECK(!words_find(&w, 6) && w.bad_line == 7);
    CHECK(words_read(&w, "", 0) == 0 && !words_find(&w, 5));
    /* more than fits: the first ones stay, nothing is written past the end */
    char *big = malloc(400000);
    size_t n = 0;
    for (int i = 0; i < 3000; i++) n += (size_t)snprintf(big + n, 400000 - n, "0x%x = text %d\n", i * 7919 + 1, i);
    CHECK(words_read(&w, big, n) == WORDS_MAX && w.bad_line == WORDS_MAX + 1);
    for (int i = 0; i < WORDS_MAX; i++) {
        char t[32]; snprintf(t, sizeof t, "text %d", i);
        CHECK(!strcmp(of((uint32_t)i * 7919 + 1), t));
    }
    memset(big, 'x', 400000), memcpy(big, "A = ", 4);
    CHECK(words_read(&w, big, 400000) == 0 && w.bad_line == 1 && w.used <= WORDS_BYTES);
    srand(1);
    for (int r = 0; r < 20000; r++) { /* any bytes at all; run with the sanitizers */
        for (int i = 0; i < 64; i++) big[i] = "0x1=\\n \t\r\n#aZ\xff"[rand() % 14];
        words_read(&w, big, (size_t)(rand() % 65));
        CHECK(w.used <= WORDS_BYTES);
    }
    free(big);
    printf("words: %d/%d checks passed\n", all - bad, all);
    return bad != 0;
}
