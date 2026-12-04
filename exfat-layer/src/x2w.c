/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 spotdgtl (XDJ-1000MK2 Plus), written December 2026; builds on exfat_ro and x2f, Copyright (C) 2026 Audi Étoffe.
 * See the LICENSE file in this folder. */
/*
 * x2w - writes for the x2f view. What the player writes to the virtual FAT32 volume becomes the same change on the exFAT stick.
 *
 * The player's view (x2w_read) is x2f's synthesized volume with four things on top:
 *   - FAT overrides: the player's FAT entries where they differ from the synthesized FAT;
 *   - new homes: virtual clusters whose data lives somewhere else on the stick (new files, grown files, staged data);
 *   - a RAM overlay: sectors with no place on the stick (FSInfo, boot sector; a listed folder's sector until x2f lists the same);
 *   - cut (in x2f): clusters of a listed file or folder that the player freed or relinked are no longer that file's.
 *
 * Writes:
 *   - data inside an existing file: in place on the stick;
 *   - data anywhere else (a new file, a grown file, a cluster written before its FAT entry and directory entry): "staged" on a
 *     free cluster of the stick that is reserved in RAM only (the stick's bitmap still says free: nothing is lost or leaked when
 *     the stick is pulled), then adopted or copied into place once the file's directory entry says where it belongs;
 *   - FAT sectors: the overrides; a listed file whose chain the player changed is cut there;
 *   - directory sectors: every short entry that changed is made true on the stick. Its exFAT entry set is found by name and
 *     updated (size, clusters, dates, attributes) or created; an entry that went away is deleted. A new size places the file's
 *     clusters: the ones it has stay, new ones are adopted from staging (when the data is already laid out right) or taken from
 *     the free pool, and data is copied where it is not in place yet. Disk order: VolumeDirty set, bitmap set, data, FAT chain,
 *     entry set, bitmap clear, VolumeDirty clear (each write call). An entry whose FAT chain is not complete yet (the player writes
 *     FAT and directory in either order) waits in a short list and is tried again after the next FAT or directory write.
 *   - A listed folder that gains or loses an entry on the stick keeps x2f's listing as it was (pinned): listing it again would
 *     place its files elsewhere. A folder whose entries only changed size or dates is listed again, and the player's copy of the
 *     sector is dropped when the new listing shows the same.
 * A folder on the stick that has no room for a new entry gets one more cluster (exFAT needs three entries for a short name where
 * FAT needs one).
 * Pulled out mid-save: an entry set reaches the stick in one sector write wherever it can. A new set of up to 16 entries is placed
 * inside one sector (slots left before it past the end-of-folder mark become unused entries first, in their own write); a set
 * that lies across two sectors moves into one sector before its first change of size or clusters (the new set, then the old one
 * marked unused: a pull in between leaves two sets for one file, or the old set's leftover entries, which a disk check tidies).
 * Otherwise a pull leaves only what a disk check repairs without loss: VolumeDirty, clusters marked in use that nothing uses, a
 * chain longer than its file. Renaming a folder has a moment with two entries for it.
 * Not done: names outside printable ASCII for new entries (the stick's up-case table would be needed), two-FAT (TexFAT) volumes.
 * Those writes stay in the player's view only and the write call fails.
 * A folder the player deletes while the stick still has entries in it (a delete that failed) leaves their clusters allocated.
 */
#include "x2w.h"

#define SS 512u
#define NONE 0xFFFFFFFFu
#define VMASK 0x0FFFFFFFu
#define XEOC 0xFFFFFFFFu
#define OPOOL 32u                /* RAM sectors per pool */
#define NPOOL 8u
#define NPEND 64u
#define WHOLE 16u                /* a waiting item that covers every entry of its sector */
#define NEWDIR 0x80000000u       /* folder ids: x2f's folder index + 1, or NEWDIR | index of a folder made this session */
#define NSHARE 8u                /* folders with a second entry (a rename or move under way) */
#define FAIL (g_fail_line = __LINE__, -1)   /* the line of the last failure (diagnostic: x2w_stats) */
static uint32_t g_fail_line;

typedef struct { uint32_t vc, val; } w_fov;
typedef struct { uint32_t vc, rsec, mask, fid, sc; } w_bk;   /* vc lives at real sectors rsec..; mask: sectors holding data;
                                                                 * fid: a folder's cluster; sc: the staging cluster, 0 = placed */
typedef struct { uint32_t lba; uint8_t *d; } w_ovl;
typedef struct { uint32_t rc, live, next; } w_stg;            /* a staging cluster: slots in use, next free slot */
typedef struct { uint32_t first, len, vfirst, pfid; uint8_t nofat; } w_nd;   /* a folder made this session (vfirst: the player's
                                                                               * first cluster; pfid: its parent) */
typedef struct { uint32_t lba, slot; } w_pend;
typedef struct { uint32_t first, len; uint8_t nofat, root; } w_xd;   /* an exFAT folder (root: len 0, the FAT chain) */
typedef struct { uint32_t n; uint32_t lba[19]; uint16_t off[19]; uint8_t e[19 * 32];
                 uint32_t fl_lba; uint16_t fl_off, fl_n; } w_set;   /* fl_*: slots that become unused entries first (set_new) */
typedef struct { uint32_t cl, off, pos, hops; int end; } w_it;

struct x2w {
    x2f_t *x; exfat_vol *v; x2f_mem mem; x2w_write_fn wr; void *wctx;
    uint32_t Sd, F, total, fend, vsh, vspc, rsh, d, heap, ccount;
    uint32_t *bm_ch, bm_nch, cur;
    uint8_t ok, dirty_was, dirty_on, broken, touched;
    uint8_t xerr;                      /* x2f could not list a folder this write needed */
    w_fov *ov; uint32_t nov, cov;
    w_bk *bk; uint32_t nbk, cbk;
    w_ovl *os; uint32_t nos, cos;
    uint8_t **of; uint32_t nof, cof;
    uint8_t *pool[NPOOL]; uint32_t npool;
    w_stg *sg; uint32_t nsg, csg;
    w_nd *nd; uint32_t nnd, cnd;
    uint32_t *rl, crl;
    uint32_t tail, lastold;
    w_pend pd[NPEND], pd2[NPEND]; uint32_t npd;     /* waiting entries (pd2: pend_run's copy) */
    uint32_t sh[NSHARE], nsh;          /* exFAT first clusters of folders that have a second entry for now */
    w_set set;
    uint32_t fr_lba[19]; uint16_t fr_off[19]; uint32_t fr_n;      /* a free run (xd_find, xd_room) */
    uint32_t fl_lba; uint16_t fl_off, fl_n; uint8_t fr_end, fr_e0;  /* its fillers; whether (and from which slot) it is past the end mark */
    uint8_t s_old[SS], s_prev[2 * SS], s_rmw[SS], s_cp[SS], p_sec[SS], p_prev[2 * SS];   /* *_prev: the two sectors before */
    uint8_t isec[SS], bsec[SS], fsec[SS];
    uint32_t isec_lba, bsec_lba, fsec_lba, fsec_dirty;
    uint16_t nm[256], nm2[256];
    x2w_stat st;
};

/* ---------------- small helpers ---------------- */

static void mset(void *d, int c, uint32_t n) { uint8_t *p = (uint8_t *)d; while (n--) *p++ = (uint8_t)c; }
static void mcpy(void *d, const void *s, uint32_t n) {
    uint8_t *a = (uint8_t *)d; const uint8_t *b = (const uint8_t *)s;
    while (n--) *a++ = *b++;
}
static int same(const void *a, const void *b, uint32_t n) {
    const uint8_t *p = (const uint8_t *)a, *q = (const uint8_t *)b;
    while (n--) if (*p++ != *q++) return 0;
    return 1;
}
static int zero(const uint8_t *p, uint32_t n) { while (n--) if (*p++) return 0; return 1; }
static uint32_t le16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t le32(const uint8_t *p) { return le16(p) | le16(p + 2) << 16; }
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v); put16(p + 2, v >> 16); }
static uint16_t fold(uint32_t c) { return (uint16_t)((c >= 'a' && c <= 'z') ? c - 32 : c); }
static uint32_t name_ents(uint32_t n) { uint32_t q = 0; while (n > 15) { n -= 15; q++; } return q + (n ? 1 : 0); }  /* no divide on SH */
static uint32_t fclus(const uint8_t *e) { return le16(e + 20) << 16 | le16(e + 26); }
static uint32_t rbase(const x2w_t *w, uint32_t rc) { return w->heap + ((rc - 2) << w->rsh); }
static uint32_t vlba(const x2w_t *w, uint32_t vc) { return w->Sd + ((vc - 2) << w->vsh); }
static uint32_t vc_of(const x2w_t *w, uint32_t lba) { return ((lba - w->Sd) >> w->vsh) + 2; }

static void *wal(x2w_t *w, uint32_t n) { return w->mem.alloc(w->mem.ctx, n); }
static void wfr(x2w_t *w, void *p) { if (p) w->mem.release(w->mem.ctx, p); }
static int grow(x2w_t *w, void **arr, uint32_t *cap, uint32_t need, uint32_t esz) {
    uint32_t nc;
    void *p;
    if (need <= *cap) return 0;
    nc = *cap ? *cap : 8;
    while (nc < need) nc <<= 1;
    p = wal(w, nc * esz);
    if (!p) return FAIL;
    if (*arr) { mcpy(p, *arr, *cap * esz); wfr(w, *arr); }
    *arr = p; *cap = nc;
    return 0;
}

/* ---------------- the stick ---------------- */

