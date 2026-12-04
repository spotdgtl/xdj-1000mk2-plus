/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 Audi Étoffe
 * Modified for XDJ-1000MK2 Plus by spotdgtl, November-December 2026: compact folder index (about 24 bytes plus a varint per child) so large libraries fit in memory; real 8.3 short names; capped heap use; listings read again from the stick when needed; support for the writer (x2w).
 * See the LICENSE file in this folder. */
/* x2f - virtual read-only FAT32 view of an exFAT volume. See x2f.h.
 *
 * Cluster numbering is virtual. Directories and files receive virtual clusters when their parent
 * directory is first generated, in blocks that start on a FAT-sector boundary (128 clusters), so
 * every FAT sector's content is final the first time it is served; a FAT driver may cache it forever.
 *   one arena  [2, fend)         (hx_exfat, 2026-12-02: was a directory arena of ~3% of the clusters, min 2048, and a
 *                                file arena; small sticks and big rekordbox exports ran out of directory clusters,
 *                                X2F_ERR_FULL. Now the children of one directory - its subdirectories and its files - are
 *                                packed together from one bump pointer, one 128-aligned block per generation.)
 * A file's virtual clusters map to real clusters: first + k for contiguous files, or through the runs of its
 * exFAT FAT chain, read lazily, for fragmented ones.
 *
 * hx_exsave (2026-12-02): memory per listed folder, not per file and folder. What stays in memory for the whole insertion is,
 * for each folder listed so far (a "generation"): where its children's block starts, its own first virtual cluster and where
 * it is on the stick (24 bytes), and its children's virtual cluster counts in order (one or two bytes each - all the virtual
 * FAT needs). A child's exFAT details (first cluster, size, fragments) and a folder's listing are read from the stick again
 * when needed, through small caches. That is exact because a listed folder does not change on the stick except through the
 * writer, and the writer holds a folder (x2f_dir_hold) before it changes it: from then on that folder's children are kept as
 * full records, as before. Was: a 28-48 byte record for every file and folder ever listed, kept for the whole insertion; on a
 * 5,000-track library spread over many folders, about 130 tracks per insertion before new folders failed to open.
 */
#include "x2f.h"

#define SS 512u
#define RESERVED 32u
#define FAT_EOC 0x0FFFFFFFu
#define ALIGN 128u
#define NONE 0xFFFFFFFFu
#define NRC 16u          /* children whose details are cached */
#define MAXGEN 65535u    /* generations (16-bit index) */
#define NOSLOT 0xFFFFu   /* hx_audit exlimit: a generation whose body is not in memory */
#define DVC 1024u        /* hx_audit exlimit: dv index entries per chunk */
#define WIN 4096u        /* hx_audit exlimit: a big folder's listing is made in windows of this many bytes */
#ifndef X2F_WBIG
#define X2F_WBIG 16384u  /* hx_audit exlimit: a listing larger than this is a big folder's (made in windows) */
#endif
#define X2F_BIG 1        /* hx_audit exlimit: dir_generate's answer for a big folder (not an error) */
#ifndef X2F_BODY_CAP
#define X2F_BODY_CAP (24u * 1024u)   /* hx_audit exlimit: bodies that can be dropped and read again are held to this */
#endif

typedef struct {
    uint32_t vstart, n;    /* virtual clusters: first, how many */
    uint32_t cut;          /* hx_exsave: clusters (from vstart) that are still its own; past it the player freed or relinked them
                            * (reads give zeros, writes are not made in place). The virtual FAT keeps showing n. */
    uint32_t rfirst;       /* exFAT first cluster */
    uint32_t len;          /* file: size; folder: DataLength */
    uint32_t nreal;        /* file: real clusters it occupies */
    uint32_t *runs;        /* fragmented file: [count, first, length, first, length, ...] of its exFAT chain, built lazily */
    uint8_t  dir, nofat;
} x2f_rec;

/* hx_audit exlimit (2026-12-03): a generation is split in two. What must never change while the stick is in - where its children's
 * block starts and its own first virtual cluster (the player may keep cluster numbers for as long as it likes) - stays for the whole
 * insertion: 12 bytes (was 24 bytes plus the placement list). Everything else is its "body" (where the folder is on the stick, its
 * placed children's cluster counts), which can be dropped when memory is short and is read again from the stick, byte for byte the
 * same: the folder has not changed (the writer holds a folder before it changes it, and held, pinned and grown folders, and the
 * root, keep their bodies), and the list is made by the same rule from the same entries. chk catches a list that came out different. */
typedef struct {
    uint32_t base;         /* first virtual cluster of its children's block */
    uint32_t dv;           /* its own first virtual cluster (2: the root) */
    uint16_t slot;         /* its body's slot in x->bs, NOSLOT: not in memory */
    uint8_t  flags, chk;   /* chk: a check byte over its placement list */
} x2f_gen;
#define G_HELD 1u          /* its children's records are kept (x->hd): the writer changes the folder */
#define G_PIN  2u          /* its listing is kept as it is */
#define G_KEEP 4u          /* hx_audit exlimit: its body is never dropped (the root; a folder the writer grew) */
#define G_BIG  8u          /* hx_audit exlimit: its listing is larger than X2F_WBIG: made in windows of WIN bytes */
#define G_STAY (G_HELD | G_PIN | G_KEEP)

typedef struct {
    uint32_t g, stamp;     /* whose; last use */
    uint32_t xfirst, xlen; /* the folder on the stick (the root: xlen 0, its FAT chain) */
    uint32_t nch, lb;      /* placed children (folders, and files with clusters); bytes of their list */
    uint8_t  nofat, pad[3];
} x2f_body;                /* followed by the list: per placed child, in order, varint (clusters << 1 | is a folder) */
#define BPL(b) ((uint8_t *)((b) + 1))
typedef struct { uint32_t n; uint16_t e[DVC]; } x2f_dvc;                        /* hx_audit exlimit: a chunk of the dv index */

typedef struct { uint32_t g, w; uint8_t *buf; uint32_t blen, asz, stamp; } x2f_lst;   /* a generated listing (blen bytes), then its
                                                                                  * placed children's exFAT details (KID bytes each); asz in all.
                                                                                  * exlimit: w = NONE: the whole listing; else
                                                                                  * window w of a big folder (WIN bytes, no details) */
#define KID 9u             /* first cluster, size, flags (1 = folder, 2 = contiguous) */
typedef struct { uint32_t g; x2f_rec *r; } x2f_hld;                             /* a held folder's children */
typedef struct { uint32_t g, i, stamp; x2f_rec r; } x2f_rcc;                    /* a child's details, cached */
typedef struct { uint32_t g, i, start, n; uint8_t dir; } x2f_loc;

struct x2f {
    exfat_vol *v;
    x2f_mem mem;
    uint32_t spc, spc_shift, cs_shift;      /* VIRTUAL sectors per cluster (may be smaller than the real one) */
    uint32_t rshift;                        /* log2 of the REAL sectors per cluster */
    uint32_t ccount;
    uint32_t F, Sd, total, fend;
    uint32_t dnext;                         /* the bump pointer: 128-aligned between generations */
    uint32_t root_res, root_cut;            /* the root folder's own clusters [2, 2 + root_res) */
    x2f_gen **gch; uint32_t ng, gchn, gcap; /* generations in chunks of 256, in block order (base ascending) */
    x2f_dvc **dvc; uint32_t ndvc, cdvc;     /* generation numbers sorted by dv, in chunks (hx_audit exlimit: was one array that grew by
                                             * copying, 2.5x its size for a moment) */
    x2f_body **bs; uint32_t nbs, cbs;       /* hx_audit exlimit: the bodies in memory, by slot */
    uint32_t body_bytes, body_cap, n_drop, n_rebuild, lerr;   /* their bytes, its cap; bodies dropped, read again; locate's error */
    x2f_lst *lc; uint32_t nlc, clc;
    x2f_hld *hd; uint32_t nhd, chd;
    x2f_rcc rc[NRC];
    uint32_t lg, li, ls, ln, lo; uint8_t ld, lvalid;   /* the child located last: generation, index, start, clusters, list offset after it */
    exfat_dir c_it; uint32_t c_g, c_i;     /* the children walk: which generation, placed children read so far */
    uint32_t cnt_g, cnt_cap;                /* gen_new counted generation cnt_g's listing bytes on its walk: cnt_cap */
    uint8_t scr[512];                       /* gen_new's placement list while it walks (small folders) */
    uint32_t cache_bytes, cache_cap, stamp;
    uint32_t rec_bytes, rec_cap;            /* hx_exfat: memory that stays (generations, lists, held records, kept listings), and its cap */
    uint32_t max_blen;                      /* hx_exfat: the largest listing generated so far */
    uint32_t volid;
    uint32_t n_dirgen, n_data, n_fat;       /* diagnostics: directories generated, data reads, FAT sectors served */
    uint32_t rw_g, rw_w, rw_pos, rw_ord, rw_i, rw_s, rw_po;   /* exlimit: where the walk for big folder rw_g's window rw_w starts */
    exfat_dir rw_it, w_it;
    uint8_t ebuf[21 * 32];                  /* exlimit: one name's FAT entries */
    exfat_node t_node;                      /* scratch for the folder walks (kept off the stack) */
    exfat_dir t_it;
    exfat_dirent t_e;
};

/* ---------------- small helpers ---------------- */

static void mset(void *d, int c, uint32_t n) { uint8_t *p = (uint8_t *)d; while (n--) *p++ = (uint8_t)c; }
static void mcpy(void *d, const void *s, uint32_t n) {
    uint8_t *a = (uint8_t *)d; const uint8_t *b = (const uint8_t *)s;
    while (n--) *a++ = *b++;
}
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v); put16(p + 2, v >> 16); }
#define XG(x, i) ((x)->gch[(i) >> 8][(i) & 255u])
static uint32_t align_up(uint32_t v) { return (v + ALIGN - 1) & ~(ALIGN - 1); }

static void *xalloc(x2f_t *x, uint32_t n) { return x->mem.alloc(x->mem.ctx, n); }
/* hx_exfat: memory that stays is held to rec_cap, less room for the folder cache or the largest listing seen (whichever is
 * bigger), so the cache can always rebuild a listing: when it is full, only folders opened for the first time fail; every
 * folder and track already open keeps working. */
