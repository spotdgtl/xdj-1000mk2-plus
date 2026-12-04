#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
# Copyright (C) 2026 Audi Étoffe
# Modified for XDJ-1000MK2 Plus by spotdgtl, December 2026 (see the docstring below).
# See the LICENSE file in this folder.
"""
hx_exfat build_frag_plus.py - Audi Etoffe's build_fragments.py (GPL-2.0-only), changed for the XDJ-1000MK2 Plus build:
  * the base is an UNPACKED main image (not an UPD), and the result is applied to it directly (fragments + the five hooks of
    patch_xdj_exfat.py: I/O callback literal 0x1280D60, identify literals 0x1281708 / 0x1281714 / 0x128171C, superfloppy string
    0x9B9E0), so: build_frag_plus.py BASE.bin OUTDIR --src SRC --quiet --out OUT.bin
  * the project's sh-elf toolchain (proto/SH_PATH.txt) instead of sh4-linux-gnu-*.
  * --region ADDR:SIZE (2026-12-02, exFAT writes): extra room for the layer outside the padding cave, which has ~300 bytes
    left. The deck build's third region (pictures 0x228/0x229, never drawn) has a zeroed tail; hx_exsave/mk_es.sh reserves its last
    48 KB. Every byte of a region must be zero in the base (the deck build zeroes what it does not use); regions are
    filled before the cave's gaps.

build_fragments.py - build the firmware code so that it fits into whatever free (0xFF) gaps are left in
the padding area (RAM 0xA8119E80-0xA8120000) of a given XDJ1KMK2.UPD, which may already contain other
patches (for example from djpatcher).

    python3 build_fragments.py BASE.UPD OUTDIR [--margin 16]

Compiles the sources with -Os, packs every function/data section into the gaps (first-fit, largest first),
writes a linker script, links against the firmware's alloc/free/original-I/O addresses, and writes
OUTDIR/frag*.bin + OUTDIR/manifest.json (fragment addresses, entry point) for patch_xdj_exfat.py.
"""
import argparse
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "tools"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

CAVE_LO, CAVE_HI = 0x119E80, 0x120000
SH = open(os.path.join(HERE, "..", "..", "..", "proto", "SH_PATH.txt")).read().strip()
CC = SH + "/sh-elf-gcc"
TOOL = lambda t: SH + "/sh-elf-" + t
SOURCES = ["xdj_exfat", "x2f", "exfat_ro", "x2w", "hx_helpers"]   # x2w (hx_exsave): only when --src has it (src_rc2 does not)
CFLAGS = ("-std=gnu99 -Os -m4-nofpu -ml -ffreestanding -fno-builtin -fno-pic -fno-pie -fno-stack-protector "
          "-fno-asynchronous-unwind-tables -fno-unwind-tables -ffunction-sections -fdata-sections "
          "-fno-zero-initialized-in-bss -fno-tree-loop-distribute-patterns -Wall -Wextra").split()
DEFS = {"fw_alloc": 0x09265F78, "fw_free": 0x09265FBE, "fw_orig_io": 0x09281694}


def free_gaps(upd, min_size=64, regions=()):
    unp = open(upd, "rb").read()
    gaps = []
    for addr, size in regions:                 # hx_exfat: reserved zero regions first
        off = addr - 0x08000000
        assert 0 < off and off + size <= len(unp), "region 0x%08X outside the image" % addr
        assert not any(unp[off:off + size]), "region 0x%08X..0x%08X is not all zero in the base" % (addr, addr + size)
        gaps.append((off, size))
    i = CAVE_LO
    while i < CAVE_HI:
        if unp[i] == 0xFF:
            j = i
            while j < CAVE_HI and unp[j] == 0xFF:
                j += 1
            if j - i >= min_size:
                gaps.append((i, j - i))
            i = j
        else:
            i += 1
    return gaps