static int vrd(x2w_t *w, uint32_t lba, uint32_t n, void *b) { return exfat_read_sectors(w->v, lba, n, b) ? -1 : 0; }
static int vwr(x2w_t *w, uint32_t lba, uint32_t n, const void *b) {
    w->v->sbuf_lba = NONE; w->v->fbuf_lba = NONE;          /* exfat_ro's cached sectors may be among these */
    if (w->isec_lba - lba < n) w->isec_lba = NONE;
    if (b != w->bsec && w->bsec_lba - lba < n) w->bsec_lba = NONE;
    if (b != w->fsec && w->fsec_lba - lba < n) w->fsec_lba = NONE;
    return w->wr(w->wctx, lba, n, b) ? -1 : 0;
}
/* VolumeDirty (boot sector byte 106, bit 1; outside the boot checksum) while the stick's structures change */
static int dirty(x2w_t *w) {
    if (w->dirty_on || w->dirty_was) return 0;
    if (vrd(w, 0, 1, w->s_rmw)) return FAIL;
    w->s_rmw[106] |= 2;
    if (vwr(w, 0, 1, w->s_rmw)) return FAIL;
    w->dirty_on = 1;
    return 0;
}
static void clean(x2w_t *w) {
    if (!w->dirty_on || w->broken) return;
    if (vrd(w, 0, 1, w->s_rmw)) return;
    w->s_rmw[106] &= (uint8_t)~2u;
    if (!vwr(w, 0, 1, w->s_rmw)) w->dirty_on = 0;
}

/* the exFAT FAT, through one cached sector (written back by fat_flush) */
static int fat_flush(x2w_t *w) {
    if (!w->fsec_dirty) return 0;
    if (vwr(w, w->fsec_lba, 1, w->fsec)) return FAIL;
    w->fsec_dirty = 0;
    return 0;
}
static int fat_load(x2w_t *w, uint32_t lba) {
    if (w->fsec_lba == lba) return 0;
    if (fat_flush(w)) return FAIL;
    if (vrd(w, lba, 1, w->fsec)) { w->fsec_lba = NONE; return FAIL; }
    w->fsec_lba = lba;
    return 0;
}
static int xfat_get(x2w_t *w, uint32_t c, uint32_t *val) {
    if (c < 2 || c - 2 >= w->ccount || fat_load(w, w->v->fat_lba + (c >> 7))) return FAIL;
    *val = le32(w->fsec + ((c & 127) << 2));
    return 0;
}
static int xfat_set(x2w_t *w, uint32_t c, uint32_t val) {
    if (c < 2 || c - 2 >= w->ccount || dirty(w) || fat_load(w, w->v->fat_lba + (c >> 7))) return FAIL;
    put32(w->fsec + ((c & 127) << 2), val);
    w->fsec_dirty = 1;
    return 0;
}
/* the cluster after c: the next one (contiguous) or from the FAT; 0 if there is none */
static uint32_t xnext(x2w_t *w, uint32_t c, int nofat) {
    uint32_t n;
    if (nofat) n = c + 1;
    else if (xfat_get(w, c, &n)) return 0;
    return (n >= 2 && n - 2 < w->ccount) ? n : 0;
}

/* the allocation bitmap */
static int bm_at(x2w_t *w, uint32_t c, uint32_t *bit) {
    uint32_t i = c - 2, sec = i >> 12, k = sec >> w->rsh, lba;
    if (c < 2 || i >= w->ccount || k >= w->bm_nch) return FAIL;
    lba = rbase(w, w->bm_ch[k]) + (sec & ((1u << w->rsh) - 1));
    if (w->bsec_lba != lba) {
        if (vrd(w, lba, 1, w->bsec)) { w->bsec_lba = NONE; return FAIL; }
        w->bsec_lba = lba;
    }
    *bit = i & 4095u;
    return 0;
}
static int bm_get(x2w_t *w, uint32_t c) {
    uint32_t b;
    if (bm_at(w, c, &b)) return FAIL;
    return (w->bsec[b >> 3] >> (b & 7)) & 1;
}
static int bm_put(x2w_t *w, uint32_t c, int used) {
    uint32_t b;
    if (dirty(w) || bm_at(w, c, &b)) return FAIL;
    if (used) w->bsec[b >> 3] |= (uint8_t)(1u << (b & 7));
    else w->bsec[b >> 3] &= (uint8_t)~(1u << (b & 7));
    return vwr(w, w->bsec_lba, 1, w->bsec);
}

/* staging clusters: free on the stick, reserved here */
static w_stg *sg_get(x2w_t *w, uint32_t rc) {
    uint32_t i;
    for (i = 0; i < w->nsg; i++) if (w->sg[i].rc == rc) return &w->sg[i];
    return 0;
}
static void sg_drop(x2w_t *w, uint32_t rc) {
    uint32_t i;
    for (i = 0; i < w->nsg; i++) if (w->sg[i].rc == rc) { w->sg[i] = w->sg[--w->nsg]; return; }
}
static void sg_release(x2w_t *w, uint32_t rc) {
    w_stg *s = sg_get(w, rc);
    if (s && (!s->live || !--s->live)) sg_drop(w, rc);
}

/* a free cluster that is not staging: pref if it is one, else the next one from the cursor */
static int find_free(x2w_t *w, uint32_t pref, uint32_t *out) {
    uint32_t n, c, b;
    if (pref >= 2 && pref - 2 < w->ccount && !sg_get(w, pref)) {
        int u = bm_get(w, pref);
        if (u < 0) return FAIL;
        if (!u) { *out = pref; return 0; }
    }
    c = w->cur;
    for (n = 0; n < w->ccount; n++, c++) {
        int u;
        if (c < 2 || c - 2 >= w->ccount) c = 2;
        if (!((c - 2) & 7) && c - 2 + 8 <= w->ccount) {     /* a whole byte in use: skip it */
            if (bm_at(w, c, &b)) return FAIL;
            if (w->bsec[b >> 3] == 0xFF) { n += 7; c += 7; continue; }
        }
        u = bm_get(w, c);
        if (u < 0) return FAIL;
        if (!u && !sg_get(w, c)) { *out = c; w->cur = c + 1; return 0; }
    }
    return FAIL;                                               /* the stick is full */
}

/* ---------------- the player's view: overlay, FAT overrides, new homes ---------------- */

static uint32_t os_lb(const x2w_t *w, uint32_t lba) {
    uint32_t lo = 0, hi = w->nos;
    while (lo < hi) { uint32_t m = (lo + hi) >> 1; if (w->os[m].lba < lba) lo = m + 1; else hi = m; }
    return lo;
}
static int ovl_put(x2w_t *w, uint32_t lba, const uint8_t *src) {
    uint32_t i = os_lb(w, lba), k;
    if (i < w->nos && w->os[i].lba == lba) { mcpy(w->os[i].d, src, SS); return 0; }
    if (!w->nof) {
        uint8_t *p;
        if (w->npool >= NPOOL || grow(w, (void **)&w->of, &w->cof, (w->npool + 1) * OPOOL, (uint32_t)sizeof(uint8_t *))) return FAIL;
        p = (uint8_t *)wal(w, OPOOL * SS);
        if (!p) return FAIL;
        w->pool[w->npool++] = p;
        for (k = 0; k < OPOOL; k++) w->of[w->nof++] = p + k * SS;
    }
    if (grow(w, (void **)&w->os, &w->cos, w->nos + 1, (uint32_t)sizeof(w_ovl))) return FAIL;
    for (k = w->nos; k > i; k--) w->os[k] = w->os[k - 1];
    w->os[i].lba = lba; w->os[i].d = w->of[--w->nof]; w->nos++;
    mcpy(w->os[i].d, src, SS);
    return 0;
}
static void ovl_drop(x2w_t *w, uint32_t lba) {
    uint32_t i = os_lb(w, lba), k;
    if (i >= w->nos || w->os[i].lba != lba) return;
    w->of[w->nof++] = w->os[i].d;
    for (k = i; k + 1 < w->nos; k++) w->os[k] = w->os[k + 1];
    w->nos--;
}

static uint32_t ov_lb(const x2w_t *w, uint32_t c) {
    uint32_t lo = 0, hi = w->nov;
    while (lo < hi) { uint32_t m = (lo + hi) >> 1; if (w->ov[m].vc < c) lo = m + 1; else hi = m; }
    return lo;
}
static uint32_t fat_view(const x2w_t *w, uint32_t c) {      /* the player's FAT entry for cluster c */
    uint32_t i = ov_lb(w, c);
    if (i < w->nov && w->ov[i].vc == c) return w->ov[i].val;
    return x2f_fat_synth(w->x, c);
}
static uint32_t fat_next(const x2w_t *w, uint32_t c) { return fat_view(w, c) & VMASK; }
static int ov_set(x2w_t *w, uint32_t c, uint32_t val) {
    uint32_t i = ov_lb(w, c), k;
    int have = i < w->nov && w->ov[i].vc == c;
    if (val == x2f_fat_synth(w->x, c)) {
        if (have) { for (k = i; k + 1 < w->nov; k++) w->ov[k] = w->ov[k + 1]; w->nov--; }
        return 0;
    }
    if (have) { w->ov[i].val = val; return 0; }
    if (grow(w, (void **)&w->ov, &w->cov, w->nov + 1, (uint32_t)sizeof(w_fov))) return FAIL;
    for (k = w->nov; k > i; k--) w->ov[k] = w->ov[k - 1];
    w->ov[i].vc = c; w->ov[i].val = val; w->nov++;
    return 0;
}

