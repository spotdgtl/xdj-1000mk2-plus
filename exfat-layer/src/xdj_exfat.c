/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 Audi Étoffe
 * Modified for XDJ-1000MK2 Plus by spotdgtl, November-December 2026: writes go to x2w so saves land on the exFAT stick; memory caps and speed read for the XDJ-1000MK2 Plus firmware.
 * See the LICENSE file in this folder. */
/*
 * xdj_exfat - firmware-side wrapper for the XDJ-1000MK2 (v1.45) disk I/O callback.
 *
 * Replaces the callback that attach_drive hands to ini_disk_sect. For every disk it forwards to the
 * original callback, except that when the volume turns out to be exFAT it answers reads from the
 * x2f layer (a virtual FAT32 volume) so the player's existing FAT driver can mount it, and hands its
 * writes to x2w, which makes them true on the exFAT stick (hx_exsave).
 *
 * Callback signature (read from the firmware): io(disk, cmd, lba, buf, count)
 *   cmd 1 = read, 2 = write, 5 = init (every attach), 7/8/10 = other; LBA is partition-relative
 *   (the original callback adds the partition start); count is the 5th argument (16-bit);
 *   return 0 on success.
 *
 * Firmware services are resolved by the linker (--defsym):
 *   fw_alloc(bytes) -> ptr | 0      fw_free(ptr)      fw_orig_io(disk, cmd, lba, buf, count)
 */
#include "x2w.h"

extern void *fw_alloc(unsigned bytes);
extern void  fw_free(void *p);
extern int   fw_orig_io(void *disk, int cmd, unsigned lba, void *buf, unsigned count);

#ifdef XDJ_TEST
extern unsigned long xdj_test_disk_base;
#define DISK_BASE xdj_test_disk_base
#else
#define DISK_BASE 0x0B0F9224ul   /* per-disk records, as used by attach_drive */
#endif
#define DISK_STRIDE 0x1E8ul

/* Diagnostics: the firmware keeps its version text ("1.47.") in RAM; this wrapper overwrites the last two
 * characters with a status letter and a hex digit so the state can be read on the player's version screen.
 * Letters, in order of progress:  I attach seen   P ordinary (non-exFAT) volume   X exFAT found, mount failed
 * U exFAT found, virtual volume could not be built   A virtual volume active   B FAT driver is reading the
 * FAT   C a directory was listed   D file data was read   E an error was returned (digit = error code).
 * The digit after A/B/C/D is the number of directories generated (0-F); after X/U/E it is the error code. */
#ifdef XDJ_TEST
extern char *xdj_test_ver;
#define VER_PTR xdj_test_ver
#define DATE_PTR (xdj_test_ver + 8)
#else
#if defined(XDJ_QUIET) && !defined(XDJ_DIAGVER)   /* hx_exfat: XDJ_DIAGVER keeps the status letters in a quiet build */
static char g_vdummy[4];                 /* release build: the diagnostic status writes go to an unused buffer */
#define VER_PTR g_vdummy
#else
#define VER_PTR ((char *)0x08000740u)
#endif
#endif
static const char DIAG_ORDER[] = "IRQNPXULAFGBCDE";
static int diag_rank(char c) { int i; for (i = 0; DIAG_ORDER[i]; i++) if (DIAG_ORDER[i] == c) return i; return -1; }
static char hexd(unsigned v) { v &= 15; return (char)(v < 10 ? '0' + v : 'A' + v - 10); }
static void diag_force(char letter, unsigned code) { VER_PTR[2] = letter; VER_PTR[3] = hexd(code); }
static void diag_raise(char letter, unsigned code) {
    if (diag_rank(letter) > diag_rank(VER_PTR[2])) diag_force(letter, code);
}
#define NDISK 4

/* generated-directory cache budget. hx_exfat: was 1 MB; the player's heap had about 500 KB free at attach (emulator, 4 KB blocks),
 * and with 1 MB the cache ran it out: reads failed with NOMEM and every track load was E-8302. */
#ifndef DIR_CACHE_BYTES
#define DIR_CACHE_BYTES (64u * 1024u)
#endif

#define MODE_UNKNOWN 0
#define MODE_PASS    1
#define MODE_EXFAT   2