static int rec_room(const x2f_t *x, uint32_t n) {
    uint32_t keep = (x->cache_cap > x->max_blen ? x->cache_cap : x->max_blen) + x->body_cap;   /* exlimit: and the bodies' room */
    return !x->rec_cap || (keep < x->rec_cap && x->rec_bytes + n <= x->rec_cap - keep);
}
static void *xalloc_rec(x2f_t *x, uint32_t n) {
    void *p;
    if (!rec_room(x, n)) return 0;
    p = xalloc(x, n);
    if (p) x->rec_bytes += n;
    return p;
}
static void xfree(x2f_t *x, void *p) { if (p) x->mem.release(x->mem.ctx, p); }
static void xfree_rec(x2f_t *x, void *p, uint32_t n) { if (p) { x->mem.release(x->mem.ctx, p); x->rec_bytes -= n; } }

/* varints: 7 bits a byte, low first */
static uint8_t *vput(uint8_t *p, uint32_t v) { while (v >= 0x80) { *p++ = (uint8_t)(v | 0x80); v >>= 7; } *p++ = (uint8_t)v; return p; }
static const uint8_t *vget(const uint8_t *p, uint32_t *v) {
    uint32_t r = 0, sh = 0;
    uint8_t b;
    do { b = *p++; r |= (uint32_t)(b & 0x7F) << sh; sh += 7; } while (b & 0x80);
    *v = r;
    return p;
}

/* ---------------- generations ---------------- */

static int gen_room(x2f_t *x) {                         /* room for generation number ng */
    if ((x->ng >> 8) < x->gchn) return X2F_OK;
    if (x->gchn == x->gcap) {
        uint32_t nc = x->gcap ? x->gcap * 2 : 16;
        x2f_gen **nt = (x2f_gen **)xalloc_rec(x, nc * (uint32_t)sizeof(void *));
        if (!nt) return X2F_ERR_NOMEM;
        if (x->gch) { mcpy(nt, x->gch, x->gchn * (uint32_t)sizeof(void *)); xfree_rec(x, x->gch, x->gcap * (uint32_t)sizeof(void *)); }
        x->gch = nt; x->gcap = nc;
    }
    x->gch[x->gchn] = (x2f_gen *)xalloc_rec(x, 256u * (uint32_t)sizeof(x2f_gen));
    if (!x->gch[x->gchn]) return X2F_ERR_NOMEM;
    x->gchn++;
    return X2F_OK;
}
/* hx_audit exlimit: the dv index in chunks of up to DVC generation numbers, sorted by dv across the chunks. A full chunk is split
 * in two; nothing is ever copied whole. */
static uint32_t dvx(const x2f_t *x, uint16_t g) { return XG(x, g).dv; }
static void dvi_find(const x2f_t *x, uint32_t dv, uint32_t *ko, uint32_t *jo) {   /* the first place whose folder starts at or after dv */
    uint32_t lo = 0, hi = x->ndvc, k, j;
    const x2f_dvc *c;
    if (!x->ndvc || !x->dvc[0]->n) { *ko = 0; *jo = 0; return; }   /* (only the first chunk can be empty: before the root is in) */
    while (lo < hi) { uint32_t m = (lo + hi) >> 1; c = x->dvc[m]; if (dvx(x, c->e[c->n - 1]) < dv) lo = m + 1; else hi = m; }
    if (lo == x->ndvc) { *ko = x->ndvc - 1; *jo = x->dvc[*ko]->n; return; }
    k = lo; c = x->dvc[k]; lo = 0; hi = c->n;
    while (lo < hi) { uint32_t m = (lo + hi) >> 1; if (dvx(x, c->e[m]) < dv) lo = m + 1; else hi = m; }
    j = lo;
    *ko = k; *jo = j;
}
static int dvi_room(x2f_t *x, uint32_t dv) {            /* room to insert dv's generation number */
    uint32_t k, j, h;
    x2f_dvc *c, *nc;
    if (x->ng >= MAXGEN) return X2F_ERR_FULL;
    if (!x->ndvc) {
        x2f_dvc **t = (x2f_dvc **)xalloc_rec(x, 8u * (uint32_t)sizeof(void *));
        if (!t) return X2F_ERR_NOMEM;
        if (!(t[0] = (x2f_dvc *)xalloc_rec(x, (uint32_t)sizeof(x2f_dvc)))) { xfree_rec(x, t, 8u * (uint32_t)sizeof(void *)); return X2F_ERR_NOMEM; }
        t[0]->n = 0; x->dvc = t; x->cdvc = 8; x->ndvc = 1;
        return X2F_OK;
    }
    dvi_find(x, dv, &k, &j);
    if (x->dvc[k]->n < DVC) return X2F_OK;
    if (x->ndvc == x->cdvc) {                            /* the chunk table: twice as big (4 bytes a chunk) */
        x2f_dvc **t = (x2f_dvc **)xalloc_rec(x, 2 * x->cdvc * (uint32_t)sizeof(void *));
        if (!t) return X2F_ERR_NOMEM;
        mcpy(t, x->dvc, x->ndvc * (uint32_t)sizeof(void *)); xfree_rec(x, x->dvc, x->cdvc * (uint32_t)sizeof(void *));
        x->dvc = t; x->cdvc *= 2;
    }
    if (!(nc = (x2f_dvc *)xalloc_rec(x, (uint32_t)sizeof(x2f_dvc)))) return X2F_ERR_NOMEM;
    c = x->dvc[k]; h = c->n / 2;
    mcpy(nc->e, c->e + h, (c->n - h) * 2); nc->n = c->n - h; c->n = h;
    for (j = x->ndvc; j > k + 1; j--) x->dvc[j] = x->dvc[j - 1];
    x->dvc[k + 1] = nc; x->ndvc++;
    return X2F_OK;
}
static void dvi_insert(x2f_t *x, uint32_t dv, uint32_t g) {   /* after dvi_room */
    uint32_t k, j, i;
    x2f_dvc *c;
    dvi_find(x, dv, &k, &j);
    c = x->dvc[k];
    if (j > c->n) j = c->n;
    for (i = c->n; i > j; i--) c->e[i] = c->e[i - 1];
    c->e[j] = (uint16_t)g; c->n++;
}
static uint32_t gen_of(const x2f_t *x, uint32_t dv) {   /* the generation of the folder whose first virtual cluster is dv */
    uint32_t k, j;
    dvi_find(x, dv, &k, &j);
    return k < x->ndvc && j < x->dvc[k]->n && dvx(x, x->dvc[k]->e[j]) == dv ? x->dvc[k]->e[j] : NONE;
}
static uint32_t gen_at(const x2f_t *x, uint32_t vc) {   /* the last generation whose block starts at or before vc */
    uint32_t lo = 0, hi = x->ng;
    while (lo < hi) { uint32_t m = (lo + hi) >> 1; if (XG(x, m).base <= vc) lo = m + 1; else hi = m; }
    return lo ? lo - 1 : NONE;
}

/* ---------------- hx_audit exlimit: bodies ---------------- */

static uint8_t list_chk(uint32_t np, const uint8_t *t, uint32_t lb) {
    uint32_t h = np * 131u + lb, i;
    for (i = 0; i < lb; i++) h = h * 31u + t[i];
    return (uint8_t)(h ^ (h >> 8) ^ (h >> 16) ^ (h >> 24));
}
static uint32_t body_size(uint32_t lb) { return (uint32_t)sizeof(x2f_body) + lb + 8u; }   /* as the heap counts it (8-byte header) */
static void body_drop(x2f_t *x, uint32_t k) {
    x2f_body *b = x->bs[k];
    XG(x, b->g).slot = NOSLOT;
    x->body_bytes -= body_size(b->lb);
    xfree(x, b); x->bs[k] = 0; x->n_drop++;
    if (x->lvalid && x->lg == b->g) x->lvalid = 0;      /* (its list offset stays right, but keep the cache honest) */
}
/* a new body for generation g with an lb-byte list. Bodies that may go (not the root, not held, pinned or grown) are dropped,
 * oldest first, until it fits under body_cap. No caller holds a body pointer across a call that can get here. */
static x2f_body *body_new(x2f_t *x, uint32_t g, uint32_t lb) {
    uint32_t need = body_size(lb), k, slot = NONE;
    x2f_body *b;
    while (x->body_bytes + need > x->body_cap) {
        uint32_t bi = NONE, best = NONE;
        for (k = 0; k < x->nbs; k++)
            if (x->bs[k] && !(XG(x, x->bs[k]->g).flags & G_STAY) && x->bs[k]->stamp < best) { best = x->bs[k]->stamp; bi = k; }
        if (bi == NONE) break;                           /* only bodies that must stay: go over the cap */
        body_drop(x, bi);
    }
    for (k = 0; k < x->nbs; k++) if (!x->bs[k]) { slot = k; break; }
    if (slot == NONE) {
        if (x->nbs == x->cbs) {
            uint32_t nc = x->cbs ? x->cbs * 2 : 64;
            x2f_body **t;
            if (nc > NOSLOT) return 0;
            if (!(t = (x2f_body **)xalloc(x, nc * (uint32_t)sizeof(void *)))) return 0;
            if (x->bs) { mcpy(t, x->bs, x->nbs * (uint32_t)sizeof(void *)); xfree(x, x->bs); }
            x->bs = t; x->body_bytes += (nc - x->cbs) * (uint32_t)sizeof(void *); x->cbs = nc;
        }
        slot = x->nbs++;
    }
    if (!(b = (x2f_body *)xalloc(x, need - 8u))) return 0;
    mset(b, 0, (uint32_t)sizeof(*b));
    b->g = g; b->lb = lb; b->stamp = ++x->stamp;
    x->bs[slot] = b; XG(x, g).slot = (uint16_t)slot; x->body_bytes += need;
    return b;
}
static int body_rebuild(x2f_t *x, uint32_t g, x2f_body **out);
/* generation g's body: in memory, or read again from the stick */
static int gen_body(x2f_t *x, uint32_t g, x2f_body **out) {
    uint16_t s = XG(x, g).slot;
    if (s != NOSLOT) { x2f_body *b = x->bs[s]; b->stamp = ++x->stamp; *out = b; return X2F_OK; }
    return body_rebuild(x, g, out);
}

/* where virtual cluster vc is: the root folder's own clusters (L_ROOT), a child of a listed folder (L_CHILD: its generation,
 * index, first cluster, clusters, whether it is a folder), or nothing (L_NONE). No stick access. */