static uint32_t bk_lb(const x2w_t *w, uint32_t vc) {
    uint32_t lo = 0, hi = w->nbk;
    while (lo < hi) { uint32_t m = (lo + hi) >> 1; if (w->bk[m].vc < vc) lo = m + 1; else hi = m; }
    return lo;
}
static w_bk *bk_get(const x2w_t *w, uint32_t vc) {
    uint32_t i = bk_lb(w, vc);
    return (i < w->nbk && w->bk[i].vc == vc) ? &w->bk[i] : 0;
}
static w_bk *bk_add(x2w_t *w, uint32_t vc) {             /* the entry for vc, made (empty) if there is none */
    uint32_t i = bk_lb(w, vc), k;
    if (i < w->nbk && w->bk[i].vc == vc) return &w->bk[i];
    if (grow(w, (void **)&w->bk, &w->cbk, w->nbk + 1, (uint32_t)sizeof(w_bk))) return 0;
    for (k = w->nbk; k > i; k--) w->bk[k] = w->bk[k - 1];
    mset(&w->bk[i], 0, (uint32_t)sizeof(w_bk));
    w->bk[i].vc = vc; w->nbk++;
    return &w->bk[i];
}
static void bk_del(x2w_t *w, uint32_t vc) {
    uint32_t i = bk_lb(w, vc), k;
    if (i >= w->nbk || w->bk[i].vc != vc) return;
    if (w->bk[i].sc) sg_release(w, w->bk[i].sc);
    for (k = i; k + 1 < w->nbk; k++) w->bk[k] = w->bk[k + 1];
    w->nbk--;
}

/* which folder a virtual cluster belongs to (folder id), or 0 for file data */
static uint32_t dir_of(x2w_t *w, uint32_t vc) {
    const w_bk *b = bk_get(w, vc);
    x2f_where_t wh;
    int k;
    if (b) return b->fid;
    k = x2f_where(w->x, vc, &wh);
    if (k == X2F_W_ERR) w->xerr = 1;                       /* a folder's cluster, but x2f could not list the folder */
    return k == X2F_W_DIR ? wh.idx + 1 : 0;
}
static int fid_xd(x2w_t *w, uint32_t fid, w_xd *d) {
    if (fid & NEWDIR) {
        uint32_t i = fid & ~NEWDIR;
        if (i >= w->nnd) return FAIL;
        if (!w->nd[i].first) return 1;                      /* the player deleted it */
        d->first = w->nd[i].first; d->len = w->nd[i].len; d->nofat = w->nd[i].nofat; d->root = 0;
        return 0;
    }
    return x2f_dir_info(w->x, fid - 1, &d->first, &d->len, &d->nofat, &d->root) ? -1 : 0;
}

int x2w_read(x2w_t *w, uint32_t lba, uint32_t n, void *vbuf) {
    uint8_t *buf = (uint8_t *)vbuf;
    uint32_t i, L, end = lba + n;
    int r = x2f_read(w->x, lba, n, buf);
    if (r) return r;
    if (w->nov && lba < w->Sd && end > 32) {                 /* FAT sectors: the player's entries */
        for (L = lba < 32 ? 32 : lba; L < end && L < w->Sd; L++) {
            uint32_t idx = L - 32, c0;
            if (idx >= w->F) idx -= w->F;
            c0 = idx << 7;
            for (i = ov_lb(w, c0); i < w->nov && w->ov[i].vc < c0 + 128; i++)
                put32(buf + (L - lba) * SS + ((w->ov[i].vc - c0) << 2), w->ov[i].val);
        }
    }
    if (w->nbk && end > w->Sd) {                             /* clusters with a new home */
        uint32_t L0 = lba > w->Sd ? lba : w->Sd, v1 = vc_of(w, end - 1);
        for (i = bk_lb(w, vc_of(w, L0)); i < w->nbk && w->bk[i].vc <= v1; i++) {
            const w_bk *b = &w->bk[i];
            uint32_t f = vlba(w, b->vc), s;
            for (s = 0; s < w->vspc; s++) {
                uint8_t *dst;
                if (f + s < lba || f + s >= end) continue;
                dst = buf + (f + s - lba) * SS;
                if (b->rsec && ((b->mask >> s) & 1)) { if (vrd(w, b->rsec + s, 1, dst)) return X2F_ERR_IO; }
                else mset(dst, 0, SS);
            }
        }
    }
    for (i = w->nos ? os_lb(w, lba) : 0; i < w->nos && w->os[i].lba < end; i++)
        mcpy(buf + (w->os[i].lba - lba) * SS, w->os[i].d, SS);
    return X2F_OK;
}

/* ---------------- exFAT folders: entry sets ---------------- */

static void it_open(const w_xd *d, w_it *it) { it->cl = d->first; it->off = 0; it->pos = 0; it->hops = 0; it->end = d->first < 2; }
/* the next 32-byte slot of folder d: 1 (its sector and offset), 0 at the end of the folder's allocation, <0 error */
static int it_next(x2w_t *w, const w_xd *d, w_it *it, uint32_t *lba, uint32_t *off) {
    if (it->end) return 0;
    if (!d->root && d->len && it->pos >= d->len) { it->end = 1; return 0; }
    if (it->off >= (1u << (9 + w->rsh))) {
        uint32_t nx = 0;
        if (d->nofat) nx = it->cl + 1;
        else {
            if (xfat_get(w, it->cl, &nx)) return FAIL;
            if (nx >= 0xFFFFFFF8u) { it->end = 1; return 0; }
        }
        if (nx < 2 || nx - 2 >= w->ccount || ++it->hops > w->ccount) return FAIL;
        it->cl = nx; it->off = 0;
    }
    *lba = rbase(w, it->cl) + (it->off >> 9); *off = it->off & 511u;
    it->off += 32; it->pos += 32;
    return 1;
}
static const uint8_t *ent_at(x2w_t *w, uint32_t lba, uint32_t off) {
    if (w->isec_lba != lba) {
        if (vrd(w, lba, 1, w->isec)) { w->isec_lba = NONE; return 0; }
        w->isec_lba = lba;
    }
    return w->isec + off;
}
static uint16_t set_sum(uint16_t s, const uint8_t *b, int first) {
    int i;
    for (i = 0; i < 32; i++) {
        if (first && (i == 2 || i == 3)) continue;
        s = (uint16_t)((((s & 1) ? 0x8000u : 0u) | (s >> 1)) + b[i]);
    }
    return s;
}
static uint16_t name_hash(const uint16_t *nm, uint32_t n) {   /* over the up-cased name (ASCII: the names we create) */
    uint16_t h = 0;
    uint32_t i;
    for (i = 0; i < n; i++) {
        uint16_t c = fold(nm[i]);
        h = (uint16_t)(((h & 1) ? 0x8000u : 0u) + (h >> 1) + (c & 0xFF));
        h = (uint16_t)(((h & 1) ? 0x8000u : 0u) + (h >> 1) + (c >> 8));
    }
    return h;
}
static int set_name_is(const w_set *s, const uint16_t *nm, uint32_t n) {
    uint32_t k = 0, i, j;
    if (s->e[35] != n) return 0;
    for (i = 2; i < s->n && k < n; i++) {
        const uint8_t *e = s->e + 32 * i;
        if (e[0] != 0xC1) return 0;
        for (j = 0; j < 15 && k < n; j++, k++) if (fold(le16(e + 2 + 2 * j)) != fold(nm[k])) return 0;
    }
    return k == n;
}
/* the free-run search: slot (lba, off) is unused (endm: at or past the end-of-folder mark). A set of up to 16 entries stays inside
 * one sector so it reaches the stick in one write: a run that would cross into the next sector starts again there, and the slots it
 * leaves behind past the end mark become fillers (unused entries written before the set, so the folder reads on to it). */
static void run_reset(x2w_t *w) { w->fr_n = 0; w->fl_n = 0; w->fr_end = 0; }
static void run_add(x2w_t *w, uint32_t lba, uint32_t off, int endm, uint32_t need) {
    if (w->fr_n >= need) return;
    if (need <= 16 && w->fr_n && lba != w->fr_lba[0]) {
        if (w->fr_end) { w->fl_lba = w->fr_lba[w->fr_e0]; w->fl_off = w->fr_off[w->fr_e0]; w->fl_n = (uint16_t)(w->fr_n - w->fr_e0); }
        w->fr_n = 0; w->fr_end = 0;
    }
    if (endm && !w->fr_end) { w->fr_end = 1; w->fr_e0 = (uint8_t)w->fr_n; }
    w->fr_lba[w->fr_n] = lba; w->fr_off[w->fr_n] = (uint16_t)off; w->fr_n++;
}
/* folder d: the entry set named nm[0..n) (byfirst != 0: the folder whose first cluster is byfirst). 1 = found (w->set holds it
 * and where each entry is), 0 = not there, <0 = error. Also w->fr_n: the first run of `need` unused slots (w->fr_lba/fr_off), or
 * fewer if there is none. */