typedef struct {
    int mode;
    int tries;                 /* own sector-0 reads attempted */
    void *disk;                /* the firmware's disk record */
    uint32_t start;            /* absolute LBA of the exFAT volume on the device */
    exfat_vol vol;
    uint8_t sbuf[512];
    uint8_t fbuf[512];
    x2f_t *x;
    x2w_t *w;                  /* hx_exsave: the writer (replaces exrc2's RAM overlay and write journal) */
} dstate;

/* static state: no heap allocation is needed to start looking at a stick (initialised to zero in the image) */
static dstate *g_ds[NDISK];    /* per-drive state: allocated from the player's heap the first time a drive attaches (keeps the firmware's free space for code) */
static unsigned g_reads;       /* diagnostic: read commands seen since the last attach (saturates at 15) */
static unsigned g_served;      /* diagnostic: reads served from the virtual volume since the attach (saturates at 15) */
static unsigned g_last_err;    /* diagnostic: error code of the last failed read */
static int g_last_cmd, g_last_ret;   /* diagnostic: the last command (not init) the player sent, and what we returned */
static unsigned g_ready;       /* == READY_MAGIC once g_dstate has been cleared */
#ifdef XDJ_HEAPPROBE
unsigned g_heap_min, g_heap_min_layer, g_heap_last, g_dbg_n;   /* diagnostic: least free 4 KB blocks seen at a read, the layer's use then */
unsigned g_heap_blocks, g_heap_big;   /* diagnostic: 4 KB blocks the heap gave at attach; whether 64 KB in one piece worked */
#endif
#define READY_MAGIC 0x600DF00Du

/* The state lives in the 0xFF padding of the firmware image, so its initial contents are NOT zero.
 * Clear it at run time, once, before anything looks at it. */
static void init_state_once(void) {
    unsigned i;
    if (g_ready == READY_MAGIC) return;
    for (i = 0; i < NDISK; i++) g_ds[i] = 0;
    g_reads = 0;
    g_served = 0;
    g_ready = READY_MAGIC;
}
static dstate *get_state(int idx) {
    dstate *st;
    init_state_once();
    if (idx < 0 || idx >= NDISK) return 0;
    st = g_ds[idx];
    if (!st) {
        unsigned char *q; unsigned long n = sizeof(dstate);
        st = (dstate *)fw_alloc((unsigned)n);
        if (!st) return 0;
        for (q = (unsigned char *)st; n--; ) *q++ = 0;
        g_ds[idx] = st;
    }
    return st;
}

#ifndef XDJ_TEST
/* the compiler may emit calls to these for struct copies; the firmware blob has no libc */
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) {
    unsigned char *a = (unsigned char *)d; const unsigned char *b = (const unsigned char *)s;
    while (n--) *a++ = *b++;
    return d;
}
void *memset(void *d, int c, __SIZE_TYPE__ n) {
    unsigned char *a = (unsigned char *)d;
    while (n--) *a++ = (unsigned char)c;
    return d;
}
#endif

/* ---- writes (hx_exsave) -------------------------------------------------------------------------------------------
 * The player believes it is writing to a FAT32 drive; x2w turns each write into the same change on the exFAT stick: data in
 * place, new sizes, new files and folders, deletes, dates (see x2w.c). Exrc2 kept everything but same-size saves in RAM and
 * undid saves that changed a file's size; the hot cue save grows ANLZ0000.DAT/.EXT, so new cues were lost at the next insert. */
static uint32_t disk44(void *disk);
static unsigned g_wr_ok, g_wr_bad;     /* diagnostic: write commands that worked / failed (saturate at 9) */
static int vol_write(void *ctx, uint32_t real, uint32_t n, const void *buf) {
    dstate *st = (dstate *)ctx;
    return fw_orig_io(st->disk, 2, real + st->start - disk44(st->disk), (void *)buf, n) == 0 ? 0 : -1;
}
static int do_write(dstate *st, uint32_t lba, uint32_t count, const uint8_t *buf) {
    int r = st->w ? x2w_write(st->w, lba, count, buf) : -1;
    if (r) { if (g_wr_bad < 9) g_wr_bad++; } else if (g_wr_ok < 9) g_wr_ok++;
    VER_PTR[2] = (char)('0' + g_wr_ok); VER_PTR[3] = (char)('0' + g_wr_bad);
    return r ? -1 : 0;
}

