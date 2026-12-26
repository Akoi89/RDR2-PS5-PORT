/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * handoff.h: what the launcher tells the payload. An app can't write to /data, so the launcher fills
 * this block in inside the payload before it sends it to the ELF loader. All zero but the mark:
 * loaded by hand. */
#ifndef PORT_HANDOFF_H
#define PORT_HANDOFF_H

#include <stdint.h>

#define HANDOFF_MARK "RDR2PS5PORT/one"
typedef struct {
    char mark[16];
    uint16_t tell_port; /* not 0: only report to 127.0.0.1:this, then end */
    uint16_t play;      /* start the game once `launcher` has closed */
    char launcher[12];  /* its title id */
    char settings[8000]; /* the new settings.ini; empty: leave it */
} handoff;

/* The report: title, version, settings.ini and the last log, each ending in a 0. Empty title: the
 * game isn't installed. */
#endif