#define L_NONE 0
#define L_ROOT 1
#define L_CHILD 2
static int locate(x2f_t *x, uint32_t vc, x2f_loc *L) {
    uint32_t g, i, s, off;
    const uint8_t *p;
    const x2f_gen *G;
    x2f_body *B;
    int e;
    if (vc < 2) return L_NONE;
    if (vc - 2 < x->root_res) { L->g = NONE; L->i = 0; L->start = 2; L->n = x->root_res; L->dir = 1; return L_ROOT; }
    if (x->lvalid && vc >= x->ls && vc - x->ls < x->ln) {
        L->g = x->lg; L->i = x->li; L->start = x->ls; L->n = x->ln; L->dir = x->ld;
        return L_CHILD;
    }
    g = gen_at(x, vc);
    if (g == NONE) return L_NONE;
    G = &XG(x, g);
    if ((e = gen_body(x, g, &B)) != 0) { x->lerr = (uint32_t)-e; return L_NONE; }   /* exlimit: read again failed (x2f_read reports it) */
    if (x->lvalid && x->lg == g && vc >= x->ls + x->ln) { i = x->li + 1; s = x->ls + x->ln; off = x->lo; }
    else { i = 0; s = G->base; off = 0; }
    for (p = BPL(B) + off; i < B->nch; i++) {
        uint32_t v, n;
        p = vget(p, &v);
        n = v >> 1;
        if (vc - s < n) {
            x->lg = g; x->li = i; x->ls = s; x->ln = n; x->ld = (uint8_t)(v & 1); x->lo = (uint32_t)(p - BPL(B)); x->lvalid = 1;
            L->g = g; L->i = i; L->start = s; L->n = n; L->dir = (uint8_t)(v & 1);
            return L_CHILD;
        }
        s += n;
    }
    return L_NONE;
}

/* virtual clusters to reserve for a child directory: FAT needs at most ~1.11x the exFAT entry
 * bytes plus the '.' and '..' entries */
static uint32_t reserve_for(const x2f_t *x, uint32_t xlen) {
    uint32_t cs = (uint32_t)1 << x->cs_shift;
    uint32_t r = (uint32_t)(((uint64_t)xlen + (xlen >> 3) + 128 + cs - 1) >> x->cs_shift);
    return r ? r : 1;
}
/* an entry's place in the view: 0 = not shown (a file of 4 GiB or more), 1 = shown without clusters (an empty file), 2 = shown
 * with *n clusters (a folder, a file with data). Every walk uses this one rule, so they all count the same children. */
static int entry_kind(const x2f_t *x, const exfat_dirent *e, uint32_t *n) {
    if (e->node.attr & EXFAT_ATTR_DIR) {
        *n = reserve_for(x, e->node.size > 0x7FFFFFFFull ? 0x7FFFFFFFu : (uint32_t)e->node.size);
        return 2;
    }
    if (e->node.size > 0xFFFFFFFFull) return 0;
    if (e->node.size > 0 && e->node.first_cluster >= 2) {
        *n = (uint32_t)((e->node.size + ((uint32_t)1 << x->cs_shift) - 1) >> x->cs_shift);
        return 2;
    }
    return 1;
}
static void rec_fill(const x2f_t *x, x2f_rec *r, const exfat_dirent *e, uint32_t vstart, uint32_t n) {
    mset(r, 0, (uint32_t)sizeof(*r));
    r->vstart = vstart; r->n = n; r->cut = n; r->rfirst = e->node.first_cluster; r->nofat = e->node.no_fat_chain;
    if (e->node.attr & EXFAT_ATTR_DIR) { r->dir = 1; r->len = e->node.size > 0x7FFFFFFFull ? 0x7FFFFFFFu : (uint32_t)e->node.size; }
    else {
        r->len = (uint32_t)e->node.size;
        r->nreal = (uint32_t)(((uint64_t)r->len + (((uint32_t)1 << (9 + x->rshift)) - 1)) >> (9 + x->rshift));
    }
}

/* the folder walks: a folder on the stick (first, len, nofat; or the root) into iterator it */
static int walk_open(x2f_t *x, exfat_dir *it, uint32_t first, uint32_t len, uint8_t nofat, int root) {
    exfat_node *node = &x->t_node;
    if (root) exfat_root(x->v, node);
    else {
        node->first_cluster = first; node->size = len; node->valid_size = len;
        node->attr = EXFAT_ATTR_DIR; node->no_fat_chain = nofat;
    }
    return exfat_opendir(x->v, node, it) ? X2F_ERR_IO : X2F_OK;
}
static int gen_open(x2f_t *x, exfat_dir *it, uint32_t g) {
    x2f_body *B;
    int r = gen_body(x, g, &B);                          /* exlimit: before the walk opens (a read again walks too) */
    if (r) return r;
    return walk_open(x, it, B->xfirst, B->xlen, B->nofat, g == 0);
}

/* a folder (on the stick: first, len, nofat; root) listed for the first time, its own first virtual cluster dv: its placed
 * children get the next block, from dnext, in the order of its entries. One walk: the list goes to scratch first (x->scr, or a
 * bigger temporary block); the bytes its FAT listing will take are counted on the way (cnt_g, cnt_cap: dir_generate skips its
 * own count when the folder is read right after). */
static uint32_t lfn_count(const exfat_dirent *e);
/* hx_audit exlimit: the one walk that makes a folder's placement list (gen_new and body_rebuild): into *tp (x->scr, or a bigger
 * temporary block the caller frees), *lbp bytes, *npp placed children, *cdp the bump pointer after them (from cd0), *capp the bytes
 * its FAT listing takes. */
static int list_walk(x2f_t *x, uint32_t first, uint32_t len, uint8_t nofat, int root, uint32_t cd0,
                     uint8_t **tp, uint32_t *lbp, uint32_t *npp, uint32_t *cdp, uint32_t *capp) {
    uint32_t np = 0, lb = 0, cd = cd0, m, cap = root ? 0 : 64, tcap = sizeof x->scr;
    uint8_t *t = x->scr;
    int r, kind;
    *tp = t;
    if ((r = walk_open(x, &x->t_it, first, len, nofat, root)) != 0) return r;
    while ((r = exfat_readdir(&x->t_it, &x->t_e)) == 1) {
        uint32_t v;
        if (!(kind = entry_kind(x, &x->t_e, &m))) continue;
        cap += 32 * (lfn_count(&x->t_e) + 1);
        if (kind != 2) continue;
        if (++np > 0xFFFFu || m > x->fend - cd) return X2F_ERR_FULL;
        cd += m;
        v = m << 1 | ((x->t_e.node.attr & EXFAT_ATTR_DIR) ? 1u : 0u);
        if (lb + 5 > tcap) {                                   /* the scratch is full: twice as big */
            uint8_t *nt = (uint8_t *)xalloc(x, tcap * 2);
            if (!nt) return X2F_ERR_NOMEM;
            mcpy(nt, t, lb);
            if (t != x->scr) xfree(x, t);
            *tp = t = nt; tcap *= 2;
        }
        lb = (uint32_t)(vput(t + lb, v) - t);
    }
    if (r < 0) return X2F_ERR_IO;
    *lbp = lb; *npp = np; *cdp = cd; *capp = cap;
    return X2F_OK;
}
static int gen_new(x2f_t *x, uint32_t dv, uint32_t first, uint32_t len, uint8_t nofat, int root, uint32_t *out) {
    uint32_t np = 0, lb = 0, cd = x->dnext, cap = 0;
    uint8_t *t = x->scr;
    x2f_gen *G;
    x2f_body *B;
    int r;
    if (x->ng >= MAXGEN) return X2F_ERR_FULL;
    if ((r = list_walk(x, first, len, nofat, root, cd, &t, &lb, &np, &cd, &cap)) != 0) goto out;
    if ((r = gen_room(x)) != 0 || (r = dvi_room(x, dv)) != 0) goto out;
    G = &XG(x, x->ng);
    mset(G, 0, (uint32_t)sizeof(*G));
    G->base = x->dnext; G->dv = dv; G->slot = NOSLOT; G->chk = list_chk(np, t, lb);
    if (root) G->flags = G_KEEP;
    if (cap > X2F_WBIG) G->flags |= G_BIG;
    if (!(B = body_new(x, x->ng, lb))) { r = X2F_ERR_NOMEM; goto out; }
    B->xfirst = first; B->xlen = len; B->nofat = nofat; B->nch = np;
    mcpy(BPL(B), t, lb);
    dvi_insert(x, dv, x->ng);
    x->cnt_g = x->ng; x->cnt_cap = cap;
    *out = x->ng++;
    x->dnext = align_up(cd);
    r = X2F_OK;
out:
    if (t != x->scr) xfree(x, t);
    return r;
}

static int child(x2f_t *x, uint32_t g, uint32_t i, uint32_t start, uint32_t n, x2f_rec **out);
/* hx_audit exlimit: generation g's body read again from the stick. Where the folder is: from its entry in its parent (found from
 * its own first virtual cluster); its list: the same walk as when it was placed. Must give the same list (chk). */
static int body_rebuild(x2f_t *x, uint32_t g, x2f_body **out) {
    x2f_gen *G = &XG(x, g);
    x2f_loc L;
    x2f_rec *r;
    x2f_body *B;
    uint32_t first, len, np = 0, lb = 0, cd = 0, cap = 0;
    uint8_t nofat, *t = x->scr;
    int e;
    if (g == 0 || g >= x->ng) return X2F_ERR_CORRUPT;     /* the root's body never goes */
    x->lerr = 0;
    if (locate(x, G->dv, &L) != L_CHILD || L.start != G->dv || !L.dir) return x->lerr ? -(int)x->lerr : X2F_ERR_CORRUPT;
    if ((e = child(x, L.g, L.i, L.start, L.n, &r)) != 0) return e;
    if (!r->dir) return X2F_ERR_CORRUPT;
    first = r->rfirst; len = r->len; nofat = r->nofat;
    if ((e = list_walk(x, first, len, nofat, 0, G->base, &t, &lb, &np, &cd, &cap)) != 0) goto out;
    if (list_chk(np, t, lb) != G->chk || (g + 1 < x->ng && cd > XG(x, g + 1).base)) { e = X2F_ERR_CORRUPT; goto out; }
    if (!(B = body_new(x, g, lb))) { e = X2F_ERR_NOMEM; goto out; }
    B->xfirst = first; B->xlen = len; B->nofat = nofat; B->nch = np;
    mcpy(BPL(B), t, lb);
    if (x->cnt_g == g) x->cnt_g = NONE;
    x->n_rebuild++;
    *out = B;
    e = X2F_OK;
out:
    if (t != x->scr) xfree(x, t);
    return e;
}