static uint32_t g_heap_used;           /* (defined with the allocator below) */
#ifdef XDJ_DBGWORDS
unsigned g_dbg[12];   /* diagnostic: reads, last lba, last count, max lba, n_fat, n_dirgen, n_data, total, errors, last err, writes, cmds */
#endif
static int serve(dstate *st, unsigned lba, unsigned count, void *buf) {
    unsigned dirs, data, fat;
    int r = st->w ? x2w_read(st->w, lba, count, buf) : x2f_read(st->x, lba, count, buf);
#ifdef XDJ_HEAPPROBE
    if ((g_dbg_n++ & 511) == 0) {        /* every 512th read: free 4 KB blocks now (min kept), and the layer's own use */
        void *head = 0, *p; unsigned nb = 0;
        while (nb < 8192 && (p = fw_alloc(4096)) != 0) { *(void **)p = head; head = p; nb++; }
        while (head) { p = *(void **)head; fw_free(head); head = p; }
        if (nb < g_heap_min || !g_heap_min) { g_heap_min = nb; g_heap_min_layer = g_heap_used; }
        g_heap_last = nb;
    }
#endif
#ifdef XDJ_DBGWORDS
    g_dbg[0]++; g_dbg[1] = lba; g_dbg[2] = count; if (lba > g_dbg[3]) g_dbg[3] = lba; g_dbg[7] = x2f_total(st->x);
    if (r != X2F_OK) { g_dbg[8]++; g_dbg[9] = (unsigned)-r; }
    x2f_stats(st->x, &g_dbg[5], &g_dbg[6], &g_dbg[4]);
#endif
    if (r != X2F_OK) { g_last_err = (unsigned)-r; diag_raise('E', (unsigned)-r); return -1; }
    if (g_served < 15) g_served++;
    x2f_stats(st->x, &dirs, &data, &fat);
    if (data) diag_raise('D', dirs);
    else if (dirs) diag_raise('C', dirs);
    else if (fat) diag_raise('B', g_served);
    else {
        /* the player has only read the reserved area so far. Digits only (never confused with the progress letters):
         * [2] = 2 * min(reads served so far, 4) + (1 if the LAST read was more than one sector)
         * [3] = start LBA of the LAST read: 0-7 exact, 8 = LBA 8-31, 9 = LBA 32 or more */
        VER_PTR[2] = (char)('0' + (g_served < 4 ? g_served : 4) * 2 + (count > 1 ? 1 : 0));
        VER_PTR[3] = (char)('0' + (lba < 8 ? lba : lba < 32 ? 8 : 9));
    }
    if (diag_rank(VER_PTR[2]) == diag_rank('B')) VER_PTR[3] = hexd(g_served);
    else if (diag_rank(VER_PTR[2]) >= diag_rank('C') && diag_rank(VER_PTR[2]) <= diag_rank('D')) VER_PTR[3] = hexd(dirs);
    return 0;
}

/* hx_exfat: the layer's records and folder cache share the player's own heap (about 500 KB free when a stick attaches, in
 * the emulator). They are held to LAYER_HEAP_MAX in all, so a large library can never starve the player: past it, only a
 * folder opened for the first time fails to load (its tracks show an error) until the stick is inserted again. */
#ifndef LAYER_HEAP_MAX
#define LAYER_HEAP_MAX (256u * 1024u)
#endif
#ifndef WRITER_ROOM
#define WRITER_ROOM (40u * 1024u)        /* hx_exsave: kept for x2w (its state ~7 KB, RAM sectors in pools of 16 KB, tables) */
#endif
static uint32_t g_heap_used;
/* hx_audit exlimit: a second store for the layer, used only once the player's heap share (LAYER_HEAP_MAX) is full or the heap
 * says no: 79,648 B of RAM in the image that nothing uses, between the artist cache LAW and the 8 px font TF8 in the hidden pads
 * of stock's PERFORM panel (build.py; checked against each build's map by exlimit/tests/arena_check.py). Zero in the image.
 * Heap first, so the player's heap is never squeezed more than before, and update mode (which lists only the stick's top
 * folder) never comes here. First fit over the blocks in address order, a free block merged with the free blocks after it as
 * the search passes; 8-byte header (size with the header, 1 = in use). */
