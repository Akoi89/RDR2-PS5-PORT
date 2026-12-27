/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * keep.h: listens to the core while the game is open, and keeps what it asks for in settings.ini.
 *
 * Part of rdr2-60fps.c, which has logmsg. */
#ifndef PORT_KEEP_H
#define PORT_KEEP_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "../core/host.h"

/* The first is 30, 60 or 0 for no limit, the next KEEP_NUMBERS are from 0 to 100, the others the menu's own short code (core/pages.h). */
enum { KEEP_NUMBERS = 4 };
static const char *const KEEP_KEYS[] = {"fps=", "triggers=", "light_bar=", "dualsense_buttons=", "stats=", "options=", "favourites=", "places="};
#define KEEP_CODE "0123456789abcdef:,;.-"

/* One of the menu's codes, without its line end, into `out`; anything else in it empties it. */
static int keep_code(char out[KEPT], const char *value) {
    const size_t n = strspn(value, KEEP_CODE);
    out[0] = 0;
    if (n >= KEPT || (value[n] && value[n] != '\n' && value[n] != '\r'))
        return 0;
    memcpy(out, value, n), out[n] = 0;
    return 1;
}

/* "key=value" becomes that line of the file at `path`; the rest of the file stays. Only the keys the
 * menu in the game changes: anything on the console can send packets. 1 when it was kept. */
static int keep_setting(const char *path, const char *line) {
    static char text[16384], code[KEPT];
    char other[512], *end;
    size_t n, got, key = 0, used = 0;
    unsigned i;
    int done = 0, ok;
    long v;
    FILE *f;
    for (i = 0; i < sizeof(KEEP_KEYS) / sizeof(KEEP_KEYS[0]); i++)
        if (!strncmp(line, KEEP_KEYS[i], strlen(KEEP_KEYS[i]))) {
            key = strlen(KEEP_KEYS[i]);
            break;
        }
    if (!key)
        return 0;
    if (i <= KEEP_NUMBERS) {
        v = strtol(line + key, &end, 10);
        if (end == line + key || *end || v < 0 || v > 100 || (!i && v && v != 30 && v != 60))
            return 0;
    } else if (strpbrk(line, "\r\n") || !keep_code(code, line + key)) {
        return 0;
    }
    if (!(f = fopen(path, "r")))
        return 0;
    got = fread(text, 1, sizeof(text) - 64, f);
    fclose(f);
    if (got == sizeof(text) - 64) /* longer than ours ever is: left alone */
        return 0;
    text[got] = 0;
    snprintf(other, sizeof(other), "%s.new", path);
    if (!(f = fopen(other, "w")))
        return 0;
    ok = 1;
    while (used < got) {
        n = strcspn(text + used, "\n");
        if (strncmp(text + used, line, key))
            ok &= fprintf(f, "%.*s\n", (int)n, text + used) >= 0;
        else if (!done++)
            ok &= fprintf(f, "%s\n", line) >= 0;
        used += n + 1;
    }
    if (!done)
        ok &= fprintf(f, "%s\n", line) >= 0;
    ok &= !fclose(f);
    if (!ok || rename(other, path)) {
        remove(other);
        return 0;
    }
    return 1;
}

/* Unused in the patcher's own tests, which have no game to listen to.
 * "L words" goes to the log, "S key=value" to the file, "B number" to `buttons` (src/pads.h), and "P number"
 * asks `numbers` how the console is doing (src/stats.h). Ends within about 2 s of the game closing. */
__attribute__((unused)) static void listen_core(int udp, const char *path, uint32_t pid, int (*open)(uint32_t pid),
                                                void (*buttons)(uint32_t pid, uint32_t number), void (*numbers)(uint32_t pid)) {
    const struct timeval tick = {0, 200000}; /* how soon a closed game is seen */
    static char s[KEPT + 64];
    setsockopt(udp, SOL_SOCKET, SO_RCVTIMEO, &tick, sizeof(tick));
    for (;;) {
        const ssize_t n = recv(udp, s, sizeof(s) - 1, 0);
        if (n < 0) {
            if (!open(pid))
                return;
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
                sleep(2); /* else it would spin */
            continue;
        }
        s[n] = 0;
        for (ssize_t i = 0; i < n; i++)
            if ((unsigned char)s[i] < ' ')
                s[i] = i > 1 ? '?' : 0; /* one packet, one line */
        /* These two read and write the game's memory. A question can still come in while the game is closing,
         * and that memory is on its way out then (seen on 14.23: a write refused 0.2 s before the end). */
        if (n > 2 && (s[0] == 'B' || s[0] == 'P') && s[1] == ' ' && !open(pid))
            return;
        if (n > 2 && s[0] == 'L' && s[1] == ' ')
            logmsg("GAME", "%s", s + 2);
        else if (n > 2 && s[0] == 'B' && s[1] == ' ')
            buttons(pid, (uint32_t)strtoul(s + 2, NULL, 10));
        else if (n > 2 && s[0] == 'P' && s[1] == ' ')
            numbers(pid);
        else if (n > 2 && s[0] == 'S' && s[1] == ' ' && !keep_setting(path, s + 2))
            logmsg("WARN", "couldn't keep %.60s", s + 2);
    }
}

#endif