static int xd_find(x2w_t *w, const w_xd *d, const uint16_t *nm, uint32_t n, uint32_t need, uint32_t byfirst) {
    w_set *s = &w->set;
    w_it it;
    uint32_t lba, off, i, cnt;
    int r, endmark = 0;
    uint16_t sum;
    it_open(d, &it);
    run_reset(w);
    for (;;) {
        const uint8_t *e;
        r = it_next(w, d, &it, &lba, &off);
        if (r <= 0) return r;
        if (!(e = ent_at(w, lba, off))) return FAIL;
        if (endmark || !(e[0] & 0x80)) {                     /* unused (0x00: the end, nothing after it is in use) */
            if (!e[0]) endmark = 1;
            run_add(w, lba, off, endmark, need);
            if (endmark && w->fr_n >= need) return 0;
            continue;
        }
        if (w->fr_n < need) run_reset(w);
        if (e[0] != 0x85 || e[1] < 2 || e[1] > 18) continue;
        cnt = e[1];
        mcpy(s->e, e, 32); s->lba[0] = lba; s->off[0] = (uint16_t)off; s->n = 1; s->fl_n = 0;
        for (i = 1; i <= cnt; i++) {
            r = it_next(w, d, &it, &lba, &off);
            if (r < 0) return FAIL;
            if (!r || !(e = ent_at(w, lba, off))) break;
            if (!(e[0] & 0x80)) break;
            mcpy(s->e + 32 * i, e, 32); s->lba[i] = lba; s->off[i] = (uint16_t)off; s->n++;
        }
        if (s->n != cnt + 1 || s->e[32] != 0xC0) continue;
        for (sum = 0, i = 0; i < s->n; i++) sum = set_sum(sum, s->e + 32 * i, i == 0);
        if (sum != le16(s->e + 2)) continue;
        if (byfirst ? le32(s->e + 52) == byfirst && (s->e[4] & 0x10) : set_name_is(s, nm, n)) return 1;
    }
}
/* a free run of `need` slots in folder d (the same rules as xd_find's; w->set untouched): 1 found (w->fr_*, w->fl_*), 0 none */
static int xd_room(x2w_t *w, const w_xd *d, uint32_t need) {
    w_it it;
    uint32_t lba, off;
    int r, endmark = 0;
    it_open(d, &it);
    run_reset(w);
    for (;;) {
        const uint8_t *e;
        r = it_next(w, d, &it, &lba, &off);
        if (r <= 0) return r;
        if (!(e = ent_at(w, lba, off))) return FAIL;
        if (endmark || !(e[0] & 0x80)) {
            if (!e[0]) endmark = 1;
            run_add(w, lba, off, endmark, need);
            if (w->fr_n >= need) return 1;
        } else if (w->fr_n < need) run_reset(w);
    }
}
static int set_write(x2w_t *w) {                          /* w->set back to the stick, checksum first */
    w_set *s = &w->set;
    uint32_t i, j;
    uint16_t sum = 0;
    for (i = 0; i < s->n; i++) sum = set_sum(sum, s->e + 32 * i, i == 0);
    put16(s->e + 2, sum);
    if (dirty(w)) return FAIL;
    if (s->fl_n) {                                         /* end-of-folder slots before a new set: unused entries first */
        if (vrd(w, s->fl_lba, 1, w->s_rmw)) return FAIL;
        for (i = 0; i < s->fl_n; i++) w->s_rmw[s->fl_off + 32 * i] = 0x05;
        if (vwr(w, s->fl_lba, 1, w->s_rmw)) return FAIL;
        s->fl_n = 0;
    }
    for (i = 0; i < s->n; i = j) {
        if (vrd(w, s->lba[i], 1, w->s_rmw)) return FAIL;
        for (j = i; j < s->n && s->lba[j] == s->lba[i]; j++) mcpy(w->s_rmw + s->off[j], s->e + 32 * j, 32);
        if (vwr(w, s->lba[i], 1, w->s_rmw)) return FAIL;
    }
    return 0;
}
/* w->set, an existing set with a changed Stream Extension (size, clusters), back to the stick. When its File entry and Stream
 * Extension lie in different sectors (the File entry is the last of its sector A, the rest at the start of the next one, B), two
 * writes would make the change and a pull between them would leave a set whose checksum matches neither half: every reader
 * skips it, and the file is gone. Such a set moves into one sector, and where it can, into A or B, so that ONE write switches
 * from the old set to the new one:
 *   into B: the new set at B[j..], j >= 1 (over the old secondary entries, now unused, and free slots). The old File entry in A
 *           is left with an unused entry after it: every reader skips it (the player's after one entry; fsck calls it an
 *           incomplete set and its repair removes it). Then A: the old File entry unused.
 *   into A: the new set in A (over the old File entry, or before it, that one now unused). The old secondary entries at the
 *           start of B have no File entry: every reader skips them (fsck's repair removes them). Then B: those entries unused.
 * Between the two writes the file is listed once, with all of its data. Neither sector has room: the new set goes to a free
 * run elsewhere in the folder d (fid), then the old set's entries are marked unused; a pull right after the first write leaves
 * the file listed twice (on the same clusters) until a computer repairs the stick. No room at all: in place, as before. */
static uint32_t spot_in(const uint8_t *q, uint32_t X, uint32_t j0, uint32_t n, const uint32_t *olba, const uint16_t *ooff,
                        uint32_t i0, uint32_t i1) {   /* slots j..j+n-1 of sector X (content q), j >= j0, each unused or one of
                                                       * old entries [i0, i1): the first j, or 16 */
    uint32_t j, k, i;
    for (j = j0; j + n <= 16; j++) {
        for (k = j; k < j + n; k++) {
            if (!(q[32 * k] & 0x80)) continue;
            for (i = i0; i < i1 && !(olba[i] == X && ooff[i] == 32 * k); i++) {}
            if (i == i1) break;
        }
        if (k == j + n) return j;
    }
    return 16;
}
static int set_move(x2w_t *w, uint32_t fid, const w_xd *d) {
    w_set *s = &w->set;
    uint32_t olba[19], i, j = 16, n = s->n, X = 0, Y = 0;
    uint16_t ooff[19], sum = 0;
    uint8_t *q = w->s_rmw;
    int r;
    if (n > 16 || s->lba[0] == s->lba[1]) return set_write(w);
    for (i = 0; i < n; i++) { olba[i] = s->lba[i]; ooff[i] = s->off[i]; }
    for (i = 2; i < n && olba[i] == olba[1]; i++) {}
    if (!(fid & NEWDIR) && x2f_dir_pin(w->x, fid - 1)) return FAIL;     /* the folder's order on the stick may change */
    if (dirty(w)) return FAIL;                                           /* (dirty() uses s_rmw: before it holds a sector) */
    if (i == n && ooff[0] == 32 * 15) {                      /* the usual shape: File entry last in A, the rest at the start of B */
        if (vrd(w, olba[1], 1, q)) return FAIL;
        if ((j = spot_in(q, olba[1], 1, n, olba, ooff, 1, n)) < 16) { X = olba[1]; Y = olba[0]; }
        else {
            if (vrd(w, olba[0], 1, q)) return FAIL;
            if ((j = spot_in(q, olba[0], 0, n, olba, ooff, 0, 1)) < 16) { X = olba[0]; Y = olba[1]; }
        }
    }
    if (X) {
        for (i = 0; i < n; i++) sum = set_sum(sum, s->e + 32 * i, i == 0);
        put16(s->e + 2, sum);
        for (i = 0; i < n; i++) if (olba[i] == X) q[ooff[i]] &= 0x7F;
        for (i = 0; i < n; i++) { s->lba[i] = X; s->off[i] = (uint16_t)(32 * (j + i)); mcpy(q + 32 * (j + i), s->e + 32 * i, 32); }
        if (vwr(w, X, 1, q)) return FAIL;                    /* the switch */
        if (vrd(w, Y, 1, q)) return FAIL;
        for (i = 0; i < n; i++) if (olba[i] == Y) q[ooff[i]] &= 0x7F;
        if (vwr(w, Y, 1, q)) return FAIL;
        w->st.moved++;
        return 0;
    }
    if ((r = xd_room(w, d, n)) < 0) return FAIL;
    if (!r) return set_write(w);
    for (i = 0; i < n; i++) { s->lba[i] = w->fr_lba[i]; s->off[i] = w->fr_off[i]; }
    s->fl_lba = w->fl_lba; s->fl_off = w->fl_off; s->fl_n = w->fl_n;
    if (set_write(w)) return FAIL;
    for (i = 0; i < n; i = j) {
        if (vrd(w, olba[i], 1, q)) return FAIL;
        for (j = i; j < n && olba[j] == olba[i]; j++) q[ooff[j]] &= 0x7F;
        if (vwr(w, olba[i], 1, q)) return FAIL;
    }
    w->st.moved++;
    return 0;
}
/* attributes and dates from the player's short entry e into the File entry fe */
static void set_times(uint8_t *fe, const uint8_t *e, int fresh) {
    uint32_t ct = le16(e + 16) << 16 | le16(e + 14), mt = le16(e + 24) << 16 | le16(e + 22), ad = le16(e + 18);
    fe[4] = (uint8_t)((fe[4] & 0x10) | (e[11] & 0x27));
    if (fresh || ct != le32(fe + 8) || e[13] != fe[20]) { put32(fe + 8, ct); fe[20] = e[13] <= 199 ? e[13] : 0; fe[22] = 0; }
    if (fresh || mt != le32(fe + 12)) { put32(fe + 12, mt); fe[21] = 0; fe[23] = 0; }
    if (fresh || ad != le16(fe + 18)) { put32(fe + 16, ad << 16); fe[24] = 0; }
}
static void set_stream(uint8_t *st, uint32_t first, int nofat, uint32_t size) {
    st[1] = (uint8_t)(1u | (first && nofat ? 2u : 0u));    /* AllocationPossible, NoFatChain */
    put32(st + 8, size); put32(st + 12, 0);                 /* ValidDataLength */
    put32(st + 20, first);
    put32(st + 24, size); put32(st + 28, 0);                /* DataLength */
}
/* folder fid (d) has no room for the entries to add: one more cluster on the stick, zeroed and linked, and the folder's new
 * length in its parent's entry set. The parent's set is found first (nothing changes if it is not there); then bitmap, zeros,
 * FAT, the parent's set. */
