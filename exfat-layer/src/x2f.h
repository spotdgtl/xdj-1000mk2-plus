/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 Audi Étoffe
 * Modified for XDJ-1000MK2 Plus by spotdgtl, November-December 2026: the functions the writer (x2w) and the memory caps need.
 * See the LICENSE file in this folder. */
/*
 * x2f - present a mounted exFAT volume to a FAT32 driver as a virtual, read-only FAT32 volume.
 *
 * The FAT32 driver reads sectors through x2f_read(); everything is synthesized on demand:
 *   - boot sector / FSInfo (sectors 0,1,6,7)
 *   - the FAT (two identical copies), built from the exFAT FAT / contiguous-file flags
 *   - directories, converted from exFAT entry sets to FAT long-name + short-name entries
 * File data sectors pass straight through to the device (1:1 cluster numbering).
 *
 * Cluster numbers are virtual and are assigned when a directory is first listed, in blocks that
 * start on a FAT-sector boundary, so a FAT sector is never served before its content is final
 * (the FAT driver may cache it indefinitely). A directory is generated the first time one of its
 * sectors is requested. Call x2f_prefetch_all() to generate everything eagerly (tests).
 *
 * Limits: 512-byte sectors, files < 4 GiB (larger files are hidden), ValidDataLength is not represented. Writes: x2w.h.
 *
 * Memory (hx_exsave): per listed folder, about 24 bytes and one or two bytes per child, kept for the insertion; everything else
 * (a child's exFAT details, listings) is read again from the stick when needed. The writer holds a folder (x2f_dir_hold) before
 * it changes that folder on the stick; a held folder's children are kept in full.
 */
#ifndef X2F_H
#define X2F_H

#include "exfat_ro.h"

#ifdef __cplusplus
extern "C" {
#endif

#define X2F_OK            0
#define X2F_ERR_IO       (-1)
#define X2F_ERR_UNSUPPORTED (-2)
#define X2F_ERR_NOMEM    (-3)
#define X2F_ERR_RANGE    (-4)
#define X2F_ERR_CORRUPT  (-5)
#define X2F_ERR_FULL     (-6)   /* out of virtual directory clusters */

typedef struct {
    void *(*alloc)(void *ctx, uint32_t bytes);
    void  (*release)(void *ctx, void *p);
    void  *ctx;
} x2f_mem;

typedef struct x2f x2f_t;

/* v must be a mounted exFAT volume that outlives the facade. The virtual volume never exceeds the
 * real volume's size and uses clusters of at most 32 KB (real clusters of any size are supported).
 * cache_bytes: memory budget for generated directory contents. */
int  x2f_open(x2f_t **out, exfat_vol *v, const x2f_mem *mem, uint32_t cache_bytes);
void x2f_close(x2f_t *x);

/* partition-relative sector read of the virtual FAT32 volume (same shape as the I/O callback) */
int  x2f_read(x2f_t *x, uint32_t lba, uint32_t nsect, void *buf);
uint32_t x2f_total(const x2f_t *x);                                                    /* size of the virtual volume in sectors */
uint32_t x2f_data_map(x2f_t *x, uint32_t lba, uint32_t n, uint32_t *real_out);   /* writes: where does this file-data sector really live (0 = not file data) */
uint32_t x2f_total_sectors(const x2f_t *x);
uint32_t x2f_data_start(const x2f_t *x);                                         /* hx_exsave: the data region's first sector */
void     x2f_set_record_cap(x2f_t *x, uint32_t bytes);                           /* hx_exfat: cap on memory that stays */
void     x2f_set_body_cap(x2f_t *x, uint32_t bytes);                             /* hx_audit exlimit: cap on bodies that can be read again */
void     x2f_body_stats(const x2f_t *x, uint32_t *resident, uint32_t *bytes, uint32_t *dropped, uint32_t *rebuilt, uint32_t *placed);

/* hx_exsave: for the writer (x2w.c) */
#define X2F_W_NONE 0
#define X2F_W_DIR  1
#define X2F_W_FILE 2
#define X2F_W_ERR  3   /* a folder's cluster, but the folder could not be listed */
typedef struct { uint32_t idx, start, n; } x2f_where_t;
int      x2f_where(x2f_t *x, uint32_t vc, x2f_where_t *w);               /* DIR: idx = the folder (listed now if it never was) */
uint32_t x2f_file_rfirst(x2f_t *x, uint32_t vfc);                         /* a listed file's exFAT first cluster (0: none) */
int      x2f_cut(x2f_t *x, uint32_t vc);                                  /* holds the folder it is in; 0 = ok */
int      x2f_cut_next(x2f_t *x, uint32_t vc);                             /* the clusters after vc in its file or folder */
void     x2f_cut_real(x2f_t *x, uint32_t rfirst, uint32_t vfc, uint32_t keep);
void     x2f_claim(x2f_t *x, uint32_t vc);
uint32_t x2f_fat_synth(x2f_t *x, uint32_t vc);
uint32_t x2f_vshift(const x2f_t *x);
uint32_t x2f_fend(const x2f_t *x);
uint32_t x2f_fat_sectors(const x2f_t *x);
int      x2f_dir_info(x2f_t *x, uint32_t i, uint32_t *first, uint32_t *len, uint8_t *nofat, uint8_t *root);
int      x2f_dir_hold(x2f_t *x, uint32_t i);                              /* before the writer changes listed folder i on the stick */
int      x2f_dir_pin(x2f_t *x, uint32_t i);                               /* holds it too */
int      x2f_dir_pinned(const x2f_t *x, uint32_t i);
void     x2f_dir_refresh(x2f_t *x, uint32_t i);
uint32_t x2f_dir_parent(x2f_t *x, uint32_t i);                           /* 0xFFFFFFFF: none (the root) */
void     x2f_dir_setx(x2f_t *x, uint32_t i, uint32_t xlen, uint8_t nofat);   /* the writer grew folder i on the stick */

/* diagnostics: directories generated, file-data reads, FAT sectors served so far */
void x2f_stats(const x2f_t *x, uint32_t *dirs, uint32_t *data, uint32_t *fat);
/* memory: folders listed, bytes that stay, bytes of cached listings, folders held */
void x2f_mem_stats(const x2f_t *x, uint32_t *gens, uint32_t *rec_bytes, uint32_t *cache_bytes, uint32_t *held);

/* generate every directory (and register all file extents) */
int  x2f_prefetch_all(x2f_t *x);

#ifdef __cplusplus
}
#endif
#endif
