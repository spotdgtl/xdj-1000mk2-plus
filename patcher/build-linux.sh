#!/bin/sh
# build-linux.sh <xdj-patch.py>
# The Windows patcher's code as a command-line program for Linux (or any Unix with a C compiler and python3):
#   ./xdj-plus [--logo picture.png] /path/to/XDJ1KMK2.UPD
# Same checks, messages and output files as the Windows and Mac apps; the picture's shape picks logo or full screen.
# Needs cc (gcc or clang) and python3 (only to unpack the patch data from the Python patcher at build time).
set -eu
cd "$(dirname "$0")"
PATCHER=${1:?usage: build-linux.sh <xdj-patch.py>}
GEN=build/gen-linux
mkdir -p $GEN
python3 -B gen_data.py "$PATCHER" $GEN
${CC:-cc} -O2 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -I $GEN -I src -o build/xdj-plus \
  src/core.c src/bootlogo.c src/sha256.c src/inflate.c src/lzss_bridge.c src/release.c src/ed25519.c $GEN/delta.c src/test_main.c -lm
echo "built build/xdj-plus"