static int xd_grow(x2w_t *w, uint32_t fid, w_xd *d) {
    uint32_t cs = 1u << (9 + w->rsh), n = 0, last = d->first, R, i, pfid = 0;
    w_xd pd;
    if (d->first < 2) return FAIL;
    if (d->root) {
        uint32_t nx;
        for (;;) {
            if (++n > w->ccount || xfat_get(w, last, &nx)) return FAIL;
            if (nx >= 0xFFFFFFF8u) break;
            if (nx < 2 || nx - 2 >= w->ccount) return FAIL;
            last = nx;
        }
    } else {
        if (!d->len || (d->len & (cs - 1))) return FAIL;
        n = d->len >> (9 + w->rsh);
        for (i = 1; i < n; i++) if (!(last = xnext(w, last, d->nofat))) return FAIL;
        if (fid & NEWDIR) pfid = w->nd[fid & ~NEWDIR].pfid;
        else { uint32_t p = x2f_dir_parent(w->x, fid - 1); if (p == NONE) return FAIL; pfid = p + 1; }
        if (!(pfid & NEWDIR) && x2f_dir_hold(w->x, pfid - 1)) return FAIL;   /* its entry for this folder changes */
        if (fid_xd(w, pfid, &pd) || xd_find(w, &pd, 0, 0, 0, d->first) != 1) return FAIL;
    }
    if (find_free(w, last + 1, &R) || bm_put(w, R, 1)) return FAIL;
    mset(w->s_cp, 0, SS);
    for (i = 0; i < (1u << w->rsh); i++) if (vwr(w, rbase(w, R) + i, 1, w->s_cp)) return FAIL;
    if (!d->root && d->nofat && R != last + 1) {             /* contiguous until now: the whole chain goes into the FAT */
        for (i = 0; i + 1 < n; i++) if (xfat_set(w, d->first + i, d->first + i + 1)) return FAIL;
        d->nofat = 0;
    }
    if ((d->root || !d->nofat) && (xfat_set(w, last, R) || xfat_set(w, R, XEOC))) return FAIL;
    if (fat_flush(w)) return FAIL;
    if (!d->root) {
        uint8_t *st = w->set.e + 32;
        d->len += cs;
        put32(st + 8, d->len); put32(st + 24, d->len);      /* ValidDataLength, DataLength (folders stay far below 4 GB) */
        st[1] = (uint8_t)((st[1] & ~2u) | (d->nofat ? 2u : 0u));
        if (set_move(w, pfid, &pd)) return FAIL;
        if (fid & NEWDIR) { w->nd[fid & ~NEWDIR].len = d->len; w->nd[fid & ~NEWDIR].nofat = d->nofat; }
        else x2f_dir_setx(w->x, fid - 1, d->len, d->nofat);
    }
    return 0;
}

/* a new set in the free run xd_find found: File, Stream Extension, File Name entries */
static void set_new(x2w_t *w, const uint8_t *e, uint32_t n, int isdir) {
    w_set *s = &w->set;
    uint32_t need = 2 + name_ents(n), i, j, k = 0;
    mset(s->e, 0, 32 * need);
    s->n = need;
    for (i = 0; i < need; i++) { s->lba[i] = w->fr_lba[i]; s->off[i] = w->fr_off[i]; }
    s->fl_lba = w->fl_lba; s->fl_off = w->fl_off; s->fl_n = w->fl_n;
    s->e[0] = 0x85; s->e[1] = (uint8_t)(need - 1);
    s->e[4] = isdir ? 0x10 : 0;
    set_times(s->e, e, 1);
    s->e[32] = 0xC0; s->e[35] = (uint8_t)n; put16(s->e + 36, name_hash(w->nm, n));
    for (i = 2; i < need; i++) {
        uint8_t *q = s->e + 32 * i;
        q[0] = 0xC1;
        for (j = 0; j < 15 && k < n; j++, k++) put16(q + 2 + 2 * j, w->nm[k]);
    }
}

/* ---------------- FAT32 directory entries (the player's side) ---------------- */

static int live(const uint8_t *e) {      /* a short entry for a file or folder (not free, deleted, long name, label, dot) */
    if (!e[0] || e[0] == 0xE5 || e[11] == 0x0F || (e[11] & 0x08)) return 0;
    if (e[0] == '.' && (e[1] == ' ' || (e[1] == '.' && e[2] == ' '))) return 0;
    return 1;
}
static uint8_t lfn_sum(const uint8_t *s) {
    uint8_t sum = 0;
    int i;
    for (i = 0; i < 11; i++) sum = (uint8_t)((((sum & 1) ? 0x80 : 0) + (sum >> 1)) + s[i]);
    return sum;
}
static const uint8_t LPOS[13] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
/* slot idx of a folder sector (negative: in the sectors before it; pv = [two before][one before], npv of them there) */
static const uint8_t *slot_at(const uint8_t *sec, const uint8_t *pv, uint32_t npv, int idx) {
    if (idx >= 0) return sec + 32 * idx;
    if (idx >= -16) return npv >= 1 ? pv + SS + 32 * (16 + idx) : 0;
    if (idx >= -32) return npv >= 2 ? pv + 32 * (32 + idx) : 0;
    return 0;
}
/* the name of the short entry at slot k of sector sec: its long name when a whole long-name chain precedes it (deleted chains
 * too, by their checksum: a delete marks them; a chain of 20 entries fits in the two sectors before), else the 8.3 name.
 * Units, 0 = none */
static uint32_t entry_name(const uint8_t *sec, const uint8_t *pv, uint32_t npv, uint32_t k, uint16_t *nm) {
    const uint8_t *e = sec + 32 * k;
    uint8_t sum = lfn_sum(e);
    uint32_t n = 0, ord = 1, j;
    int idx = (int)k - 1, done = 0, del = 0, bad = 0;
    int b, x, i;
    while (ord <= 20 && !done && !bad) {
        const uint8_t *l = slot_at(sec, pv, npv, idx);
        if (!l || l[11] != 0x0F || l[13] != sum || !l[0]) { done = del; break; }
        if (l[0] == 0xE5) del = 1;
        else if ((uint32_t)(l[0] & 0x1F) != ord) break;
        for (j = 0; j < 13; j++) {
            uint32_t c = le16(l + LPOS[j]);
            if (!c) { done = 1; break; }
            if (n == 255) { bad = 1; break; }
            nm[n++] = (uint16_t)c;
        }
        if (l[0] != 0xE5 && (l[0] & 0x40)) done = 1;
        ord++; idx--;
    }
    if (done && !bad && n) return n;
    n = 0;
    for (b = 7; b >= 0 && e[b] == ' '; b--) {}
    for (x = 10; x >= 8 && e[x] == ' '; x--) {}
    for (i = 0; i <= b; i++) {
        uint32_t c = (i == 0 && e[0] == 0x05) ? 0xE5 : e[i];
        if ((e[12] & 0x08) && c >= 'A' && c <= 'Z') c += 32;
        nm[n++] = (uint16_t)c;
    }
    if (x >= 8) {
        nm[n++] = '.';
        for (i = 8; i <= x; i++) { uint32_t c = e[i]; if ((e[12] & 0x10) && c >= 'A' && c <= 'Z') c += 32; nm[n++] = (uint16_t)c; }
    }
    return n;
}
static int name_ok(const uint16_t *nm, uint32_t n) {     /* a name we can create: printable ASCII, legal in exFAT */
    uint32_t i;
    if (!n || (n == 1 && nm[0] == '.') || (n == 2 && nm[0] == '.' && nm[1] == '.')) return 0;
    for (i = 0; i < n; i++) {
        uint16_t c = nm[i];
        if (c < 0x20 || c > 0x7E || c == '"' || c == '*' || c == '/' || c == ':' || c == '<' || c == '>' || c == '?' ||
            c == '\\' || c == '|') return 0;
    }
    return 1;
}
/* is a live entry named nm in this sector? */
static int name_in(x2w_t *w, const uint8_t *sec, const uint8_t *pv, uint32_t npv, const uint16_t *nm, uint32_t n) {
    uint32_t k, m, i;
    for (k = 0; k < 16; k++) {
        if (!live(sec + 32 * k)) continue;
        m = entry_name(sec, pv, npv, k, w->nm2);
        if (m != n) continue;
        for (i = 0; i < n && fold(w->nm2[i]) == fold(nm[i]); i++) {}
        if (i == n) return 1;
    }
    return 0;
}
/* the folder's sector before lba (NONE: lba starts the folder) */
static uint32_t prev_lba(const x2w_t *w, uint32_t lba) {
    uint32_t vc = vc_of(w, lba), p = 0, i;
    x2f_where_t wh;
    if ((lba - w->Sd) & (w->vspc - 1)) return lba - 1;
    if (x2f_where(w->x, vc, &wh) == X2F_W_DIR && vc > wh.start) p = vc - 1;
    else for (i = 0; i < w->nov; i++) if (w->ov[i].vc >= 2 && (w->ov[i].val & VMASK) == vc) { p = w->ov[i].vc; break; }
    return p ? vlba(w, p) + w->vspc - 1 : NONE;
}
/* the two sectors before lba in its folder, as the player sees them: pv = [two before][one before]; returns how many there are */
static uint32_t dir_prev(x2w_t *w, uint32_t lba, uint8_t *pv) {
    uint32_t a = prev_lba(w, lba), b;
    if (a == NONE || x2w_read(w, a, 1, pv + SS)) return 0;
    b = prev_lba(w, a);
    if (b == NONE || x2w_read(w, b, 1, pv)) return 1;
    return 2;
}

/* ---------------- waiting entries ---------------- */

static void pend_add(x2w_t *w, uint32_t lba, uint32_t slot) {
    uint32_t i;
    for (i = 0; i < w->npd; i++) if (w->pd[i].lba == lba && (w->pd[i].slot == slot || w->pd[i].slot == WHOLE)) return;
    if (w->npd == NPEND) { for (i = 1; i < NPEND; i++) w->pd[i - 1] = w->pd[i]; w->npd--; w->st.dropped++; }   /* (not seen) */
    w->pd[w->npd].lba = lba; w->pd[w->npd].slot = slot; w->npd++;
    w->st.deferred++;
}

/* a folder's sector the player wrote before the folder was known (its first cluster, or one it was linked to later): its entries
 * wait for their turn - if it has any */
static void pend_whole(x2w_t *w, const w_bk *b) {
    uint32_t s, k;
    if (!b->rsec) return;
    for (s = 0; s < w->vspc; s++) {
        if (!((b->mask >> s) & 1) || vrd(w, b->rsec + s, 1, w->s_cp)) continue;
        for (k = 0; k < 16 && !live(w->s_cp + 32 * k); k++) {}
        if (k < 16) pend_add(w, vlba(w, b->vc) + s, WHOLE);
    }
}

/* ---------------- placing a file's clusters ---------------- */

/* cluster j of a file starts at the player's virtual cluster v (left = virtual clusters from there to the end of the file): is
 * it laid out in one staging cluster already, slot by slot, with nothing else in it? Then that cluster becomes the file's. */