#ifndef ARENA_LO
#define ARENA_LO 0x0878C570u
#define ARENA_HI 0x0879FC90u
#endif
#ifdef XDJ_TEST
static uint32_t g_test_arena[(ARENA_HI - ARENA_LO) / 4];
#define A_LO ((uint8_t *)g_test_arena)
#else
#define A_LO ((uint8_t *)ARENA_LO)
#endif
#define A_N (ARENA_HI - ARENA_LO)
#define A_IN(p) ((uint8_t *)(p) >= A_LO && (uint8_t *)(p) < A_LO + A_N)
static uint32_t g_arena_used, g_arena_on;
static void *a_alloc(uint32_t n) {
    uint32_t need = (n + 8 + 7) & ~7u, off = 0;
    if (!g_arena_on) { ((uint32_t *)A_LO)[0] = A_N; ((uint32_t *)A_LO)[1] = 0; g_arena_on = 1; }
    if (n > A_N) return 0;
    while (off < A_N) {
        uint32_t *h = (uint32_t *)(A_LO + off), sz = h[0];
        if (!h[1]) {
            while (off + sz < A_N && !((uint32_t *)(A_LO + off + sz))[1]) sz += ((uint32_t *)(A_LO + off + sz))[0];
            h[0] = sz;
            if (sz >= need) {
                if (sz - need >= 16) { uint32_t *t = (uint32_t *)(A_LO + off + need); t[0] = sz - need; t[1] = 0; h[0] = need; }
                h[1] = 1; g_arena_used += h[0];
                return h + 2;
            }
        }
        off += sz;
    }
    return 0;
}
static void m_free_ctx(void *ctx, void *p) {
    (void)ctx;
    if (!p) return;
    if (A_IN(p)) { uint32_t *h = (uint32_t *)p - 2; h[1] = 0; g_arena_used -= h[0]; return; }
    { uint32_t *h = (uint32_t *)p - 2; g_heap_used -= h[0]; fw_free(h); }
}
static void *m_alloc_ctx(void *ctx, uint32_t n) {
    uint32_t *h = 0;
    (void)ctx;
    if (n <= LAYER_HEAP_MAX && g_heap_used + n + 8 <= LAYER_HEAP_MAX) h = (uint32_t *)fw_alloc(n + 8);
    if (!h) return a_alloc(n);
    h[0] = n + 8; g_heap_used += n + 8;
    return h + 2;
}
/* the firmware's callback adds the record's partition start (disk[44]) to every LBA; that value is NOT stable during
 * an attach (ct_mount_disk resets it to 0), so every device access here is expressed as an absolute LBA and the
 * relative LBA is recomputed from the live disk[44] at the moment of the call. */
static uint32_t disk44(void *disk) { return *(volatile uint32_t *)((char *)disk + 44); }
static int rd_abs(void *disk, uint32_t abs, void *buf) {
    return fw_orig_io(disk, 1, abs - disk44(disk), buf, 1) == 0 ? 0 : -1;
}
static int vol_read(void *ctx, uint32_t lba, uint32_t n, void *buf) {
    dstate *st = (dstate *)ctx;
    return fw_orig_io(st->disk, 1, lba + st->start - disk44(st->disk), buf, n) == 0 ? 0 : -1;
}

static int disk_index_of(void *disk);

static void reset_state(dstate *st) {
    if (st->w) x2w_close(st->w);
    if (st->x) x2f_close(st->x);
    st->w = 0; st->x = 0; st->mode = MODE_UNKNOWN; st->tries = 0;
}

static int same8(const uint8_t *a, const char *b) { unsigned i; for (i = 0; i < 8; i++) if (a[i] != (uint8_t)b[i]) return 0; return 1; }
/* Hook for the attach routine's call to fs_get_partition (0x093A4A8C): shows how far the attach gets, even for a stick
 * that never reaches xdj_io. "F" + partition count (hex), or "FE" if the function failed. A later "I"/"P"/"A" status replaces it. */
#if !defined(XDJ_TEST) && !defined(XDJ_QUIET)
/* Breadcrumbs from the USB mass-storage stack's own debug messages: every message goes through one print function
 * (0x0926B064, all arguments on the stack, the format string on top). The literal pointing at it, inside the USB code,
 * is redirected to xdj_pf, which records which known message was printed and then jumps to the real function. */