/* the held children of generation g, or 0 */
static x2f_rec *held_of(const x2f_t *x, uint32_t g) {
    uint32_t k;
    if (g == NONE || !(XG(x, g).flags & G_HELD)) return 0;
    for (k = 0; k < x->nhd; k++) if (x->hd[k].g == g) return x->hd[k].r;
    return 0;
}
/* hx_audit exlimit: how many children a held folder has (its body always stays in memory) */
static uint32_t held_n(const x2f_t *x, uint32_t g) {
    uint16_t s = XG(x, g).slot;
    return s != NOSLOT ? x->bs[s]->nch : 0;
}
/* keep generation g's children as records from now on (the writer is about to change the folder on the stick) */
static int hold(x2f_t *x, uint32_t g) {
    x2f_gen *G;
    x2f_body *B;
    x2f_rec *rs = 0;
    uint32_t i = 0, s, k, m, v, sz;
    const uint8_t *p;
    int r = X2F_OK;
    if (g >= x->ng) return X2F_ERR_RANGE;
    G = &XG(x, g);
    if (G->flags & G_HELD) return X2F_OK;
    if ((r = gen_body(x, g, &B)) != 0) return r;          /* exlimit: from here on no body is made, so B stays */
    if (x->nhd == x->chd) {
        uint32_t nc = x->chd ? x->chd * 2 : 8;
        x2f_hld *nh = (x2f_hld *)xalloc_rec(x, nc * (uint32_t)sizeof(x2f_hld));
        if (!nh) return X2F_ERR_NOMEM;
        if (x->hd) { mcpy(nh, x->hd, x->nhd * (uint32_t)sizeof(x2f_hld)); xfree_rec(x, x->hd, x->chd * (uint32_t)sizeof(x2f_hld)); }
        x->hd = nh; x->chd = nc;
    }
    sz = B->nch * (uint32_t)sizeof(x2f_rec);
    if (B->nch) {
        if (!(rs = (x2f_rec *)xalloc_rec(x, sz))) return X2F_ERR_NOMEM;
        if ((r = gen_open(x, &x->t_it, g)) != 0) goto fail;
        for (p = BPL(B), s = G->base; i < B->nch && (r = exfat_readdir(&x->t_it, &x->t_e)) == 1; ) {
            if (entry_kind(x, &x->t_e, &m) != 2) continue;
            p = vget(p, &v);
            if (m != v >> 1) { r = X2F_ERR_CORRUPT; goto fail; }      /* not what was listed */
            rec_fill(x, &rs[i], &x->t_e, s, m);
            s += m; i++;
        }
        if (i != B->nch) { r = r < 0 ? X2F_ERR_IO : X2F_ERR_CORRUPT; goto fail; }
    }
    x->hd[x->nhd].g = g; x->hd[x->nhd].r = rs; x->nhd++;
    G->flags |= G_HELD;
    if (x->c_g == g) x->c_g = NONE;
    if (x->cnt_g == g) x->cnt_g = NONE;
    if (x->rw_g == g) x->rw_g = NONE;
    for (k = 0; k < NRC; k++)
        if (x->rc[k].r.n && x->rc[k].g == g) { xfree(x, x->rc[k].r.runs); mset(&x->rc[k], 0, (uint32_t)sizeof(x->rc[k])); }
    return X2F_OK;
fail:
    xfree_rec(x, rs, sz);
    return r;
}

static x2f_lst *lc_find(x2f_t *x, uint32_t g);
/* child i of generation g (at start, n clusters): the held record, a cached one, or read from the stick. A walk goes on from
 * where the last one stopped when it is the same folder further down (subfolders listed in order, tracks loaded in order). */
static int child(x2f_t *x, uint32_t g, uint32_t i, uint32_t start, uint32_t n, x2f_rec **out) {
    x2f_rec *h = held_of(x, g);
    uint32_t k, best = 0, oldest = NONE, m;
    int r;
    if (h) { *out = &h[i]; return X2F_OK; }
    for (k = 0; k < NRC; k++)
        if (x->rc[k].r.n && x->rc[k].g == g && x->rc[k].i == i) { x->rc[k].stamp = ++x->stamp; *out = &x->rc[k].r; return X2F_OK; }
    for (k = 0; k < NRC; k++) if (x->rc[k].stamp < oldest) { oldest = x->rc[k].stamp; best = k; }
    {   /* the folder's listing is in the cache (the player just read it): its details are there, no walk */
        x2f_lst *L = lc_find(x, g);
        if (L && L->asz >= L->blen + KID * (i + 1)) {
            const uint8_t *q = L->buf + L->blen + KID * i;
            x2f_rec *e = &x->rc[best].r;
            xfree(x, e->runs);
            mset(e, 0, (uint32_t)sizeof(*e));
            e->vstart = start; e->n = n; e->cut = n;
            e->rfirst = (uint32_t)q[0] | (uint32_t)q[1] << 8 | (uint32_t)q[2] << 16 | (uint32_t)q[3] << 24;
            e->len = (uint32_t)q[4] | (uint32_t)q[5] << 8 | (uint32_t)q[6] << 16 | (uint32_t)q[7] << 24;
            e->dir = q[8] & 1; e->nofat = (q[8] >> 1) & 1;
            if (e->dir) m = reserve_for(x, e->len);
            else {
                m = (uint32_t)(((uint64_t)e->len + ((uint32_t)1 << x->cs_shift) - 1) >> x->cs_shift);
                e->nreal = (uint32_t)(((uint64_t)e->len + (((uint32_t)1 << (9 + x->rshift)) - 1)) >> (9 + x->rshift));
            }
            if (m != n) { mset(e, 0, (uint32_t)sizeof(*e)); return X2F_ERR_CORRUPT; }
            x->rc[best].g = g; x->rc[best].i = i; x->rc[best].stamp = ++x->stamp;
            *out = e;
            return X2F_OK;
        }
    }
    if (x->c_g != g || x->c_i > i) {
        x->c_g = NONE;
        if ((r = gen_open(x, &x->c_it, g)) != 0) return r;
        x->c_g = g; x->c_i = 0;
    }
    while ((r = exfat_readdir(&x->c_it, &x->t_e)) == 1) {
        if (entry_kind(x, &x->t_e, &m) != 2 || x->c_i++ != i) continue;
        if (m != n) break;                                        /* not what was listed */
        xfree(x, x->rc[best].r.runs);
        rec_fill(x, &x->rc[best].r, &x->t_e, start, n);
        x->rc[best].g = g; x->rc[best].i = i; x->rc[best].stamp = ++x->stamp;
        *out = &x->rc[best].r;
        return X2F_OK;
    }
    x->c_g = NONE;
    return r < 0 ? X2F_ERR_IO : X2F_ERR_CORRUPT;
}

/* the generation of the placed folder at L, listing it now if it never was */
static int dir_gen(x2f_t *x, const x2f_loc *L, uint32_t *out) {
    uint32_t g = gen_of(x, L->start), first, len;
    uint8_t nofat;
    x2f_rec *r;
    int e;
    if (g != NONE) { *out = g; return X2F_OK; }
    if ((e = child(x, L->g, L->i, L->start, L->n, &r)) != 0) return e;
    if (!r->dir) return X2F_ERR_CORRUPT;
    first = r->rfirst; len = r->len; nofat = r->nofat;
    return gen_new(x, L->start, first, len, nofat, 0, out);
}

/* ---------------- FAT directory entry generation ---------------- */

static uint8_t sfn_char(uint16_t c) {
    if (c >= 'a' && c <= 'z') return (uint8_t)(c - 32);
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return (uint8_t)c;
    switch (c) {
    case '!': case '#': case '$': case '%': case '&': case '\'': case '(': case ')':
    case '-': case '@': case '^': case '_': case '`': case '{': case '}': case '~':
        return (uint8_t)c;
    default: return '_';
    }
}

/* hx_exfat: a name that already fits 8.3 keeps it as its short name (upper-cased). The player finds PIONEER, rekordbox,
 * export.pdb and the ANLZ files by their short names; with only the generated PIO~0002 form it falls back to FOLDER
 * browsing. exFAT names are case-blind and unique per folder, so these cannot collide with each other; '~' is refused so
 * they cannot collide with the generated ones either. Returns 1 when used. */
static int exact_sfn(const uint16_t *n, int len, uint8_t out[11]) {
    int lastdot = -1, i, k;
    for (i = 0; i < len; i++) if (n[i] == '.') { if (lastdot >= 0) return 0; lastdot = i; }
    if (len == 0 || lastdot == 0 || lastdot == len - 1) return 0;
    if ((lastdot < 0 ? len : lastdot) > 8 || (lastdot >= 0 && len - lastdot - 1 > 3)) return 0;
    mset(out, ' ', 11);
    for (i = 0, k = 0; i < len; i++) {
        uint16_t c = n[i];
        if (i == lastdot) { k = 8; continue; }
        if (c == '~' || c > 0x7E || (sfn_char(c) == '_' && c != '_')) return 0;
        out[k++] = sfn_char(c);
    }
    return 1;
}

static void make_sfn(const uint16_t *n, int len, uint32_t ord, uint8_t out[11]) {
    static const char hex[] = "0123456789ABCDEF";
    int lastdot = -1, i, k = 0;
    if (exact_sfn(n, len, out)) return;
    for (i = 0; i < len; i++) if (n[i] == '.') lastdot = i;
    mset(out, ' ', 11);
    {   /* hx_exfat: Windows shape, as much of the name as fits + '~' + ord in as few hex digits as it needs (REKORD~1);
         * was always 3 chars + '~' + 4 digits (REK~0001). ord is unique per folder, so the suffix alone keeps names apart. */
        int nd = 1, bl;
        while (nd < 7 && (ord >> (4 * nd))) nd++;
        bl = 7 - nd;
        for (i = 0; i < len && k < bl && i != lastdot; i++) {
            if (n[i] == '.' || n[i] == ' ') continue;
            out[k++] = sfn_char(n[i]);
        }
        if (k == 0) out[k++] = '_';
        out[k++] = '~';
        for (i = nd - 1; i >= 0; i--) out[k++] = (uint8_t)hex[(ord >> (4 * i)) & 15];
    }
    if (lastdot > 0) {
        k = 8;
        for (i = lastdot + 1; i < len && k < 11; i++) out[k++] = sfn_char(n[i]);
    }
}