static int adopt(x2w_t *w, uint32_t v, uint32_t left, uint32_t *R) {
    w_bk *b = bk_get(w, v);
    w_stg *s;
    uint32_t i, cnt = left < (1u << w->d) ? left : (1u << w->d), rc;
    if (!b || !b->sc) return FAIL;
    rc = b->sc;
    if (b->rsec != rbase(w, rc) || !(s = sg_get(w, rc)) || s->live != cnt) return FAIL;
    for (i = 1; i < cnt; i++) {
        v = fat_next(w, v);
        b = bk_get(w, v);
        if (!b || b->sc != rc || b->rsec != rbase(w, rc) + (i << w->vsh)) return FAIL;
    }
    sg_drop(w, rc);
    *R = rc;
    return 0;
}

/* lay out the file's nv virtual clusters (the player's chain from fc) in exFAT clusters: the first mold are the file's own (from
 * ofirst), the rest are adopted from staging or taken from the free pool (bitmap set). Data moves where it is not in place yet,
 * and every virtual cluster gets its final home. The new part of a FAT chain is linked (cached; truncation's end mark comes after
 * the entry set, in release). Out: first cluster, contiguous; w->tail = the first old cluster to give back, w->lastold. */
static int place(x2w_t *w, uint32_t fc, uint32_t nv, uint32_t size, uint32_t ofirst, int onofat, uint32_t mold, uint32_t mnew,
                 uint32_t *pfirst, int *pnofat) {
    uint32_t j, k = 0, v = fc, R = 0, prevR = 0, nsec = (size + 511) >> 9, dm = (1u << w->d) - 1;
    uint32_t nnew = mnew > mold ? mnew - mold : 0, full = w->vspc >= 32 ? 0xFFFFFFFFu : (1u << w->vspc) - 1;
    int contig = 1, nofat;
    if (grow(w, (void **)&w->rl, &w->crl, nnew + 1, 4)) return FAIL;
    w->lastold = 0; w->tail = 0;
    for (j = 0; j < mnew; j++) {
        if (j < mold) { R = j ? xnext(w, R, onofat) : ofirst; w->lastold = R; }
        else {
            if (adopt(w, v, nv - k, &R) && find_free(w, prevR + 1, &R)) return FAIL;
            if (bm_put(w, R, 1)) return FAIL;
            w->rl[j - mold] = R;
            w->st.allocated++;
        }
        if (R < 2) return FAIL;                                /* a broken chain on the stick */
        if (j && R != prevR + 1) contig = 0;
        prevR = R;
        for (; k < nv && (k >> w->d) == j; k++) {
            uint32_t dest = rbase(w, R) + ((k & dm) << w->vsh), src = 0, mask = 0, ns = nsec - (k << w->vsh), s;
            w_bk *b = bk_get(w, v);
            if (ns > w->vspc) ns = w->vspc;
            if (b) { src = b->rsec; mask = b->rsec ? b->mask : 0; }
            else if (x2f_data_map(w->x, vlba(w, v), w->vspc, &src)) mask = full;
            for (s = 0; s < ns; s++) {
                int has = (int)((mask >> s) & 1);
                if (has && src == dest) continue;
                if (has) { if (vrd(w, src + s, 1, w->s_cp)) return FAIL; }
                else mset(w->s_cp, 0, SS);
                if (vwr(w, dest + s, 1, w->s_cp)) return FAIL;
                w->st.copies++;
            }
            if (b || src != dest) {
                if (!(b = bk_add(w, v))) return FAIL;
                if (b->sc && b->sc != R) sg_release(w, b->sc);
                b->sc = 0; b->rsec = dest; b->mask = full;
            }
            if (k + 1 < nv) v = fat_next(w, v);
        }
    }
    if (mold > mnew) w->tail = mnew ? xnext(w, w->lastold, onofat) : ofirst;
    nofat = mnew && contig && (!mold || onofat);
    if (mnew && !nofat) {
        if (mold && onofat) {                                /* contiguous until now: the whole chain goes into the FAT */
            for (j = 0; j < mnew; j++) {
                uint32_t a = j < mold ? ofirst + j : w->rl[j - mold];
                uint32_t b = j + 1 >= mnew ? XEOC : (j + 1 < mold ? ofirst + j + 1 : w->rl[j + 1 - mold]);
                if (xfat_set(w, a, b)) return FAIL;
            }
        } else if (nnew) {                                   /* the new clusters, joined to the old chain's end */
            if (mold && xfat_set(w, w->lastold, w->rl[0])) return FAIL;
            for (j = 0; j < nnew; j++) if (xfat_set(w, w->rl[j], j + 1 < nnew ? w->rl[j + 1] : XEOC)) return FAIL;
        }
    }
    *pfirst = mnew ? (mold ? ofirst : w->rl[0]) : 0;
    *pnofat = nofat;
    return 0;
}

/* after the entry set: the old clusters past mnew (from w->tail) go back to the free pool. Nothing the player writes may land
 * in them later: new homes there are dropped, and the listed file whose data this was is cut there - all of it when the player's
 * entry (first virtual cluster vfc) no longer starts where x2f placed the file (the player rewrote it elsewhere). */
static int release(x2w_t *w, uint32_t ofirst, uint32_t vfc, uint32_t onofat, uint32_t mold, uint32_t mnew) {
    uint32_t j, R, i, k, n = mold > mnew ? mold - mnew : 0;
    if (ofirst >= 2) {
        int at = x2f_file_rfirst(w->x, vfc) == ofirst;
        if (!at || n) x2f_cut_real(w->x, ofirst, vfc, n ? mnew << w->d : NONE);
    }
    if (!n) return 0;
    if (mnew && !onofat && xfat_set(w, w->lastold, XEOC)) return FAIL;
    if (grow(w, (void **)&w->rl, &w->crl, n, 4)) return FAIL;
    for (j = 0, R = w->tail; j < n; j++) {
        if (R < 2 || R - 2 >= w->ccount) return FAIL;
        if (bm_put(w, R, 0)) return FAIL;
        w->rl[j] = R;
        if (j + 1 < n) R = xnext(w, R, (int)onofat);
    }
    for (i = 0; i < w->nbk; ) {
        w_bk *b = &w->bk[i];
        uint32_t rc = b->rsec >= w->heap ? ((b->rsec - w->heap) >> w->rsh) + 2 : 0;
        for (k = 0; k < n && w->rl[k] != rc; k++) {}
        if (b->rsec && !b->sc && k < n) {
            if (b->fid) { b->rsec = 0; b->mask = 0; i++; }    /* a folder's cluster stays its folder's */
            else bk_del(w, b->vc);
        } else i++;
    }
    return fat_flush(w);
}

/* ---------------- making an entry true on the stick ---------------- */

static int file_sync(x2w_t *w, uint32_t fid, const w_xd *d, int found, const uint8_t *e, uint32_t n) {
    w_set *s = &w->set;
    uint32_t fc = fclus(e), size = le32(e + 28), i, v, first = 0;
    uint32_t nv = size ? ((size - 1) >> (9 + w->vsh)) + 1 : 0, mnew = size ? ((size - 1) >> (9 + w->rsh)) + 1 : 0;
    uint32_t ofirst = 0, olen, mold = 0;
    int onofat = 0, nofat = 0;
    uint8_t keep[64];
    for (i = 0, v = fc; i < nv; i++) {                       /* the player's chain must be all there */
        if (v < 2 || v >= w->fend) return 1;
        if (i + 1 < nv) v = fat_next(w, v);
    }
    if (found) {
        if (s->e[32] != 0xC0 || (s->e[4] & 0x10) || le32(s->e + 60)) return FAIL;   /* a folder, or 4 GB and over */
        ofirst = le32(s->e + 52); olen = le32(s->e + 56); onofat = (s->e[33] & 2) != 0;
        if (ofirst >= 2 && olen) mold = ((olen - 1) >> (9 + w->rsh)) + 1; else ofirst = 0;
        mcpy(keep, s->e, 64);
    } else if (!name_ok(w->nm, n) || w->fr_n < 2 + name_ents(n)) return FAIL;
    if (!(fid & NEWDIR) && (!found || !mold != !mnew) && x2f_dir_pin(w->x, fid - 1)) return FAIL;
    if (place(w, fc, nv, size, ofirst, onofat, mold, mnew, &first, &nofat) || fat_flush(w)) return FAIL;
    if (!found) { set_new(w, e, n, 0); w->st.created++; }
    else set_times(s->e, e, 0);
    set_stream(s->e + 32, first, nofat, size);
    if (!found ? set_write(w) : !same(keep + 32, s->e + 32, 32) ? set_move(w, fid, d) : !same(keep, s->e, 32) ? set_write(w) : 0)
        return FAIL;
    return release(w, ofirst, fc, (uint32_t)onofat, mold, mnew);
}

static int dir_update(x2w_t *w, const uint8_t *e) {
    w_set *s = &w->set;
    uint8_t keep[32];
    if (!(s->e[4] & 0x10)) return FAIL;                        /* a file on the stick */
    mcpy(keep, s->e, 32);
    set_times(s->e, e, 0);
    return same(keep, s->e, 32) ? 0 : set_write(w);
}