static unsigned g_pf_seen;
static const struct { unsigned short lo; char c, d; } PFTAB[] = {
    {0xEE38,'G','1'},{0xEEE8,'G','2'},{0xEF54,'G','3'},{0xEFB0,'G','4'},{0xEFE0,'G','5'},{0xF00C,'G','6'},{0xF350,'U','4'}
};
void xdj_pf_note(const char *fmt) {
    unsigned a = (unsigned)fmt & 0x1FFFFFFFu, i;
    g_pf_seen = 1;
    if ((a >> 16) != 0x0808) return;
    /* mount-stage failures (refresh_cache failed = K, ct_mount_disk failed = T): if the last request to us had FAILED show
     * Z + our read error code (last request was a read) or Y + the command number; otherwise letter + reads served */
    if ((a & 0xFFFF) == 0xF040 || (a & 0xFFFF) == 0xF068) {
        if (g_last_ret != 0) {
            if (g_last_cmd == 1) { VER_PTR[2] = 'Z'; VER_PTR[3] = hexd(g_last_err); }
            else { VER_PTR[2] = 'Y'; VER_PTR[3] = hexd((unsigned)g_last_cmd); }
        } else {
            VER_PTR[2] = (a & 0xFFFF) == 0xF040 ? 'K' : 'T'; VER_PTR[3] = hexd(g_served);
        }
        return;
    }
    for (i = 0; i < sizeof PFTAB / sizeof PFTAB[0]; i++)
        if (PFTAB[i].lo == (a & 0xFFFF)) { VER_PTR[2] = PFTAB[i].c; VER_PTR[3] = PFTAB[i].d; return; }
}
__asm__(
    ".section .text.xdj_pf,\"ax\"\n.align 2\n.global xdj_pf\nxdj_pf:\n"
    "  sts.l pr,@-r15\n"
    "  mov.l @(4,r15),r4\n"
    "  mov.l 1f,r1\n"
    "  jsr @r1\n"
    "  nop\n"
    "  lds.l @r15+,pr\n"
    "  mov.l 2f,r1\n"
    "  jmp @r1\n"
    "  nop\n"
    "  .align 2\n"
    "1: .long xdj_pf_note\n"
    "2: .long 0x0926B064\n"
    ".text\n");
#else
#define g_pf_seen 0
#endif

static uint32_t le32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* is there an exFAT boot sector at absolute LBA `abs`? (uses sbuf as scratch; on success the sector is copied to fbuf) */
static int try_start(dstate *st, uint32_t abs) {
    if (rd_abs(st->disk, abs, st->sbuf) != 0) return 0;
    if (!exfat_probe(st->sbuf, 512)) return 0;
    memcpy(st->fbuf, st->sbuf, 512);
    st->start = abs;
    return 1;
}

/* fbuf holds absolute sector 0. Look for an exFAT partition in an MBR or GPT. Returns 1 if found (st->start set);
 * *kind = 1 if an MBR was examined, 2 if a GPT was. */
static int find_partition(dstate *st, unsigned *kind) {
    uint8_t *b = st->fbuf;
    int i, gpt = 0;
    if (b[510] != 0x55 || b[511] != 0xAA) return 0;
    if (b[0] == 0xEB || b[0] == 0xE9) {              /* jump + printable OEM name = a volume boot sector (FAT32/NTFS/...), not an MBR */
        for (i = 3; i < 11 && b[i] >= 0x20 && b[i] < 0x7F; i++) {}
        if (i == 11) return 0;
    }
    *kind = 1;
    for (i = 0; i < 4; i++) {
        const uint8_t *e = b + 446 + 16 * i;
        uint32_t s = le32(e + 8), n = le32(e + 12);
        if ((e[0] & 0x7F) != 0) continue;             /* boot flag must be 0x00 or 0x80 */
        if (e[4] == 0xEE) { gpt = 1; continue; }
        if (e[4] == 0 || e[4] == 0x05 || e[4] == 0x0F || e[4] == 0x85 || s == 0 || n == 0) continue;
        if (try_start(st, s)) return 1;
    }
    if (gpt) {
        uint32_t elba, ecount, esz, k;
        *kind = 2;
        if (rd_abs(st->disk, 1, st->sbuf) != 0) return 0;
        if (!same8(st->sbuf, "EFI PART")) return 0;
        elba = le32(st->sbuf + 72); ecount = le32(st->sbuf + 80); esz = le32(st->sbuf + 84);
        if (le32(st->sbuf + 76) != 0 || esz < 128 || esz > 512 || (esz & 7)) return 0;
        if (ecount > 32) ecount = 32;
        for (k = 0; k < ecount; k++) {
            const uint8_t *e;
            uint32_t off = k * esz, s, j, nz = 0;
            if (rd_abs(st->disk, elba + off / 512, st->fbuf) != 0) return 0;
            e = st->fbuf + (off % 512);
            for (j = 0; j < 16; j++) nz |= e[j];
            s = le32(e + 32);
            if (!nz || s == 0 || le32(e + 36) != 0) continue;
            if (try_start(st, s)) return 1;
            /* try_start left the entry sector in fbuf intact on failure */
        }
    }
    return 0;
}