def sections_of(obj):
    out = subprocess.check_output([TOOL("objdump"), "-h", obj], text=True)
    items = []
    for m in re.finditer(r"^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s+[0-9a-f]+\s+[0-9a-f]+\s+[0-9a-f]+\s+2\*\*(\d+)", out, re.M):
        name, size, al = m.group(1), int(m.group(2), 16), 1 << int(m.group(3))
        if size and not name.startswith((".comment", ".note", ".eh_frame", ".gnu", ".debug")):
            items.append((os.path.basename(obj), name, size, al))
    return items


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("upd"); ap.add_argument("outdir")
    ap.add_argument("--margin", type=int, default=16, help="bytes kept free in every gap")
    ap.add_argument("--src", default=HERE)
    ap.add_argument("--quiet", action="store_true", help="release build: no diagnostic status text, no USB print hook")
    ap.add_argument("--out", required=True, help="the base image with the layer applied")
    ap.add_argument("--region", action="append", default=[], help="ADDR:SIZE, a zeroed range the layer may use (filled first)")
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)

    regions = [tuple(int(v, 0) for v in r.split(":")) for r in a.region]
    gaps = free_gaps(a.upd, regions=regions)
    print("free gaps in the padding area:")
    for o, s in gaps:
        print("  0x%08X  %5d bytes" % (0x08000000 + o, s))

    objs = []
    for s in [s for s in SOURCES if os.path.exists(os.path.join(a.src, s + ".c"))]:
        o = os.path.join(a.outdir, s + ".o")
        subprocess.check_call([CC] + CFLAGS + (["-DXDJ_QUIET"] if a.quiet else []) + os.environ.get("XCFLAGS", "").split() + ["-I" + a.src, "-I" + os.path.join(HERE, "shinc"), "-c", os.path.join(a.src, s + ".c"), "-o", o])
        objs.append(o)
    items = [it for o in objs for it in sections_of(o)]
    # pass 1: link everything in one block to learn which input sections survive --gc-sections
    libgcc = None   # hx_exfat: no libgcc in the sh-elf toolchain; hx_helpers.c has the three helpers
    p1 = os.path.join(a.outdir, "pass1.ld")
    open(p1, "w").write("ENTRY(_xdj_io)\nSECTIONS { . = 0x08000000; .blob : { *(.text .text.*) *(.rodata .rodata.*) "
                        "*(.data .data.*) *(.sdata .sdata.*) *(.bss .bss.* COMMON) } "
                        "/DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.gnu*) } }\n")
    cmd1 = [TOOL("ld"), "-EL", "-nostdlib", "-static", "--gc-sections"] + ([] if a.quiet else ["-u", "_xdj_pf"]) + ["-u", "_xdj_ident", "-u", "_xdj_ident2", "-u", "_xdj_ident3", "--print-gc-sections", "-T", p1]
    for k, v in DEFS.items():
        cmd1 += ["--defsym", "_%s=0x%08X" % (k, v)]
    r1 = subprocess.run(cmd1 + ["-Map", os.path.join(a.outdir, "pass1.map"), "-o", os.path.join(a.outdir, "pass1.elf")] + objs,
                        capture_output=True, text=True)
    if r1.returncode:
        sys.exit("pass-1 link failed:\n" + r1.stderr)
    removed = set()
    for m in re.finditer(r"removing unused section '([^']+)' in file '([^']+)'", r1.stderr):
        removed.add((os.path.basename(m.group(2)), m.group(1)))
    items = [it for it in items if (it[0], it[1]) not in removed]
    print("sections kept after gc: %d of %d" % (len(items), len(items) + len(removed)))
    # libgcc helpers that the compiler pulled in (64-bit shifts, block moves): placed like our own sections
    for line in open(os.path.join(a.outdir, "pass1.map")):
        m = re.match(r"^ (\.text\S*)\s+0x[0-9a-f]+\s+(0x[0-9a-f]+)\s+\S*libgcc\.a\((\S+)\)\s*$", line)
        if m and int(m.group(2), 16):
            items.append(("libgcc.a:" + m.group(3), m.group(1), int(m.group(2), 16), 4))
    items.sort(key=lambda t: -t[2])

    # first-fit decreasing, accounting for alignment padding
    free = [[0x08000000 + o, s - a.margin, 0x08000000 + o] for o, s in gaps]   # start, capacity left, cursor
    placement = {}
    for obj, sec, size, al in items:
        for gi, g in enumerate(free):
            cur = (g[2] + al - 1) & ~(al - 1)
            used = cur - g[0] + size
            if used <= g[1]:
                placement.setdefault(gi, []).append((obj, sec))
                g[2] = cur + size
                break
        else:
            sys.exit("cannot place %s %s (%d bytes): not enough free space in the gaps" % (obj, sec, size))

    ld = ["ENTRY(_xdj_io)", "SECTIONS {"]
    names = {}
    for gi, g in enumerate(free):
        if gi not in placement:
            continue
        nm = ".frag%d" % gi
        names[nm] = (g[0], gaps[gi][1])
        ld.append("  %s 0x%08X : {" % (nm, g[0]))
        for obj, sec in placement[gi]:
            ld.append("    *%s(%s)" % (obj if obj.startswith("libgcc.a:") else obj, sec))
        ld.append("  }")
    ld += ["  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.gnu*) }", "}"]
    open(os.path.join(a.outdir, "frags.ld"), "w").write("\n".join(ld) + "\n")

    elf = os.path.join(a.outdir, "xdj_exfat.elf")
    cmd = [TOOL("ld"), "-EL", "-nostdlib", "-static", "--gc-sections"] + ([] if a.quiet else ["-u", "_xdj_pf"]) + ["-u", "_xdj_ident", "-u", "_xdj_ident2", "-u", "_xdj_ident3", "-T", os.path.join(a.outdir, "frags.ld")]
    for k, v in DEFS.items():
        cmd += ["--defsym", "_%s=0x%08X" % (k, v)]
    cmd += ["-o", elf] + objs
    r2 = subprocess.run(cmd, capture_output=True, text=True)
    if r2.returncode:
        sys.exit("final link failed:\n" + r2.stderr)
    und = subprocess.check_output([TOOL("nm"), "-u", elf], text=True).split()
    if und:
        sys.exit("undefined symbols: %s" % und)
    nm = subprocess.check_output([TOOL("nm"), elf], text=True)
    entry = int(re.search(r"^([0-9a-f]+) T _xdj_io$", nm, re.M).group(1), 16)

    pf = None if a.quiet else int(re.search(r"^([0-9a-f]+) T _xdj_pf$", nm, re.M).group(1), 16)
    ident = int(re.search(r"^([0-9a-f]+) T _xdj_ident$", nm, re.M).group(1), 16)
    ident2 = int(re.search(r"^([0-9a-f]+) T _xdj_ident2$", nm, re.M).group(1), 16)
    ident3 = int(re.search(r"^([0-9a-f]+) T _xdj_ident3$", nm, re.M).group(1), 16)
    manifest = {"entry": "0x%08X" % entry, "ident": "0x%08X" % ident, "ident2": "0x%08X" % ident2, "ident3": "0x%08X" % ident3, "fragments": []}
    if pf is not None: manifest["pf"] = "0x%08X" % pf
    total = 0
    for nmf, (addr, cap) in sorted(names.items()):
        binf = os.path.join(a.outdir, nmf[1:] + ".bin")
        subprocess.check_call([TOOL("objcopy"), "-O", "binary", "-j", nmf, elf, binf])
        size = os.path.getsize(binf)
        if size > cap:
            sys.exit("fragment %s is %d bytes but its gap holds %d" % (nmf, size, cap))
        total += size
        manifest["fragments"].append({"addr": "0x%08X" % addr, "file": os.path.basename(binf), "size": size,
                                      "gap": cap})
        print("  %s: %5d bytes at 0x%08X (gap %d)" % (nmf, size, addr, cap))
    json.dump(manifest, open(os.path.join(a.outdir, "manifest.json"), "w"), indent=1)
    print("entry xdj_io = 0x%08X, %d bytes in %d fragment(s)" % (entry, total, len(manifest["fragments"])))
    import struct, hashlib
    unp = bytearray(open(a.upd, "rb").read())
    for f in manifest["fragments"]:
        off = int(f["addr"], 0) - 0x08000000; d = open(os.path.join(a.outdir, f["file"]), "rb").read()
        fill = 0 if any(r[0] <= int(f["addr"], 0) < r[0] + r[1] for r in regions) else 0xFF
        assert all(b == fill for b in unp[off:off + len(d)]), "fragment not on free bytes"
        unp[off:off + len(d)] = d
    for off, orig, new in ((0x1280D60, 0x09281694, entry), (0x1281708, 0x093A52D2, ident), (0x1281714, 0x093A503C, ident2), (0x128171C, 0x093A5008, ident3)):
        assert struct.unpack_from("<I", unp, off)[0] == orig, "unexpected literal at 0x%X" % off
        struct.pack_into("<I", unp, off, new)
    assert unp[0x9B9E0:0x9B9E8] == b"BSD  4.4"; unp[0x9B9E0:0x9B9E8] = b"EXFAT   "
    open(a.out, "wb").write(unp)
    print("%s %s" % (a.out, hashlib.sha256(unp).hexdigest()))


if __name__ == "__main__":
    main()