/* a new folder: one zeroed cluster on the stick; the player's clusters of it hold its listing (the player's own) */
static int dir_create(x2w_t *w, uint32_t fid, const uint8_t *e, uint32_t n) {
    uint32_t fc = fclus(e), R, i, nfid, v, guard;
    if (fc < 2 || fc >= w->fend) return 1;
    if (!name_ok(w->nm, n) || w->fr_n < 2 + name_ents(n)) return FAIL;
    if (!(fid & NEWDIR) && x2f_dir_pin(w->x, fid - 1)) return FAIL;
    if (grow(w, (void **)&w->nd, &w->cnd, w->nnd + 1, (uint32_t)sizeof(w_nd))) return FAIL;
    if (find_free(w, 0, &R) || bm_put(w, R, 1)) return FAIL;
    mset(w->s_cp, 0, SS);
    for (i = 0; i < (1u << w->rsh); i++) if (vwr(w, rbase(w, R) + i, 1, w->s_cp)) return FAIL;
    set_new(w, e, n, 1);
    set_stream(w->set.e + 32, R, 1, 1u << (9 + w->rsh));
    if (set_write(w)) return FAIL;
    nfid = NEWDIR | w->nnd;
    w->nd[w->nnd].first = R; w->nd[w->nnd].len = 1u << (9 + w->rsh); w->nd[w->nnd].vfirst = fc;
    w->nd[w->nnd].pfid = fid; w->nd[w->nnd].nofat = 1; w->nnd++;
    for (v = fc, guard = 0; v >= 2 && v < w->fend && guard < 4096; guard++) {
        w_bk *b = bk_add(w, v);
        if (!b) return FAIL;
        b->fid = nfid;
        pend_whole(w, b);                                    /* entries already in it */
        v = fat_next(w, v);
    }
    w->st.created++;
    return 0;
}

/* a new entry for a folder that exists (fc is its first cluster): a rename or a move, the old entry is deleted next. The stick
 * gets a second entry set for the same folder; the delete then removes only the old set (see del_entry). 0 = not such a folder */
static int dir_of_first(x2w_t *w, uint32_t fc) {
    uint32_t f2;
    x2f_where_t wh;
    if (fc < 2 || fc >= w->fend || !(f2 = dir_of(w, fc))) return 0;
    if (f2 & NEWDIR) {
        uint32_t i = f2 & ~NEWDIR;
        return i < w->nnd && w->nd[i].first && w->nd[i].vfirst == fc ? (int)1 : 0;
    }
    return x2f_where(w->x, fc, &wh) == X2F_W_DIR && wh.start == fc;
}
static int dir_alias(x2w_t *w, uint32_t fid, const uint8_t *e, uint32_t n) {
    w_xd d;
    if (fid_xd(w, dir_of(w, fclus(e)), &d) || d.root || d.first < 2 || w->nsh >= NSHARE) return FAIL;
    if (!name_ok(w->nm, n) || w->fr_n < 2 + name_ents(n)) return FAIL;
    if (!(fid & NEWDIR) && x2f_dir_pin(w->x, fid - 1)) return FAIL;
    set_new(w, e, n, 1);
    set_stream(w->set.e + 32, d.first, d.nofat, d.len);
    if (set_write(w)) return FAIL;
    w->sh[w->nsh++] = d.first;
    w->st.created++;
    return 0;
}

/* the player's entry at slot k of a sector (content sec, the one before it prev) of folder fid: 0 done, 1 wait, <0 failed */
static int sync_entry(x2w_t *w, uint32_t fid, const uint8_t *sec, const uint8_t *pv, uint32_t npv, uint32_t k) {
    const uint8_t *e = sec + 32 * k;
    uint32_t n = entry_name(sec, pv, npv, k, w->nm);
    w_xd d;
    int r;
    if (!n) return FAIL;
    if ((r = fid_xd(w, fid, &d)) != 0) return r > 0 ? 0 : -1;
    if (!(fid & NEWDIR) && x2f_dir_hold(w->x, fid - 1)) return FAIL;    /* before any of its entries changes on the stick */
    r = xd_find(w, &d, w->nm, n, 2 + name_ents(n), 0);
    if (r < 0) return FAIL;
    if (!r && w->fr_n < 2 + name_ents(n)) {                  /* no room on the stick: the folder grows */
        if (xd_grow(w, fid, &d)) return FAIL;
        r = xd_find(w, &d, w->nm, n, 2 + name_ents(n), 0);
        if (r < 0) return FAIL;
    }
    w->st.synced++;
    if (e[11] & 0x10) return r ? dir_update(w, e) : dir_of_first(w, fclus(e)) ? dir_alias(w, fid, e, n) : dir_create(w, fid, e, n);
    return file_sync(w, fid, &d, r, e, n);
}

/* the player removed the entry o (named w->nm[0..n)) from folder fid */
static int del_entry(x2w_t *w, uint32_t fid, const uint8_t *o, uint32_t n) {
    w_set *s = &w->set;
    w_xd d;
    x2f_where_t wh;
    uint32_t ofirst, olen, mold = 0, i, fc = fclus(o);
    int r, onofat;
    if ((r = fid_xd(w, fid, &d)) != 0) return r > 0 ? 0 : -1;
    r = xd_find(w, &d, w->nm, n, 0, 0);
    if (r <= 0) return r;
    if (s->e[32] != 0xC0 || le32(s->e + 60)) return FAIL;
    if (!(fid & NEWDIR) && x2f_dir_pin(w->x, fid - 1)) return FAIL;
    ofirst = le32(s->e + 52); olen = le32(s->e + 56); onofat = (s->e[33] & 2) != 0;
    if (ofirst >= 2 && olen) mold = ((olen - 1) >> (9 + w->rsh)) + 1;
    for (i = 0; i < w->nsh && w->sh[i] != ofirst; i++) {}
    if ((s->e[4] & 0x10) && i < w->nsh) {                    /* a renamed folder's old entry: the folder stays */
        w->sh[i] = w->sh[--w->nsh];
        for (i = 0; i < s->n; i++) s->e[32 * i] &= 0x7F;
        if (set_write(w)) return FAIL;
        w->st.deleted++;
        return 0;
    }
    if (s->e[4] & 0x10) {                                    /* a folder: its virtual clusters are no longer a folder's */
        uint32_t f2 = fc >= 2 && fc < w->fend ? dir_of(w, fc) : 0;
        if ((f2 & NEWDIR) && (f2 & ~NEWDIR) < w->nnd) w->nd[f2 & ~NEWDIR].first = 0;
        else if (f2 && x2f_where(w->x, fc, &wh) == X2F_W_DIR && wh.start == fc && x2f_cut(w->x, fc)) return FAIL;
    }
    for (i = 0; i < s->n; i++) s->e[32 * i] &= 0x7F;
    if (set_write(w)) return FAIL;
    w->tail = ofirst;
    if (mold && release(w, (s->e[4] & 0x10) ? 0 : ofirst, fc, (uint32_t)onofat, mold, 0)) return FAIL;
    w->st.deleted++;
    return 0;
}

static int retry(x2w_t *w, uint32_t lba, uint32_t slot) {   /* 0 done (or gone), 1 still waiting, <0 failed */
    uint32_t fid = dir_of(w, vc_of(w, lba)), k, k0 = slot, k1 = slot + 1, npv;
    int r, wait = 0;
    if (!fid) return 0;
    if (x2w_read(w, lba, 1, w->p_sec)) return FAIL;
    npv = dir_prev(w, lba, w->p_prev);
    if (slot == WHOLE) { k0 = 0; k1 = 16; }
    for (k = k0; k < k1; k++) {
        if (!live(w->p_sec + 32 * k)) continue;
        r = sync_entry(w, fid, w->p_sec, w->p_prev, npv, k);
        if (r < 0) return FAIL;
        if (r > 0) { pend_add(w, lba, k); wait = 1; }
    }
    return wait;
}
static int pend_run(x2w_t *w) {
    uint32_t round, i, n, done;
    int bad = 0;
    for (round = 0; round < 4 && w->npd; round++) {
        n = w->npd; done = 0;
        mcpy(w->pd2, w->pd, n * (uint32_t)sizeof(w_pend));
        w->npd = 0;
        for (i = 0; i < n; i++) {
            int r = retry(w, w->pd2[i].lba, w->pd2[i].slot);
            if (r < 0) bad = 1;
            if (r <= 0) done++;
        }
        if (!done) break;
    }
    return bad ? -1 : 0;
}

/* ---------------- the player's writes ---------------- */

static int data_write(x2w_t *w, uint32_t lba, const uint8_t *s) {
    uint32_t vc = vc_of(w, lba), so = (lba - w->Sd) & (w->vspc - 1), real, rc = 0, slot = 0;
    w_bk *b = bk_get(w, vc), *p;
    w_stg *g;
    if (b && b->rsec) { if (vwr(w, b->rsec + so, 1, s)) return FAIL; b->mask |= 1u << so; return 0; }
    if (!b && x2f_data_map(w->x, lba, 1, &real)) { w->st.inplace++; return vwr(w, real, 1, s); }
    if (zero(s, SS)) return 0;                               /* the view of such a sector is zeros already */
    x2f_claim(w->x, vc);
    /* stage it: next to the cluster before it when that one was staged last, else at the start of a fresh staging cluster */
    p = vc > 2 ? bk_get(w, vc - 1) : 0;
    if (p && p->sc && (g = sg_get(w, p->sc)) != 0) {
        uint32_t ps = (p->rsec - rbase(w, p->sc)) >> w->vsh;
        if (g->next == ps + 1 && ps + 1 < (1u << w->d)) { rc = p->sc; slot = ps + 1; }
    }
    if (!rc) {
        if (grow(w, (void **)&w->sg, &w->csg, w->nsg + 1, (uint32_t)sizeof(w_stg)) || find_free(w, 0, &rc)) return FAIL;
        w->sg[w->nsg].rc = rc; w->sg[w->nsg].live = 0; w->sg[w->nsg].next = 0; w->nsg++;
    }
    if (!(b = bk_add(w, vc))) { g = sg_get(w, rc); if (g && !g->live) sg_drop(w, rc); return FAIL; }
    g = sg_get(w, rc);
    b->rsec = rbase(w, rc) + (slot << w->vsh); b->mask = 0; b->sc = rc;
    g->live++; g->next = slot + 1;
    w->st.staged++;
    if (vwr(w, b->rsec + so, 1, s)) return FAIL;
    b->mask |= 1u << so;
    return 0;
}

