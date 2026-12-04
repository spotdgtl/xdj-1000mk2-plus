/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 spotdgtl (XDJ-1000MK2 Plus), written December 2026.
 * See the LICENSE file in this folder. */
/* hx_exfat: the three compiler helpers the layer needs, for the bare sh-elf toolchain (no libgcc here; the community build
 * linked sh4-linux-gnu's libgcc). 64-bit shifts in 32-bit halves; the 12-byte block move is gcc's own
 * (libgcc/config/sh/lib1funcs.S, L_movmem_i4: movmemSI12_i4, which uses r0..r2 and returns with its delay slot). */
typedef unsigned long long u64;
typedef union { u64 v; struct { unsigned lo, hi; } w; } hx_dw;
u64 __ashldi3(u64 a, int b) {
    hx_dw u, r; u.v = a;
    if (b == 0) return a;
    if (b >= 32) { r.w.lo = 0; r.w.hi = u.w.lo << (b - 32); }
    else { r.w.lo = u.w.lo << b; r.w.hi = (u.w.hi << b) | (u.w.lo >> (32 - b)); }
    return r.v;
}
u64 __lshrdi3(u64 a, int b) {
    hx_dw u, r; u.v = a;
    if (b == 0) return a;
    if (b >= 32) { r.w.hi = 0; r.w.lo = u.w.hi >> (b - 32); }
    else { r.w.hi = u.w.hi >> b; r.w.lo = (u.w.lo >> b) | (u.w.hi << (32 - b)); }
    return r.v;
}
__asm__(".section .text.hx_movmem,\"ax\"\n.p2align 2\n.global ___movmemSI12_i4\n___movmemSI12_i4:\n"
        "  mov.l @r5,r0\n  mov.l @(4,r5),r1\n  mov.l @(8,r5),r2\n  mov.l r0,@r4\n  mov.l r1,@(4,r4)\n  rts\n  mov.l r2,@(8,r4)\n.text\n");