static uint8_t lfn_sum(const uint8_t *s) {
    uint8_t sum = 0; int i;
    for (i = 0; i < 11; i++) sum = (uint8_t)((((sum & 1) ? 0x80 : 0) + (sum >> 1)) + s[i]);
    return sum;
}

/* hx_exfat: LFN entries a name needs: none when its short name IS the name (8.3, already upper case: P0A0, ANLZ0000.DAT,
 * the analysis folders), as Windows writes it. Halves the generated USBANLZ listings. */
static uint32_t lfn_count(const exfat_dirent *e) {
    uint8_t t[11];
    int i;
    if (exact_sfn(e->name16, e->name_len, t)) {
        for (i = 0; i < e->name_len; i++) if (e->name16[i] >= 'a' && e->name16[i] <= 'z') break;
        if (i == e->name_len) return 0;
    }
    return ((uint32_t)e->name_len + 12) / 13;
}

/* write LFN entries + SFN entry; returns bytes written */
static uint32_t put_entries(uint8_t *p, const exfat_dirent *e, uint32_t ord, uint32_t first_cluster,
                            uint32_t size, int is_dir) {
    static const uint8_t lfn_pos[13] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 };
    uint8_t sfn[11], sum;
    uint32_t nl = lfn_count(e), i, j, w = 0;
    uint32_t cdate = e->ctime >> 16, ctime_ = e->ctime & 0xFFFF;
    uint32_t mdate = e->mtime >> 16, mtime_ = e->mtime & 0xFFFF;
    uint32_t adate = e->atime >> 16;
    if (!cdate) cdate = 0x21;
    if (!mdate) mdate = 0x21;
    if (!adate) adate = 0x21;
    make_sfn(e->name16, e->name_len, ord, sfn);
    sum = lfn_sum(sfn);
    for (i = nl; i >= 1; i--) {
        uint8_t *q = p + w;
        mset(q, 0, 32);
        q[0] = (uint8_t)(i | (i == nl ? 0x40 : 0));
        q[11] = 0x0F; q[13] = sum;
        for (j = 0; j < 13; j++) {
            uint32_t idx = (i - 1) * 13 + j;
            uint32_t ch = idx < e->name_len ? e->name16[idx] : (idx == e->name_len ? 0x0000u : 0xFFFFu);
            put16(q + lfn_pos[j], ch);
        }
        w += 32;
    }
    {
        uint8_t *q = p + w;
        mset(q, 0, 32);
        mcpy(q, sfn, 11);
        q[11] = (uint8_t)((e->node.attr & 0x27) | (is_dir ? 0x10 : 0));
        q[13] = e->ctime10 <= 199 ? e->ctime10 : 0;     /* hx_exsave: the create time's 10 ms part (a rewritten entry compares equal) */
        put16(q + 14, ctime_); put16(q + 16, cdate); put16(q + 18, adate);
        put16(q + 20, first_cluster >> 16);
        put16(q + 22, mtime_); put16(q + 24, mdate);
        put16(q + 26, first_cluster & 0xFFFF);
        put32(q + 28, is_dir ? 0 : size);
        w += 32;
    }
    return w;
}

static void put_dot(uint8_t *q, int dotdot, uint32_t cluster) {
    mset(q, 0, 32);
    mset(q, ' ', 11);
    q[0] = '.'; if (dotdot) q[1] = '.';
    q[11] = 0x10;
    put16(q + 16, 0x21); put16(q + 24, 0x21); put16(q + 18, 0x21);
    put16(q + 20, cluster >> 16); put16(q + 26, cluster & 0xFFFF);
}

/* ---------------- listings + their cache ---------------- */

static x2f_lst *lc_find(x2f_t *x, uint32_t g) {
    uint32_t k;
    for (k = 0; k < x->nlc; k++) if (x->lc[k].g == g && x->lc[k].w == NONE) return &x->lc[k];
    return 0;
}
static x2f_lst *lc_findw(x2f_t *x, uint32_t g, uint32_t w) {
    uint32_t k;
    for (k = 0; k < x->nlc; k++) if (x->lc[k].g == g && x->lc[k].w == w) return &x->lc[k];
    return 0;
}
static int lc_slot(x2f_t *x) {                           /* room for one more listing in the table */
    if (x->nlc == x->clc) {
        uint32_t nc = x->clc ? x->clc * 2 : 16;
        x2f_lst *nl = (x2f_lst *)xalloc(x, nc * (uint32_t)sizeof(x2f_lst));
        if (!nl) return X2F_ERR_NOMEM;
        if (x->lc) { mcpy(nl, x->lc, x->nlc * (uint32_t)sizeof(x2f_lst)); xfree(x, x->lc); }
        x->lc = nl; x->clc = nc;
    }
    return X2F_OK;
}
static void lc_drop(x2f_t *x, uint32_t k) {
    x->cache_bytes -= x->lc[k].asz;
    xfree(x, x->lc[k].buf);
    x->lc[k] = x->lc[--x->nlc];
}
static void cache_evict(x2f_t *x, uint32_t need, uint32_t keep) {
    while (x->cache_bytes + need > x->cache_cap) {
        uint32_t k, bi = NONE, best = NONE;
        for (k = 0; k < x->nlc; k++)
            if (x->lc[k].g != keep && !(XG(x, x->lc[k].g).flags & G_PIN) && x->lc[k].stamp < best) { best = x->lc[k].stamp; bi = k; }
        if (bi == NONE) return;
        lc_drop(x, bi);
    }
}

/* generation g's FAT32 listing: from the cache, or made from its folder on the stick and its placement list. exlimit: a big
 * folder's (G_BIG, or found larger than X2F_WBIG now) answers X2F_BIG, unless full (the writer pins a whole listing) */
static int dir_generate(x2f_t *x, uint32_t g, int full, x2f_lst **out) {
    x2f_gen *G = &XG(x, g);
    x2f_body *B;
    x2f_lst *L = lc_find(x, g);
    uint32_t cap, asz, pos = 0, ord = 0, own, pdv = 0, i = 0, s, m, v;
    const uint8_t *p;
    uint8_t *buf, *q;
    int r, k;
    if (L) { L->stamp = ++x->stamp; *out = L; return X2F_OK; }
    if (!full && (G->flags & G_BIG)) return X2F_BIG;
    if (g == 0) own = x->root_res;
    else {
        x2f_loc lo;
        if (locate(x, G->dv, &lo) != L_CHILD || lo.start != G->dv || !lo.dir) return X2F_ERR_CORRUPT;
        own = lo.n;
        pdv = lo.g == 0 ? 0 : XG(x, lo.g).dv;                /* '..' of a folder in the root: cluster 0 */
    }
    /* hx_exfat: first count the bytes the entries take, then allocate just that (rounded up to a sector) - counted already when
     * the folder was placed just before (gen_new) */
    if (x->cnt_g == g) { cap = x->cnt_cap; x->cnt_g = NONE; }
    else {
        cap = g == 0 ? 0 : 64;
        if ((r = gen_open(x, &x->t_it, g)) != 0) return r;
        while ((r = exfat_readdir(&x->t_it, &x->t_e)) == 1) {
            if (!entry_kind(x, &x->t_e, &m)) continue;
            cap += 32 * (lfn_count(&x->t_e) + 1);
            if (cap > own << x->cs_shift) return X2F_ERR_CORRUPT;
        }
        if (r < 0) return X2F_ERR_IO;
    }
    if (cap > own << x->cs_shift) return X2F_ERR_CORRUPT;
    if (cap > X2F_WBIG) { G->flags |= G_BIG; if (!full) return X2F_BIG; }
    if ((r = gen_body(x, g, &B)) != 0) return r;          /* exlimit: after the parent was located; no body is made below */
    cap = cap ? (cap + SS - 1) & ~(SS - 1) : SS;
    asz = cap + KID * B->nch;
    cache_evict(x, asz, g);
    if ((r = lc_slot(x)) != 0) return r;
    buf = (uint8_t *)xalloc(x, asz);
    if (!buf) return X2F_ERR_NOMEM;
    mset(buf, 0, cap);
    if (g != 0) {
        put_dot(buf + pos, 0, G->dv); pos += 32;
        put_dot(buf + pos, 1, pdv); pos += 32;
    }
    if ((r = gen_open(x, &x->t_it, g)) != 0) goto fail;
    for (p = BPL(B), s = G->base; (r = exfat_readdir(&x->t_it, &x->t_e)) == 1; ) {
        int is_dir = (x->t_e.node.attr & EXFAT_ATTR_DIR) != 0;
        uint32_t nl = lfn_count(&x->t_e), vfirst = 0;
        if (!(k = entry_kind(x, &x->t_e, &m))) continue;          /* cannot be represented */
        if (pos + 32 * (nl + 1) > cap) { r = X2F_ERR_CORRUPT; goto fail; }   /* the folder changed between the passes */
        ord++;
        if (ord > 0xFFFF) { r = X2F_ERR_FULL; goto fail; }
        if (k == 2) {                                             /* its clusters: from the placement, not from this walk */
            uint32_t f = x->t_e.node.first_cluster, sz = is_dir ? (x->t_e.node.size > 0x7FFFFFFFull ? 0x7FFFFFFFu : (uint32_t)x->t_e.node.size)
                                                               : (uint32_t)x->t_e.node.size;
            if (i >= B->nch) { r = X2F_ERR_CORRUPT; goto fail; }
            p = vget(p, &v);
            vfirst = s; s += v >> 1;
            q = buf + cap + KID * i;                              /* and its details, for child() while the listing is cached */
            put32(q, f); put32(q + 4, sz); q[8] = (uint8_t)((is_dir ? 1u : 0u) | (x->t_e.node.no_fat_chain ? 2u : 0u));
            i++;
        }
        pos += put_entries(buf + pos, &x->t_e, ord, vfirst, is_dir ? 0 : (uint32_t)x->t_e.node.size, is_dir);
    }
    if (r < 0) { r = X2F_ERR_IO; goto fail; }
    if (i != B->nch) { r = X2F_ERR_CORRUPT; goto fail; }
    L = &x->lc[x->nlc++];
    L->g = g; L->w = NONE; L->buf = buf; L->blen = cap; L->asz = asz; L->stamp = ++x->stamp;
    x->cache_bytes += asz;
    if (asz > x->max_blen) x->max_blen = asz;
    x->n_dirgen++;
    *out = L;
    return X2F_OK;
fail:
    xfree(x, buf);
    return r;
}

