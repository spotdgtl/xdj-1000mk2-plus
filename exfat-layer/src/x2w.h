/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 spotdgtl (XDJ-1000MK2 Plus), written December 2026; builds on exfat_ro and x2f, Copyright (C) 2026 Audi Étoffe.
 * See the LICENSE file in this folder. */
/*
 * x2w - writes for the x2f view: what the player writes to the virtual FAT32 volume becomes the same change on the exFAT
 * volume (file data, sizes, new files and folders, deletes, dates). See x2w.c.
 */
#ifndef X2W_H
#define X2W_H

#include "x2f.h"

#ifdef __cplusplus
extern "C" {
#endif

/* write `nsect` sectors at volume-relative `lba` (same numbering as the exfat_vol read callback); 0 = ok */
typedef int (*x2w_write_fn)(void *ctx, uint32_t lba, uint32_t nsect, const void *buf);

typedef struct x2w x2w_t;

typedef struct {
    uint32_t inplace;     /* sectors written in place into existing files */
    uint32_t staged;      /* sectors written to a staging cluster (data not placed yet) */
    uint32_t synced;      /* directory entries made true on the stick */
    uint32_t created, deleted;
    uint32_t deferred;    /* entries that had to wait for their FAT chain */
    uint32_t dropped;     /* waiting entries given up (the list was full) */
    uint32_t failed;      /* writes that returned an error */
    uint32_t copies;      /* sectors moved from staging (or zero-filled) into place */
    uint32_t allocated;   /* exFAT clusters allocated for files */
    uint32_t nov, nbk, nos, nsg, nnd, npd;   /* table sizes now: FAT overrides, new homes, RAM sectors, staging, new folders, waiting */
    uint32_t fail_line;   /* where in x2w.c the last failure was */
    uint32_t moved;       /* entry sets moved into one sector before a change (see x2w.c) */
} x2w_stat;

/* x and v must outlive the writer. If the stick cannot be written (two FATs, no bitmap), the writer still opens: reads work and
 * every write fails. */
int  x2w_open(x2w_t **out, x2f_t *x, exfat_vol *v, const x2f_mem *mem, x2w_write_fn wr, void *wctx);
void x2w_close(x2w_t *w);
int  x2w_writable(const x2w_t *w);

/* the player's view of the virtual volume (same shape as x2f_read) */
int  x2w_read(x2w_t *w, uint32_t lba, uint32_t n, void *buf);
/* a write by the player; 0 = ok, -1 = failed (part of it may have reached the stick) */
int  x2w_write(x2w_t *w, uint32_t lba, uint32_t n, const void *buf);

const x2w_stat *x2w_stats(x2w_t *w);

#ifdef __cplusplus
}
#endif
#endif
