# exFAT layer

This folder is the source code of the exFAT support in XDJ-1000MK2 Plus 1.2. It lets the player read exFAT USB sticks and drives, and save hot cues and memory points to them.

It is a modified version of the exFAT layer of the [XDJ-1000MK2 Firmware Patcher](https://github.com/AudiEtoffe/xdj-1000mk2-firmware-patcher) by Audi Étoffe (version 2.01, commit `4799908`). Like the original, it is licensed under the GNU General Public License, version 2 only: see [LICENSE](LICENSE). The rest of XDJ-1000MK2 Plus is under the MIT License (see the [main README](../README.md#license)).

## What is here

| File | What it is |
|---|---|
| `src/exfat_ro.c`, `src/exfat_ro.h` | Reads exFAT volumes (Audi Étoffe; small changes) |
| `src/x2f.c`, `src/x2f.h` | Shows an exFAT volume to the player as a FAT32 volume (Audi Étoffe; changed) |
| `src/xdj_exfat.c` | Hooks the layer into the player's disk access (Audi Étoffe; changed) |
| `src/x2w.c`, `src/x2w.h` | Writes the player's saves to the exFAT stick (new) |
| `src/hx_helpers.c` | Three small helpers the compiler needs (new) |
| `tools/build_frag_plus.py` | Compiles the layer and places it in the firmware image (Audi Étoffe's `build_fragments.py`, changed) |
| `tools/shinc/` | Minimal `stddef.h` and `stdint.h` for the bare compiler (new) |

Each changed file says at the top that it was modified, when, and what changed. Each new file says who wrote it.

## Changes from the original (November–December 2026)

- **Saves:** hot cues, memory points and the other files the player writes are written to the exFAT stick (`x2w`), where the original was read-only.
- **Large libraries:** a compact folder index, so the number of different tracks you can load is not limited by memory. Listings are read again from the stick when needed.
- **Real 8.3 short names**, so the player's folder views find the right files.
- **Memory use capped**, so loading tracks never runs out of memory.
- **Extra checks** of the volume's layout before it is used.
- **Build:** the layer is placed in a region of an unpacked firmware image prepared by the XDJ-1000MK2 Plus build, and compiled with a bare `sh-elf` GCC toolchain instead of `sh4-linux-gnu`.

## Building

The layer is compiled with GCC for SH-4 (`sh-elf-gcc`, little-endian, no FPU), with the flags in `tools/build_frag_plus.py`:

```
python3 tools/build_frag_plus.py BASE.bin OUTDIR --src src --quiet --region 0x08523950:0xC000 --out OUT.bin
```

`BASE.bin` is the unpacked XDJ-1000MK2 Plus main image before the layer is added. The script reads the toolchain's folder from `proto/SH_PATH.txt`, three folders above `tools/`; edit the `SH = ...` line to point at your own toolchain.

No Pioneer DJ / AlphaTheta firmware is included here.