/* hx_audit exlimit: window w (bytes [w * WIN, (w + 1) * WIN)) of big folder g's FAT32 listing, made by the same walk and the same
 * entries as dir_generate, keeping only the bytes that fall in the window. Memory: WIN bytes, whatever the folder's size (was: the
 * whole listing at once; a /Contents with a few thousand artists did not fit in the layer's memory at all, and no track loaded).
 * The walk goes on from where the window before it stopped (the player reads a folder in order); otherwise from the start. */
static int dir_window(x2f_t *x, uint32_t g, uint32_t w, x2f_lst **out) {
    x2f_gen *G = &XG(x, g);
    x2f_body *B;
    x2f_lst *L = lc_findw(x, g, w);
    x2f_loc lo;
    uint32_t own, pdv = 0, lo_b = w * WIN, hi_b = lo_b + WIN, pos, ord, i, s, po, m, v;
    uint32_t sv_pos, sv_ord, sv_i, sv_s, sv_po;
    exfat_dir sv_it;
    uint8_t *buf;
    int r, k;
    if (L) { L->stamp = ++x->stamp; *out = L; return X2F_OK; }
    if (g == 0) own = x->root_res;
    else {
        if (locate(x, G->dv, &lo) != L_CHILD || lo.start != G->dv || !lo.dir) return x->lerr ? -(int)x->lerr : X2F_ERR_CORRUPT;
        own = lo.n;
        pdv = lo.g == 0 ? 0 : XG(x, lo.g).dv;
    }
    if ((r = gen_body(x, g, &B)) != 0) return r;          /* no body is made below */
    cache_evict(x, WIN, NONE);                             /* (its own other windows may go too) */
    if ((r = lc_slot(x)) != 0) return r;
    if (!(buf = (uint8_t *)xalloc(x, WIN))) return X2F_ERR_NOMEM;
    mset(buf, 0, WIN);
    if (x->rw_g == g && x->rw_w == w) {
        x->w_it = x->rw_it; pos = x->rw_pos; ord = x->rw_ord; i = x->rw_i; s = x->rw_s; po = x->rw_po;
    } else {
        if ((r = gen_open(x, &x->w_it, g)) != 0) goto fail;
        pos = g == 0 ? 0 : 64; ord = 0; i = 0; s = G->base; po = 0;
        if (w == 0 && g != 0) { put_dot(buf, 0, G->dv); put_dot(buf + 32, 1, pdv); }
    }
    x->rw_g = NONE;
    for (;;) {
        uint32_t nl, bytes, vfirst = 0, a, b;
        int is_dir;
        sv_it = x->w_it; sv_pos = pos; sv_ord = ord; sv_i = i; sv_s = s; sv_po = po;
        if ((r = exfat_readdir(&x->w_it, &x->t_e)) != 1) break;
        if (!(k = entry_kind(x, &x->t_e, &m))) continue;
        is_dir = (x->t_e.node.attr & EXFAT_ATTR_DIR) != 0;
        nl = lfn_count(&x->t_e); bytes = 32 * (nl + 1);
        if (pos + bytes > own << x->cs_shift) { r = X2F_ERR_CORRUPT; goto fail; }
        if (++ord > 0xFFFF) { r = X2F_ERR_FULL; goto fail; }
        if (k == 2) {
            if (i >= B->nch) { r = X2F_ERR_CORRUPT; goto fail; }
            po = (uint32_t)(vget(BPL(B) + po, &v) - BPL(B));
            vfirst = s; s += v >> 1; i++;
        }
        if (pos + bytes <= lo_b) { pos += bytes; continue; }   /* before the window */
        if (pos >= hi_b) { r = 2; break; }                     /* after it: the next window starts with this entry */
        put_entries(x->ebuf, &x->t_e, ord, vfirst, is_dir ? 0 : (uint32_t)x->t_e.node.size, is_dir);
        a = pos > lo_b ? pos : lo_b; b = pos + bytes < hi_b ? pos + bytes : hi_b;
        mcpy(buf + (a - lo_b), x->ebuf + (a - pos), b - a);
        if (pos + bytes > hi_b) { r = 2; break; }              /* across the end: the next window starts with this entry too */
        pos += bytes;
    }
    if (r < 0) { r = X2F_ERR_IO; goto fail; }
    if (r == 2) {                                              /* where the next window's walk starts */
        x->rw_g = g; x->rw_w = w + 1; x->rw_it = sv_it;
        x->rw_pos = sv_pos; x->rw_ord = sv_ord; x->rw_i = sv_i; x->rw_s = sv_s; x->rw_po = sv_po;
    } else if (i != B->nch) { r = X2F_ERR_CORRUPT; goto fail; }   /* the whole folder walked: every placed child seen */
    L = &x->lc[x->nlc++];
    L->g = g; L->w = w; L->buf = buf; L->blen = WIN; L->asz = WIN; L->stamp = ++x->stamp;
    x->cache_bytes += WIN;
    x->n_dirgen++;
    *out = L;
    return X2F_OK;
fail:
    xfree(x, buf);
    return r;
}

/* ---------------- virtual FAT ---------------- */

static uint32_t fat_value(x2f_t *x, uint32_t c) {
    x2f_loc L;
    if (c == 0) return 0x0FFFFFF8u;
    if (c == 1) return FAT_EOC;
    if (locate(x, c, &L) == L_NONE) return 0;
    return c - L.start + 1 < L.n ? c + 1 : FAT_EOC;
}

static void synth_fat_sector(x2f_t *x, uint32_t idx, uint8_t *out) {
    uint32_t i;
    if (idx > 0 && idx * 128 >= x->dnext) { mset(out, 0, SS); return; }   /* hx_exfat: past the bump pointer nothing is placed (a free-space scan reads the whole FAT) */
    for (i = 0; i < 128; i++) put32(out + 4 * i, fat_value(x, idx * 128 + i));
}

static void synth_bpb(x2f_t *x, uint8_t *s) {
    mset(s, 0, SS);
    s[0] = 0xEB; s[1] = 0x58; s[2] = 0x90;
    mcpy(s + 3, "MSDOS5.0", 8);
    put16(s + 11, SS);
    s[13] = (uint8_t)x->spc;
    put16(s + 14, RESERVED);
    s[16] = 2;
    s[21] = 0xF8;
    put16(s + 24, 63); put16(s + 26, 255);
    put32(s + 32, x->total);
    put32(s + 36, x->F);
    put32(s + 44, 2);                       /* root directory = first virtual cluster */
    put16(s + 48, 1); put16(s + 50, 6);
    s[64] = 0x80; s[66] = 0x29;
    put32(s + 67, x->volid);
    mcpy(s + 71, "NO NAME    ", 11);
    mcpy(s + 82, "FAT32   ", 8);
    s[510] = 0x55; s[511] = 0xAA;
}

static void synth_fsinfo(const x2f_t *x, uint8_t *s) {
    mset(s, 0, SS);
    put32(s + 0, 0x41615252u); put32(s + 484, 0x61417272u);
#ifdef X2F_FSINFO_UNKNOWN
    put32(s + 488, 0xFFFFFFFFu); put32(s + 492, 0xFFFFFFFFu);
#else
    /* hx_audit exlimit: the free count and the next free cluster, as the FAT stands when this is read: everything from the bump
     * pointer on is free (the blocks placed so far count as used, their padding too). Was "unknown" (0xFFFFFFFF), and the player
     * then read the whole FAT one sector at a time when the stick went in (16,412 reads on a 32 GB stick in the emulator). A
     * hint only: the player still reads a FAT sector before it takes a cluster. */
    put32(s + 488, x->fend - x->dnext); put32(s + 492, x->dnext);
#endif
    put32(s + 508, 0xAA550000u);
}

/* a fragmented file's exFAT chain as runs (a broken link ends it early) */
static int file_runs(x2f_t *x, x2f_rec *e) {
    uint32_t i, c, raw, nr = 1, k = 0, *p;
    for (i = 0, c = e->rfirst; i + 1 < e->nreal; i++, c = raw) {
        if (exfat_fat_entry(x->v, c, &raw) || raw < 2 || raw - 2 >= x->ccount) break;
        if (raw != c + 1) nr++;
    }
    p = (uint32_t *)xalloc(x, (1 + 2 * nr) * 4);
    if (!p) return X2F_ERR_NOMEM;
    p[1] = e->rfirst; p[2] = 1;
    for (i = 0, c = e->rfirst; i + 1 < e->nreal; i++, c = raw) {
        if (exfat_fat_entry(x->v, c, &raw) || raw < 2 || raw - 2 >= x->ccount) break;
        if (raw == c + 1) p[2 + 2 * k]++;
        else { if (++k >= nr) { k--; break; } p[1 + 2 * k] = raw; p[2 + 2 * k] = 1; }
    }
    p[0] = k + 1;
    e->runs = p;
    return X2F_OK;
}

/* where sector fsec of file e (counted from its start) lives on the volume: *run sectors from *real (at most want); *run = 0:
 * past its real clusters */
static int file_map(x2f_t *x, x2f_rec *e, uint32_t fsec, uint32_t want, uint32_t *real, uint32_t *run) {
    uint32_t ralloc = e->nreal << x->rshift, rm = ((uint32_t)1 << x->rshift) - 1, j, k;
    int r;
    *run = 0;
    if (fsec >= ralloc || !want) return X2F_OK;
    if (want > ralloc - fsec) want = ralloc - fsec;
    if (e->nofat) { *real = x->v->heap_lba + ((e->rfirst - 2) << x->rshift) + fsec; *run = want; return X2F_OK; }
    if (!e->runs && (r = file_runs(x, e)) != 0) return r;
    for (j = fsec >> x->rshift, k = 0; k < e->runs[0]; k++) {
        uint32_t len = e->runs[2 + 2 * k];
        if (j < len) {
            uint32_t left = ((len - j) << x->rshift) - (fsec & rm);
            *real = x->v->heap_lba + ((e->runs[1 + 2 * k] + j - 2) << x->rshift) + (fsec & rm);
            *run = want < left ? want : left;
            return X2F_OK;
        }
        j -= len;
    }
    return X2F_ERR_CORRUPT;                                  /* its chain ends early */
}

