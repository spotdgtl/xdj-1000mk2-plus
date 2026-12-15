# Command-line patcher

This folder is the source of the XDJ-1000MK2 Plus patcher as a command-line program, for Linux or any system with a C compiler. It is the same code the Windows patcher runs, and it makes exactly the same file as the Mac app, the Windows patcher and the Python script.

## Build and run

You need a C compiler (gcc or clang), Python 3, and `xdj-patch-1.3.py` from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest). On Debian or Ubuntu: `sudo apt install build-essential python3`.

```
./build-linux.sh ~/Downloads/xdj-patch-1.3.py
./build/xdj-plus ~/Downloads/XDJ1KMK2.UPD
```

The build takes the patch data from `xdj-patch-1.3.py`, so the program always matches that version. Give it the official v1.45 `XDJ1KMK2.UPD`; the new file is written to the `XDJ1KMK2-plus` folder next to it, and your original is left untouched.

For a start-up logo or picture, add `--logo` and a PNG:

```
./build/xdj-plus --logo ~/Downloads/picture.png ~/Downloads/XDJ1KMK2.UPD
```

The picture's shape picks the mode, as in the apps: a wide logo (about three times as wide as it is tall, such as 600 × 100) fades in on black; any other picture fills the 800 × 480 screen.

## What is here

| File | What it is |
|---|---|
| `src/core.c`, `src/core.h` | The patch steps: checks the official file, applies the patch, repacks it and checks the result |
| `src/bootlogo.c` | The start-up logo or picture: reads the PNG, scales it and simplifies the colours if needed to fit |
| `src/inflate.c` | A small zlib decoder for the patch data, so no zlib is needed |
| `src/sha256.c` | SHA-256, for the checks |
| `src/release.c`, `src/ed25519.c` | Looks for a newer signed build on the latest release (with `curl`) and checks its Ed25519 signature; without one, or offline, it uses its own build |
| `src/lzss_bridge.c`, `src/lzss_bridge.h` | Compiles the firmware packer that comes inside `xdj-patch-1.3.py` |
| `src/test_main.c` | The command-line program |
| `gen_data.py` | Takes the patch data from `xdj-patch-1.3.py` at build time |
| `build-linux.sh` | Builds `build/xdj-plus` |

No Pioneer DJ / AlphaTheta firmware is included here or in `xdj-patch-1.3.py`: only the differences, which are useless without the official file.