/* file data from lba on: a run in place (one write) when it lies in an existing file; returns sectors done */
static uint32_t data_run(x2w_t *w, uint32_t lba, uint32_t n, const uint8_t *buf, int *err) {
    uint32_t vc = vc_of(w, lba), real, run, k;
    if (!bk_get(w, vc) && (run = x2f_data_map(w->x, lba, n, &real)) != 0) {
        for (k = 1; k < run; k++) {                         /* up to a cluster that has a new home */
            uint32_t v2 = vc_of(w, lba + k);
            if (v2 != vc) { vc = v2; if (bk_get(w, v2)) break; }
        }
        if (vwr(w, real, k, buf)) *err = -1;
        else w->st.inplace += k;
        return k;
    }
    *err = data_write(w, lba, buf);
    return 1;
}

static int res_write(x2w_t *w, uint32_t lba, const uint8_t *s) {   /* boot sector, FSInfo, ...: RAM only */
    if (x2w_read(w, lba, 1, w->s_old)) return FAIL;
    return same(w->s_old, s, SS) ? 0 : ovl_put(w, lba, s);
}

/* one FAT entry the player changed: cluster c now says nv */
static int fat_change(x2w_t *w, uint32_t c, uint32_t nv) {
    uint32_t nc = nv & VMASK, fid;
    if (c >= 2) {
        /* a listed file's or folder's cluster: freed, no longer its; or its chain leaves after c, the rest no longer its */
        if (!nc ? x2f_cut(w->x, c) : nc != c + 1 ? x2f_cut_next(w->x, c) : 0) return FAIL;
        if (!nc) bk_del(w, c);
        else {
            x2f_claim(w->x, c);
            if (nc >= 2 && nc < w->fend && (fid = dir_of(w, c)) != 0) {   /* a folder grows: nc is its next cluster */
                w_bk *b = bk_add(w, nc);
                if (!b) return FAIL;
                if (!b->fid) {
                    b->fid = fid;
                    pend_whole(w, b);
                }
            }
            if (w->xerr) return FAIL;
        }
    }
    return ov_set(w, c, nv);
}
static int fat_write(x2w_t *w, uint32_t lba, const uint8_t *s) {
    uint32_t idx = lba - 32, i;
    if (idx >= w->F) idx -= w->F;
    if (x2w_read(w, lba, 1, w->s_old)) return FAIL;
    if (same(w->s_old, s, SS)) return 0;
    for (i = 0; i < 128; i++) {
        uint32_t c = (idx << 7) + i, nv = le32(s + 4 * i);
        if (nv == le32(w->s_old + 4 * i) || c >= w->fend) continue;
        if (fat_change(w, c, nv)) return FAIL;
    }
    w->touched = 1;
    return 0;
}

static int dir_write(x2w_t *w, uint32_t lba, const uint8_t *s, uint32_t fid) {
    uint32_t vc = vc_of(w, lba), k, m, npv;
    x2f_where_t wh;
    int k0 = x2f_where(w->x, vc, &wh), inx = k0 == X2F_W_DIR, r, structural = 0, waiting = 0, bad = 0;
    const uint8_t *pv = w->s_prev;
    if (k0 == X2F_W_ERR || x2w_read(w, lba, 1, w->s_old)) return FAIL;
    if (same(w->s_old, s, SS)) return 0;
    npv = dir_prev(w, lba, w->s_prev);
    if (inx ? ovl_put(w, lba, s) : data_write(w, lba, s)) return FAIL;   /* the player's copy of the sector */
    w->touched = 1;
    for (k = 0; k < 16; k++) {                               /* entries that are new or changed */
        const uint8_t *o = w->s_old + 32 * k, *n = s + 32 * k;
        if (same(o, n, 32) || !live(n)) continue;
        if (!live(o) || !same(o, n, 11)) structural = 1;
        r = sync_entry(w, fid, s, pv, npv, k);
        if (r < 0) bad = 1;
        if (r > 0) { pend_add(w, lba, k); waiting = 1; }
    }
    for (k = 0; k < 16; k++) {                               /* entries that went away (not just renamed in this sector) */
        const uint8_t *o = w->s_old + 32 * k, *n = s + 32 * k;
        if (same(o, n, 32) || !live(o) || (live(n) && same(o, n, 11))) continue;
        structural = 1;
        m = entry_name(w->s_old, pv, npv, k, w->nm);
        if (m && !name_in(w, s, pv, npv, w->nm, m) && del_entry(w, fid, o, m) < 0) bad = 1;
    }
    if (inx && !structural && !waiting && !bad && !x2f_dir_pinned(w->x, wh.idx)) {
        /* sizes and dates only: list the folder again; the player's copies it now shows the same go */
        uint32_t a = vlba(w, wh.start), z = vlba(w, wh.start + wh.n), i;
        x2f_dir_refresh(w->x, wh.idx);
        for (i = os_lb(w, a); i < w->nos && w->os[i].lba < z; ) {
            uint32_t l = w->os[i].lba;
            if (x2f_read(w->x, l, 1, w->s_cp) == X2F_OK && same(w->s_cp, w->os[i].d, SS)) ovl_drop(w, l);
            else i++;
        }
    }
    return bad ? -1 : 0;
}

int x2w_write(x2w_t *w, uint32_t lba, uint32_t n, const void *vbuf) {
    const uint8_t *buf = (const uint8_t *)vbuf;
    uint32_t i = 0;
    int r = 0;
    if (!w->ok || lba >= w->total || n > w->total - lba) { w->st.failed++; return FAIL; }
    w->touched = 0;
    w->xerr = 0;
    while (i < n && !r) {
        uint32_t L = lba + i, fid;
        const uint8_t *s = buf + i * SS;
        if (L < 32) { r = res_write(w, L, s); i++; }
        else if (L < w->Sd) { r = fat_write(w, L, s); i++; }
        else if ((fid = dir_of(w, vc_of(w, L))) != 0) { r = dir_write(w, L, s, fid); i++; }
        else if (w->xerr) r = FAIL;
        else i += data_run(w, L, n - i, s, &r);
    }
    if (w->xerr) r = -1;
    if (w->touched && w->npd && pend_run(w)) r = -1;
    if (fat_flush(w)) r = -1;
    if (r && w->dirty_on) w->broken = 1;                     /* the stick may be half way: leave VolumeDirty set */
    clean(w);
    if (r) w->st.failed++;
    return r ? -1 : 0;
}

/* ---------------- open / close ---------------- */

int x2w_open(x2w_t **out, x2f_t *x, exfat_vol *v, const x2f_mem *mem, x2w_write_fn wr, void *wctx) {
    x2w_t *w;
    w_xd root;
    w_it it;
    uint32_t lba, off, i, c;
    *out = 0;
    w = (x2w_t *)mem->alloc(mem->ctx, (uint32_t)sizeof(x2w_t));
    if (!w) return X2F_ERR_NOMEM;
    mset(w, 0, (uint32_t)sizeof(x2w_t));
    w->x = x; w->v = v; w->mem = *mem; w->wr = wr; w->wctx = wctx;
    w->Sd = x2f_data_start(x); w->F = x2f_fat_sectors(x); w->total = x2f_total(x); w->fend = x2f_fend(x);
    w->vsh = x2f_vshift(x); w->vspc = 1u << w->vsh; w->rsh = v->cluster_shift; w->d = w->rsh - w->vsh;
    w->heap = v->heap_lba; w->ccount = v->cluster_count; w->cur = 2;
    w->isec_lba = w->bsec_lba = w->fsec_lba = NONE;
    *out = w;
    /* writable: 512-byte sectors, one FAT, the allocation bitmap found in the root */
    if (v->sector_size != SS || w->vsh > 5 || w->rsh < w->vsh || vrd(w, 0, 1, w->s_rmw) || w->s_rmw[110] != 1) return X2F_OK;
    w->dirty_was = (w->s_rmw[106] & 2) != 0;
    root.first = v->root_cluster; root.len = 0; root.nofat = 0; root.root = 1;
    it_open(&root, &it);
    while (it_next(w, &root, &it, &lba, &off) == 1) {
        const uint8_t *e = ent_at(w, lba, off);
        uint32_t first, len;
        if (!e || !e[0]) break;
        if (e[0] != 0x81 || (e[1] & 1)) continue;
        first = le32(e + 20); len = le32(e + 24);
        if (le32(e + 28) || first < 2 || first - 2 >= w->ccount || len < ((w->ccount + 7) >> 3)) break;
        w->bm_nch = ((len - 1) >> (9 + w->rsh)) + 1;
        if (!(w->bm_ch = (uint32_t *)wal(w, w->bm_nch * 4))) break;
        for (i = 0, c = first; i < w->bm_nch; i++) {
            uint32_t nx = 0;
            w->bm_ch[i] = c;
            if (i + 1 == w->bm_nch) break;
            if (xfat_get(w, c, &nx)) break;
            c = (nx >= 2 && nx - 2 < w->ccount) ? nx : c + 1;   /* no chain recorded: contiguous */
        }
        w->ok = i + 1 == w->bm_nch;
        break;
    }
    return X2F_OK;
}

void x2w_close(x2w_t *w) {
    uint32_t i;
    if (!w) return;
    for (i = 0; i < w->npool; i++) wfr(w, w->pool[i]);
    wfr(w, w->of); wfr(w, w->os); wfr(w, w->ov); wfr(w, w->bk); wfr(w, w->sg); wfr(w, w->nd); wfr(w, w->rl); wfr(w, w->bm_ch);
    w->mem.release(w->mem.ctx, w);
}

int x2w_writable(const x2w_t *w) { return w && w->ok; }

const x2w_stat *x2w_stats(x2w_t *w) {
    w->st.nov = w->nov; w->st.nbk = w->nbk; w->st.nos = w->nos; w->st.nsg = w->nsg; w->st.nnd = w->nnd; w->st.npd = w->npd;
    w->st.fail_line = g_fail_line;
    return &w->st;
}