/* ---------------- public API ---------------- */

int x2f_open(x2f_t **out, exfat_vol *v, const x2f_mem *mem, uint32_t cache_bytes) {
    x2f_t *x;
    uint32_t cnt, budget, vshift, nvc = 0, F = 0, i, g0;
    int r;
    if (v->sector_size != SS) return X2F_ERR_UNSUPPORTED;
    uint32_t rbudget;
    budget = v->volume_sectors ? v->volume_sectors
                               : v->heap_lba + (v->cluster_count << v->cluster_shift);
    rbudget = budget;
    /* virtual cluster size: at most 32 KB, never larger than the real one; shrink until the volume
     * is big enough (>= 65600 clusters) to be recognised as FAT32 */
#ifndef X2F_MAX_VSHIFT
#define X2F_MAX_VSHIFT 5       /* hx_exfat: virtual clusters of at most 16 KB (was 32 KB): a 128-cluster block per listed directory wastes 2 MB, not 4 */
#endif
    vshift = v->cluster_shift < X2F_MAX_VSHIFT ? v->cluster_shift : X2F_MAX_VSHIFT;
#ifndef X2F_VEXTRA_CL
#define X2F_VEXTRA_CL 2097152u
#endif
    /* hx_audit exlimit: the virtual volume is larger than the stick by X2F_VEXTRA_CL clusters (16,384 folder blocks; 32 GB of
     * 16 KB clusters, 8 MB more virtual FAT). Virtual clusters are only names: listed files map to their real clusters and new
     * data goes to real free clusters (x2w), so the extra space only gives every listed folder's 128-cluster block somewhere to
     * go. It was the stick's free space alone (about 2 MB a folder): a nearly full stick ran out after a few hundred folders. */
#if X2F_VEXTRA_CL
    {   uint64_t b = (uint64_t)budget + ((uint64_t)X2F_VEXTRA_CL << vshift);
        budget = b > 0xFFFFF000ull ? 0xFFFFF000u : (uint32_t)b; }
#endif
    for (;;) {
        uint64_t vspc = (uint64_t)1 << vshift;
        nvc = (uint32_t)((budget - RESERVED) / vspc);
        for (i = 0; i < 4; i++) {                       /* converge: FAT size depends on cluster count */
            F = ((nvc + 2) * 4 + SS - 1) / SS;
            if ((uint64_t)RESERVED + 2 * (uint64_t)F > budget) { nvc = 0; break; }
            nvc = (uint32_t)((budget - RESERVED - 2 * (uint64_t)F) / vspc);
        }
        F = ((nvc + 2) * 4 + SS - 1) / SS;
        while (nvc > 0 && (uint64_t)RESERVED + 2 * (uint64_t)F + (uint64_t)nvc * vspc > budget) nvc--;
        if (nvc >= 65600u || vshift == 0) break;
        vshift--;
    }
    if (nvc < 65536u || nvc + 2 > 0x0FFFFFF0u) return X2F_ERR_UNSUPPORTED;
    x = (x2f_t *)mem->alloc(mem->ctx, (uint32_t)sizeof(*x));
    if (!x) return X2F_ERR_NOMEM;
    mset(x, 0, (uint32_t)sizeof(*x));
    x->v = v; x->mem = *mem;
    x->rshift = v->cluster_shift;
    x->spc_shift = vshift; x->spc = (uint32_t)1 << vshift; x->cs_shift = 9 + vshift;
    x->ccount = v->cluster_count;
    x->fend = nvc + 2;                                 /* hx_exfat: one arena [2, fend) */
    F = (x->fend * 4 + SS - 1) / SS;
    x->F = F;
    x->Sd = RESERVED + 2 * F;
    x->total = x->Sd + nvc * x->spc;
    x->cache_cap = cache_bytes;
    x->body_cap = X2F_BODY_CAP;                        /* hx_audit exlimit */
    x->volid = 0x58444A31u;
    x->c_g = NONE; x->cnt_g = NONE; x->rw_g = NONE;
    if (2 + 128 >= x->fend) { mem->release(mem->ctx, x); return X2F_ERR_UNSUPPORTED; }
    if (exfat_count_clusters(v, v->root_cluster, &cnt)) { mem->release(mem->ctx, x); return X2F_ERR_IO; }
    /* the root directory reserves as many VIRTUAL clusters as its real size needs */
    x->root_res = (uint32_t)((((uint64_t)(cnt ? cnt : 1) << (9 + v->cluster_shift)) + (((uint32_t)1 << x->cs_shift) - 1)) >> x->cs_shift);
    x->root_cut = x->root_res;
    if (2 + x->root_res + 128 > x->fend) { mem->release(mem->ctx, x); return X2F_ERR_UNSUPPORTED; }
    x->dnext = align_up(2 + x->root_res);
#ifdef X2F_VTEST_HIGH
    /* TEST ONLY: every folder's block past the stick's real end, to see whether the player reads there */
    if (rbudget > x->Sd) { uint32_t c = 2 + ((rbudget - x->Sd + x->spc - 1) >> x->spc_shift); if (align_up(c) + 128 < x->fend && align_up(c) > x->dnext) x->dnext = align_up(c); }
#endif
    (void)rbudget;
    r = gen_new(x, 2, v->root_cluster, 0, 0, 1, &g0);     /* generation 0: the root */
    if (r) { x2f_close(x); return r; }
    *out = x;
    return X2F_OK;
}

void x2f_close(x2f_t *x) {
    uint32_t i, k;
    if (!x) return;
    for (i = 0; i < x->nlc; i++) xfree(x, x->lc[i].buf);
    xfree(x, x->lc);
    for (i = 0; i < x->nhd; i++) {
        uint32_t n = held_n(x, x->hd[i].g);
        for (k = 0; k < n; k++) xfree(x, x->hd[i].r[k].runs);
        xfree(x, x->hd[i].r);
    }
    xfree(x, x->hd);
    for (i = 0; i < NRC; i++) xfree(x, x->rc[i].r.runs);
    for (i = 0; i < x->nbs; i++) xfree(x, x->bs[i]);
    xfree(x, x->bs);
    for (i = 0; i < x->ndvc; i++) xfree(x, x->dvc[i]);
    xfree(x, x->dvc);
    for (i = 0; i < x->gchn; i++) xfree(x, x->gch[i]);
    xfree(x, x->gch);
    x->mem.release(x->mem.ctx, x);
}

uint32_t x2f_total_sectors(const x2f_t *x) { return x->total; }
uint32_t x2f_data_start(const x2f_t *x) { return x->Sd; }       /* hx_exsave: first sector of the data region (the FATs end there) */
uint32_t x2f_total(const x2f_t *x) { return x->total; }

/* Writes: say whether virtual sector `lba` is the data of an existing file, and where the same bytes live on the real volume.
 * Returns the number of consecutive virtual sectors (1..n) that map to consecutive real sectors starting at *real_out
 * (volume-relative, like x2f_read uses), or 0 if the sector is NOT file data (reserved sectors, the FAT, directories,
 * free space, or the unused tail of a virtual cluster past the file's real allocation). Nothing is allocated or changed. */
uint32_t x2f_data_map(x2f_t *x, uint32_t lba, uint32_t n, uint32_t *real_out) {
    uint32_t rel, vc, off, left, run;
    x2f_loc L;
    x2f_rec *e;
    if (!n || lba < x->Sd || (uint64_t)lba + n > x->total) return 0;
    rel = lba - x->Sd; vc = (rel >> x->spc_shift) + 2; off = rel & (x->spc - 1);
    if (locate(x, vc, &L) != L_CHILD || L.dir || child(x, L.g, L.i, L.start, L.n, &e)) return 0;
    if (vc - L.start >= e->cut) return 0;
    left = ((L.start + e->cut - vc) << x->spc_shift) - off;
    if (file_map(x, e, ((vc - L.start) << x->spc_shift) + off, n < left ? n : left, real_out, &run)) return 0;
    return run;
}

int x2f_read(x2f_t *x, uint32_t lba, uint32_t n, void *vbuf) {
    uint8_t *buf = (uint8_t *)vbuf;
    if ((uint64_t)lba + n > x->total) return X2F_ERR_RANGE;
    while (n) {
        if (lba < RESERVED) {
            if (lba == 0 || lba == 6) synth_bpb(x, buf);
            else if (lba == 1 || lba == 7) synth_fsinfo(x, buf);
            else mset(buf, 0, SS);
            lba++; n--; buf += SS;
        } else if (lba < RESERVED + 2 * x->F) {
            uint32_t idx = lba - RESERVED;
            if (idx >= x->F) idx -= x->F;
            x->lerr = 0;
            synth_fat_sector(x, idx, buf);
            if (x->lerr) return -(int)x->lerr;                /* exlimit: a body could not be read again: fail, never a wrong FAT */
            x->n_fat++;
            lba++; n--; buf += SS;
        } else {
            uint32_t rel = lba - x->Sd, vc = (rel >> x->spc_shift) + 2, off = rel & (x->spc - 1), g, cut;
            x2f_loc L;
            int k, r;
            x->lerr = 0;
            k = locate(x, vc, &L);
            if (k == L_NONE && x->lerr) return -(int)x->lerr;  /* exlimit: as above */
            if (k == L_NONE) { mset(buf, 0, SS); lba++; n--; buf += SS; continue; }
            if (k == L_CHILD) {
                x2f_rec *h = held_of(x, L.g);
                cut = h ? h[L.i].cut : L.n;
            } else cut = x->root_cut;
            if (vc - L.start >= cut) { mset(buf, 0, SS); lba++; n--; buf += SS; continue; }   /* hx_exsave: no longer its own: zeros */
            if (L.dir) {                                     /* a folder's cluster: its listing */
                x2f_lst *G;
                uint32_t o = ((vc - L.start) << x->cs_shift) + off * SS;
                if (k == L_ROOT) g = 0;
                else if ((r = dir_gen(x, &L, &g)) != 0) return r;
                r = dir_generate(x, g, 0, &G);
                if (r == X2F_BIG) { r = dir_window(x, g, o / WIN, &G); o %= WIN; }   /* exlimit: a big folder, in windows */
                if (r != 0) return r;
                if (o < G->blen) mcpy(buf, G->buf + o, SS); else mset(buf, 0, SS);   /* past it: zeros (end of directory) */
                lba++; n--; buf += SS;
            } else {                                         /* file data */
                x2f_rec *e;
                uint32_t left, run, real;
                if ((r = child(x, L.g, L.i, L.start, L.n, &e)) != 0) return r;
                left = ((L.start + cut - vc) << x->spc_shift) - off;   /* sectors left in the part still the file's */
                if ((r = file_map(x, e, ((vc - L.start) << x->spc_shift) + off, n < left ? n : left, &real, &run)) != 0) return r;
                if (!run) { mset(buf, 0, SS); lba++; n--; buf += SS; continue; }   /* past its real clusters */
                if (exfat_read_sectors(x->v, real, run, buf)) return X2F_ERR_IO;
                x->n_data++;
                lba += run; n -= run; buf += run * SS;
            }
        }
    }
    return X2F_OK;
}