/* first read of any kind on a disk: look at the real device ourselves and decide */
static void probe(dstate *st, void *disk) {
    x2f_mem mem;
    int r;
    unsigned kind = 0, how = 0;
    diag_raise('Q', 0);
    st->tries++;
    st->disk = disk;
    r = fw_orig_io(disk, 1, 0, st->fbuf, 1);       /* the sector at the player's current partition start */
    if (r != 0) {                                   /* could not read: retry a few times */
        diag_raise('N', (unsigned)(r < 0 ? -r : r));
        if (st->tries >= 4) st->mode = MODE_PASS;
        return;
    }
    st->mode = MODE_PASS;
    if (exfat_probe(st->fbuf, 512)) {
        st->start = disk44(disk);
    } else {
        /* the player's partition start may be 0 right now (ct_mount_disk resets it): find the partition ourselves */
        if (disk44(disk) != 0 && rd_abs(disk, 0, st->fbuf) != 0) { diag_raise('P', 0 | (g_pf_seen ? 4 : 0)); return; }
        if (exfat_probe(st->fbuf, 512)) {              /* absolute sector 0 is itself the exFAT boot sector (no partition table) */
            st->start = 0;
        } else {
            if (!find_partition(st, &kind)) { diag_raise('P', kind | (g_pf_seen ? 4 : 0)); return; }
            how = kind;
        }
    }
    mem.alloc = m_alloc_ctx; mem.release = m_free_ctx; mem.ctx = 0;
#ifdef XDJ_HEAPPROBE
    {   /* diagnostic only: how many 4 KB blocks the heap gives right now, then all freed again */
        void *head = 0, *p;
        unsigned nb = 0;
        while (nb < 8192 && (p = fw_alloc(4096)) != 0) { *(void **)p = head; head = p; nb++; }
        g_heap_blocks = nb;
        while (head) { p = *(void **)head; fw_free(head); head = p; }
        {   unsigned kb;                      /* largest single block, in KB (4 KB steps from 4 MB down) */
            for (kb = 4096; kb >= 4; kb = kb > 64 ? kb / 2 : kb - 4) { p = fw_alloc(kb * 1024u); if (p) { fw_free(p); break; } }
            g_heap_big = kb;
        }
    }
#endif
    r = exfat_mount(&st->vol, vol_read, st, 0, st->sbuf, st->fbuf, sizeof st->sbuf);
    if (r != EXFAT_OK) { diag_raise('X', (unsigned)-r); return; }
    r = x2f_open(&st->x, &st->vol, &mem, DIR_CACHE_BYTES);
    if (r != X2F_OK) { st->x = 0; diag_raise('U', (unsigned)-r); return; }
    x2f_set_record_cap(st->x, LAYER_HEAP_MAX + A_N - WRITER_ROOM - 16u * 1024u);   /* records get what the cache / largest listing leave;
                                                                              * the writer's room and 16 KB slack stay free */
    if (x2w_open(&st->w, st->x, &st->vol, &mem, vol_write, st) != X2F_OK) st->w = 0;   /* no writer: reads only, writes fail */
    /* hx_exfat: place every folder and file now. The player reads the whole FAT at mount (its free-space count) and keeps
     * FAT sectors; with lazy placement those sectors said "free" for files placed later, and their chains broke
     * (E-8302 in the emulator). Folder contents still live in the capped cache; only the placement records stay.
     * NOT built by default: the E-8302 turned out to be the cache running the heap out, the player does follow chains it
     * reads later, and placing a 20,000-file stick at once needs about 1 MB of records. x2f_claim (from the writer) covers
     * the one case where lazy placement mattered (the player's own new files). */
#ifdef XDJ_PREFETCH
    r = x2f_prefetch_all(st->x);
    if (r != X2F_OK) diag_raise('L', (unsigned)-r);
#endif
    st->mode = MODE_EXFAT;
    diag_raise('A', how);
}

