/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * shelf.h: which of the three RDR2 tiles the home screen shows: the PS4 game, its PS5 tile (tile.h) and
 * the launcher. The console keeps a list of every user's tiles, with one number that says whether a tile
 * is shown. Only that number is changed, for these titles, through SQLite, whose locks the console and
 * ShadowMountPlus use as well. Nothing is uninstalled, and a hidden title starts as ever.
 *
 * The console shows a title again each time it starts, and an open home screen looks at the list again when
 * the next app starts. While the game runs its own tile has to be there: it is the way back into the game,
 * and the PS5 tile would close the game without asking and start it anew. So it is hidden once the game is
 * closed. */
#ifndef PORT_SHELF_H
#define PORT_SHELF_H

#include <sqlite3.h>

#ifndef APP_DB
#define APP_DB "/system_data/priv/mms/app.db"
#endif
#define GAME_TILE "PPSA91898"
#define LAUNCHER_TILE "PPSA91899"

enum { SHELF_ALL, SHELF_BOTH, SHELF_GAME }; /* settings.ini's tiles */
enum { SHELF_PS4 = 1, SHELF_LAUNCHER = 2, SHELF_NO_TILE = 4 }; /* what shelf_set changed; the game has no PS5 tile there yet */

/* 138: installed, in the row of games. A game whose disc isn't in has another place, which stays the
 * console's business. Without the PS5 tile nothing is hidden, so a way into the game is always left. */
#define SHELF_THERE "dispLocation=138 AND titleId="
#define SHELF_WANT "(CASE WHEN ?2 AND EXISTS(SELECT 1 FROM %s WHERE " SHELF_THERE "'" GAME_TILE "' AND visible=1) THEN 0 ELSE 1 END)"

/* Runs it for one title; the first number it gives, how many rows it changed, or -1. */
static int shelf_run(sqlite3 *db, const char *sql, const char *title, int hide)
{
    sqlite3_stmt *s = NULL;
    int rc, n = -1;
    if (sqlite3_prepare_v2(db, sql, -1, &s, NULL) == SQLITE_OK) {
        sqlite3_bind_text(s, 1, title, -1, SQLITE_STATIC);
        if (sqlite3_bind_parameter_count(s) > 1)
            sqlite3_bind_int(s, 2, hide);
        rc = sqlite3_step(s);
        n = rc == SQLITE_ROW ? sqlite3_column_int(s, 0) : rc == SQLITE_DONE ? sqlite3_changes(db) : -1;
    }
    sqlite3_finalize(s);
    return n;
}

/* Looks (`write` 0) or changes: SHELF_*, or -1 when the list can't be used. */
static int shelf_pass(sqlite3 *db, const char *game, int want, int playing, int write)
{
    const char *const titles[] = {game, LAUNCHER_TILE};
    const int hide[] = {want != SHELF_ALL && !playing, want == SHELF_GAME};
    char table[8][40], sql[640];
    sqlite3_stmt *s = NULL;
    unsigned i, k, tables = 0;
    int n, did = 0;
    if (sqlite3_prepare_v2(db, "SELECT name FROM sqlite_master WHERE type='table' AND name GLOB 'tbl_iconinfo_[0-9]*' AND "
                               "NOT substr(name, 14) GLOB '*[^0-9]*'", -1, &s, NULL) != SQLITE_OK)
        return -1;
    while ((n = sqlite3_step(s)) == SQLITE_ROW && tables < 8)
        snprintf(table[tables++], sizeof(table[0]), "%s", (const char *)sqlite3_column_text(s, 0));
    sqlite3_finalize(s);
    if ((n != SQLITE_DONE && n != SQLITE_ROW) || !tables)
        return -1;
    for (i = 0; i < tables; i++) {
        snprintf(sql, sizeof(sql), "SELECT count(*) FROM %s WHERE " SHELF_THERE "?1 AND visible=1", table[i]);
        n = shelf_run(db, sql, GAME_TILE, 0);
        if (n < 0)
            return -1;
        did |= n ? 0 : SHELF_NO_TILE;
        for (k = 0; k < 2; k++) {
            if (write)
                snprintf(sql, sizeof(sql), "UPDATE %s SET visible=" SHELF_WANT " WHERE " SHELF_THERE "?1 AND visible!=" SHELF_WANT,
                         table[i], table[i], table[i]);
            else
                snprintf(sql, sizeof(sql), "SELECT count(*) FROM %s WHERE " SHELF_THERE "?1 AND visible!=" SHELF_WANT, table[i], table[i]);
            n = shelf_run(db, sql, titles[k], hide[k]);
            if (n < 0)
                return -1;
            did |= n ? 1 << k : 0;
        }
    }
    return did;
}

/* Shows what `want` says, and the game's own tile while it is `playing`. The list is opened for writing only
 * when something has to change. */
static int shelf_set(const char *path, const char *game, int want, int playing)
{
    sqlite3 *db = NULL;
    int did = -1;
    if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK) {
        sqlite3_busy_timeout(db, 1500);
        did = shelf_pass(db, game, want, playing, 0);
    }
    if (did < 0)
        logmsg("WARN", "home screen: the list of tiles can't be read (%s)", db ? sqlite3_errmsg(db) : "no memory");
    sqlite3_close(db);
    if (did <= 0 || !(did & (SHELF_PS4 | SHELF_LAUNCHER)))
        return did;
    db = NULL, did = -1;
    if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READWRITE, NULL) == SQLITE_OK) {
        sqlite3_busy_timeout(db, 1500);
        if (sqlite3_exec(db, "BEGIN IMMEDIATE", NULL, NULL, NULL) == SQLITE_OK) {
            did = shelf_pass(db, game, want, playing, 1);
            if (did < 0 || sqlite3_exec(db, "COMMIT", NULL, NULL, NULL) != SQLITE_OK) {
                logmsg("WARN", "home screen: %s", sqlite3_errmsg(db));
                sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
                sqlite3_close(db);
                return -1;
            }
        }
    }
    if (did < 0)
        logmsg("WARN", "home screen: the list of tiles can't be changed (%s)", db ? sqlite3_errmsg(db) : "no memory");
    sqlite3_close(db);
    return did;
}
#endif