void x2f_set_record_cap(x2f_t *x, uint32_t bytes) { x->rec_cap = bytes; }
void x2f_set_body_cap(x2f_t *x, uint32_t bytes) { x->body_cap = bytes; }      /* hx_audit exlimit */
void x2f_body_stats(const x2f_t *x, uint32_t *resident, uint32_t *bytes, uint32_t *dropped, uint32_t *rebuilt, uint32_t *placed) {
    uint32_t k, n = 0;
    for (k = 0; k < x->nbs; k++) if (x->bs[k]) n++;
    *resident = n; *bytes = x->body_bytes; *dropped = x->n_drop; *rebuilt = x->n_rebuild; *placed = x->dnext;
}

void x2f_stats(const x2f_t *x, uint32_t *dirs, uint32_t *data, uint32_t *fat) {
    *dirs = x->n_dirgen; *data = x->n_data; *fat = x->n_fat;
}
void x2f_mem_stats(const x2f_t *x, uint32_t *gens, uint32_t *rec_bytes, uint32_t *cache_bytes, uint32_t *held) {
    *gens = x->ng; *rec_bytes = x->rec_bytes; *cache_bytes = x->cache_bytes; *held = x->nhd;
}

/* ---------------- hx_exsave: for the writer (x2w.c) ---------------- */

/* clusters the player now uses past the placement point (new files, new folders) are taken out of the arena, so a folder listed
 * later is never placed on them */
void x2f_claim(x2f_t *x, uint32_t c) {
    if (c >= x->dnext && c < x->fend) { uint32_t n = align_up(c + 1); x->dnext = n < x->fend ? n : x->fend; }
}
uint32_t x2f_fat_synth(x2f_t *x, uint32_t c) { return fat_value(x, c); }
uint32_t x2f_vshift(const x2f_t *x) { return x->spc_shift; }
uint32_t x2f_fend(const x2f_t *x) { return x->fend; }
uint32_t x2f_fat_sectors(const x2f_t *x) { return x->F; }

/* what virtual cluster c is, while it is still its file's or folder's (below its cut): a folder's (X2F_W_DIR: idx = the folder,
 * listed now if it never was), a file's (X2F_W_FILE), or neither (X2F_W_NONE); start, n: its clusters. X2F_W_ERR: a folder that
 * could not be listed. */
int x2f_where(x2f_t *x, uint32_t c, x2f_where_t *w) {
    x2f_loc L;
    int k = locate(x, c, &L);
    if (k == L_ROOT) {
        if (c - 2 >= x->root_cut) return X2F_W_NONE;
        w->idx = 0; w->start = 2; w->n = x->root_res;
        return X2F_W_DIR;
    }
    if (k != L_CHILD) return X2F_W_NONE;
    {
        x2f_rec *h = held_of(x, L.g);
        if (h && c - L.start >= h[L.i].cut) return X2F_W_NONE;
    }
    w->idx = 0; w->start = L.start; w->n = L.n;
    if (L.dir) {
        uint32_t g;
        if (dir_gen(x, &L, &g)) return X2F_W_ERR;
        w->idx = g;
        return X2F_W_DIR;
    }
    return X2F_W_FILE;
}
/* the exFAT first cluster of the listed file whose first virtual cluster is vfc (0: none, or it could not be read) */
uint32_t x2f_file_rfirst(x2f_t *x, uint32_t vfc) {
    x2f_loc L;
    x2f_rec *e;
    if (locate(x, vfc, &L) != L_CHILD || L.dir || L.start != vfc || child(x, L.g, L.i, L.start, L.n, &e)) return 0;
    return e->cut ? e->rfirst : 0;                           /* (cut from its first cluster: no longer the file's) */
}
/* cluster c and the ones after it in its file or folder are no longer that file's or folder's (its folder is held from now on) */
int x2f_cut(x2f_t *x, uint32_t c) {
    x2f_loc L;
    x2f_rec *h;
    int k = locate(x, c, &L), r;
    if (k == L_ROOT) { if (c - 2 < x->root_cut) x->root_cut = c - 2; return X2F_OK; }
    if (k != L_CHILD) return X2F_OK;
    if ((r = hold(x, L.g)) != 0) return r;
    if ((h = held_of(x, L.g)) != 0 && c - L.start < h[L.i].cut) h[L.i].cut = c - L.start;
    return X2F_OK;
}
/* the player's chain leaves after cluster c (or ends there): the clusters after c in its file or folder are no longer its own */
int x2f_cut_next(x2f_t *x, uint32_t c) {
    x2f_loc L;
    int k = locate(x, c, &L);
    if (k == L_NONE || c - L.start + 1 >= L.n) return X2F_OK;
    return x2f_cut(x, c + 1);
}
/* the listed file whose exFAT data starts at real cluster rfirst: only its first `keep` virtual clusters stay its data (the rest
 * lived in clusters the writer gave back) - none at all when the player's entry for it no longer starts at its first virtual
 * cluster vfc (the player rewrote the file elsewhere). keep = 0xFFFFFFFF: cut only in that case. The file's folder is held (the
 * writer holds a folder before it changes one of its entries). */
void x2f_cut_real(x2f_t *x, uint32_t rfirst, uint32_t vfc, uint32_t keep) {
    uint32_t i, k;
    for (i = 0; i < x->nhd; i++) {
        uint32_t n = held_n(x, x->hd[i].g);
        for (k = 0; k < n; k++) {
            x2f_rec *e = &x->hd[i].r[k];
            uint32_t kk = e->vstart == vfc ? keep : 0;
            if (!e->dir && e->rfirst == rfirst && kk < e->cut) e->cut = kk;
        }
    }
}
/* the exFAT folder behind listed folder i: first cluster, DataLength (root: 0, its FAT chain), contiguous, root */
int x2f_dir_info(x2f_t *x, uint32_t i, uint32_t *first, uint32_t *len, uint8_t *nofat, uint8_t *root) {
    x2f_body *B;
    int r;
    if (i >= x->ng) return X2F_ERR_RANGE;
    *root = i == 0;
    if (i == 0) { *first = x->v->root_cluster; *len = 0; *nofat = 0; return X2F_OK; }
    if ((r = gen_body(x, i, &B)) != 0) return r;          /* exlimit: may be read again */
    *first = B->xfirst; *len = B->xlen; *nofat = B->nofat;
    return X2F_OK;
}
/* the writer is about to change listed folder i on the stick: its children are kept as records, as they are now */
int x2f_dir_hold(x2f_t *x, uint32_t i) { return hold(x, i); }
/* keep folder i's listing as the player knows it, before the writer adds or removes one of its entries on the stick: a new
 * listing would place its files on other clusters. The kept listing counts as memory that stays. */
int x2f_dir_pin(x2f_t *x, uint32_t i) {
    x2f_lst *L;
    int r;
    if (i >= x->ng) return X2F_ERR_RANGE;
    if (XG(x, i).flags & G_PIN) return X2F_OK;
    if ((r = hold(x, i)) != 0 || (r = dir_generate(x, i, 1, &L)) != 0) return r;
    if (!rec_room(x, L->asz)) return X2F_ERR_NOMEM;
    x->cache_bytes -= L->asz; x->rec_bytes += L->asz;
    XG(x, i).flags |= G_PIN;
    return X2F_OK;
}
int x2f_dir_pinned(const x2f_t *x, uint32_t i) { return i < x->ng && (XG(x, i).flags & G_PIN); }
/* list folder i again on its next read (after the writer changed sizes or dates on the stick) */
void x2f_dir_refresh(x2f_t *x, uint32_t i) {
    uint32_t k;
    if (x->cnt_g == i) x->cnt_g = NONE;
    if (x->rw_g == i) x->rw_g = NONE;
    if (i >= x->ng || (XG(x, i).flags & G_PIN)) return;
    for (k = x->nlc; k-- > 0; ) if (x->lc[k].g == i && !(x->lc[k].w == NONE && (XG(x, i).flags & G_PIN))) lc_drop(x, k);   /* exlimit: every window */
}
uint32_t x2f_dir_parent(x2f_t *x, uint32_t i) {
    x2f_loc L;
    if (i == 0 || i >= x->ng || locate(x, XG(x, i).dv, &L) != L_CHILD) return NONE;
    return L.g;
}
void x2f_dir_setx(x2f_t *x, uint32_t i, uint32_t xlen, uint8_t nofat) {
    if (i && i < x->ng) {                                /* exlimit: a grown folder keeps its body for good */
        x2f_body *B;
        if (gen_body(x, i, &B) == 0) { B->xlen = xlen; B->nofat = nofat; XG(x, i).flags |= G_KEEP; }
    }
    if (x->c_g == i) x->c_g = NONE;
    if (x->rw_g == i) x->rw_g = NONE;
    if (x->cnt_g == i) x->cnt_g = NONE;
}

/* place everything (tests): every folder listed, breadth first */
int x2f_prefetch_all(x2f_t *x) {
    uint32_t g, i, s, v, dg, off, n;
    for (g = 0; g < x->ng; g++) {
        x2f_body *B;
        int e;
        if ((e = gen_body(x, g, &B)) != 0) return e;
        n = B->nch;
        for (i = 0, off = 0, s = XG(x, g).base; i < n; i++, s += v >> 1) {
            if ((e = gen_body(x, g, &B)) != 0) return e;     /* exlimit: dir_gen below may drop it; the list is the same again */
            off = (uint32_t)(vget(BPL(B) + off, &v) - BPL(B));
            if (v & 1) {
                x2f_loc L;
                int r;
                L.g = g; L.i = i; L.start = s; L.n = v >> 1; L.dir = 1;
                if ((r = dir_gen(x, &L, &dg)) != 0) return r;
            }
        }
    }
    return X2F_OK;
}