#ifdef XDJ_TEST
#define VIEW_MASK(x) (x)
#else
#define VIEW_MASK(x) ((x) & 0x1FFFFFFFul)     /* the same RAM can be addressed through P0/P1/P2/P3 */
#endif
static int disk_index_of(void *disk) {
    unsigned long i;
    for (i = 0; i < NDISK; i++)
        if (VIEW_MASK((unsigned long)disk) == VIEW_MASK(DISK_BASE + i * DISK_STRIDE)) return (int)i;
    return -1;
}

static int xdj_io_inner(void *disk, int cmd, unsigned lba, void *buf, unsigned count) {
    int idx = disk_index_of(disk);
    dstate *st;
    if (idx < 0) return fw_orig_io(disk, cmd, lba, buf, count);
    st = get_state(idx);
    if (!st) return fw_orig_io(disk, cmd, lba, buf, count);     /* no memory for our state: behave as the stock firmware */

    if (cmd == 5) {                              /* new attach: forget everything about this disk */
        reset_state(st);
        g_reads = 0;
        g_served = 0;
        g_wr_ok = 0; g_wr_bad = 0;
        diag_force('I', 0);
        return fw_orig_io(disk, cmd, lba, buf, count);
    }
    if (cmd == 1) {
        count &= 0xFFFF;
        if (g_reads < 15) g_reads++;
        if (diag_rank(VER_PTR[2]) <= diag_rank('R')) diag_force('R', g_reads);
        if (st->mode == MODE_UNKNOWN) probe(st, disk);
        if (st->mode == MODE_EXFAT) return serve(st, lba, count, buf);
        return fw_orig_io(disk, cmd, lba, buf, count);
    }
    if (cmd == 2) {
        if (st->mode == MODE_UNKNOWN) probe(st, disk);
        if (st->mode == MODE_EXFAT) return do_write(st, lba, count & 0xFFFF, (const uint8_t *)buf);
    }
    return fw_orig_io(disk, cmd, lba, buf, count);
}

/* hx_audit x-1: stock's compiler keeps MACH / MACL across calls, GCC does not: an entry point stock calls saves and restores them */
#ifdef XDJ_TEST
#define SAVE_MAC
#define REST_MAC
#else
#define SAVE_MAC unsigned long ml_, mh_; __asm__ volatile("sts macl,%0\n\tsts mach,%1" : "=r"(ml_), "=r"(mh_))
#define REST_MAC __asm__ volatile("lds %0,macl\n\tlds %1,mach" : : "r"(ml_), "r"(mh_))
#endif
int xdj_io(void *disk, int cmd, unsigned lba, void *buf, unsigned count) {
    int r; SAVE_MAC;
    r = xdj_io_inner(disk, cmd, lba, buf, count);
    if (cmd != 5) { g_last_cmd = cmd; g_last_ret = r; }
    REST_MAC;
    return r;
}

/* hx_audit exlimit: stock's USB speed check (0x09281A88, run at mount) reads 64 sectors at LBA 0 and 64 sectors at (the volume's
 * total from its boot sector - 64) straight from the USB layer. The virtual FAT32 volume is now larger than the stick, so that
 * second read lands past the device's end; it fails and the USB layer retries it about 1,000 times (about 60 s in the emulator)
 * before mounting goes on. For a disk this layer serves as exFAT, the read is moved back to the last 64 sectors of the exFAT
 * volume (always on the stick). Every other disk, and the speed check's first read, go to stock unchanged.
 * Installed by mk_audit.sh on literal 0x09281C70, which only the speed check's two reads use. Kept in xdj_io's section so
 * --gc-sections keeps it. */
#ifndef XDJ_TEST
#define ORIG_DREAD ((int (*)(void *, void *, unsigned, unsigned))0x092825EC)   /* direct USB read: dev, buf, absolute LBA, count */
#define DISK_DEV 0x24ul                                                       /* disk record -> its USB device */
__attribute__((section(".text.xdj_io")))
int xdj_speed_read(void *dev, void *buf, unsigned lba, unsigned count) {
    unsigned long i; SAVE_MAC;
    for (i = 0; i < NDISK; i++) {
        dstate *st = g_ds[i];
        if (st && g_ready == READY_MAGIC && st->mode == MODE_EXFAT
            && VIEW_MASK(*(volatile unsigned long *)(DISK_BASE + i * DISK_STRIDE + DISK_DEV)) == VIEW_MASK((unsigned long)dev)) {
            unsigned end = st->start + st->vol.volume_sectors;
            if (count <= end && lba > end - count) lba = end - count;
            break;
        }
    }
    REST_MAC;
    return ORIG_DREAD(dev, buf, lba, count);
}
#endif

#ifdef XDJ_TEST
int xdj_test_wstats(int idx, uint32_t *out) {   /* the writer's counters (x2w_stat, in order); returns how many */
    const x2w_stat *s;
    if (idx < 0 || idx >= NDISK || !g_ds[idx] || !g_ds[idx]->w) return -1;
    s = x2w_stats(g_ds[idx]->w);
    memcpy(out, s, sizeof *s);
    return (int)(sizeof *s / 4);
}
unsigned xdj_test_last_err(void) { return g_last_err; }
unsigned xdj_test_arena_used(void) { return g_arena_used; }
int xdj_test_xstats(int idx, uint32_t *out) {   /* hx_audit exlimit: gens, rec bytes, cache bytes, held; bodies resident, bytes,
                                                * dropped, read again; virtual clusters placed (the bump pointer) */
    if (idx < 0 || idx >= NDISK || !g_ds[idx] || !g_ds[idx]->x) return -1;
    x2f_mem_stats(g_ds[idx]->x, out, out + 1, out + 2, out + 3);
    x2f_body_stats(g_ds[idx]->x, out + 4, out + 5, out + 6, out + 7, out + 8);
    return 9;
}
void xdj_test_body_cap(int idx, uint32_t bytes) { if (idx >= 0 && idx < NDISK && g_ds[idx] && g_ds[idx]->x) x2f_set_body_cap(g_ds[idx]->x, bytes); }
int xdj_test_prefetch(int idx) {
    return (idx >= 0 && idx < NDISK && g_ds[idx] && g_ds[idx]->x) ? x2f_prefetch_all(g_ds[idx]->x) : -1;
}
#endif

/* Hook for the media-identify routine (0xA9281416, run by command 7 / ct_mount_disk). It reads ABSOLUTE sector 0 of the stick
 * straight from the USB layer - bypassing the I/O callback - and passes it to the partition/filesystem classifier
 * (0x093A52D2), which only recognises FAT. For a stick the layer has mounted as exFAT, hand the classifier the virtual FAT32
 * boot sector instead of the real exFAT boot sector / MBR. */
#ifdef XDJ_TEST
extern int xdj_test_parse(void *disk, void *buf);
#define ORIG_PARSE1 xdj_test_parse
#define ORIG_PARSE2 xdj_test_parse
#define ORIG_PARSE3 xdj_test_parse
#else
#define ORIG_PARSE1 ((int (*)(void *, void *))0x093A52D2)   /* sector 0 -> partition table / FAT detect */
#define ORIG_PARSE2 ((int (*)(void *, void *))0x093A503C)   /* boot sector at the partition start */
#define ORIG_PARSE3 ((int (*)(void *, void *))0x093A5008)   /* sector at start + disk[54] (the FSInfo sector) */
#endif
/* the identify routine reads three real sectors straight from the USB layer; for an exFAT disk replace each with the matching
 * sector of the virtual FAT32 volume (rel = partition-relative LBA) before the classifier looks at it */
static void ident_sub(void *disk, void *buf, unsigned rel) {
    int idx; SAVE_MAC;      /* hx_audit x-1: covers xdj_ident / 2 / 3, which only jump on to stock after this */
    idx = disk_index_of(disk);
    if (idx >= 0) {
        dstate *st = get_state(idx);
        if (st) {
            if (st->mode == MODE_UNKNOWN) probe(st, disk);
            if (st->mode == MODE_EXFAT) { if (st->w) x2w_read(st->w, rel, 1, buf); else x2f_read(st->x, rel, 1, buf); }
        }
    }
    REST_MAC;
}
int xdj_ident(void *disk, void *buf)  { ident_sub(disk, buf, 0); return ORIG_PARSE1(disk, buf); }
int xdj_ident2(void *disk, void *buf) { ident_sub(disk, buf, 0); return ORIG_PARSE2(disk, buf); }
int xdj_ident3(void *disk, void *buf) { ident_sub(disk, buf, *(volatile uint16_t *)((char *)disk + 54)); return ORIG_PARSE3(disk, buf); }
