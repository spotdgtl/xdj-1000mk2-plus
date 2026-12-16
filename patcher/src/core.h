/* The patcher's patch() in portable C, step for step as the Mac app's Patcher.swift: same checks, same
 * order, same messages. The output must equal the Python patcher's byte for byte, which the NEW_UPD_SHA
 * check enforces before anything is written. */
#ifndef XDJ_CORE_H
#define XDJ_CORE_H
#include <stddef.h>

#ifdef _WIN32
#include <wchar.h>
typedef wchar_t xchar;            /* file paths: UTF-16 on Windows */
#else
typedef char xchar;               /* UTF-8 elsewhere (used for testing on the Mac) */
#endif

/* Receives the text the patcher prints, in pieces (a step label, then its result on the same line), as UTF-8. */
typedef void (*xdj_out_fn)(const char *utf8, void *ctx);

/* ---- the start-up picture (bootlogo.c, as the Mac app's BootLogo.swift) ---- */
enum { XDJ_LOGO = 0, XDJ_FULL = 1 };
enum { XDJ_MAX_SIMPLIFY = 5 };
typedef struct { int w, h; unsigned char *rgba; } xdj_image;       /* 8-bit RGBA, not premultiplied */
typedef struct { int kind, count; size_t len; unsigned char *px[3]; } xdj_pictures; /* RGB565 LE: 3 logo stages or 1 */
extern const int xdj_palette_sizes[XDJ_MAX_SIMPLIFY];
int xdj_png_load(const unsigned char *d, size_t n, xdj_image *im, const char **why);   /* 0 or -1 */
void xdj_image_free(xdj_image *im);
int xdj_auto_kind(int w, int h);                     /* wider than ~3.16 : 1 -> XDJ_LOGO, else XDJ_FULL */
const char *xdj_note(int w, int h, int kind);        /* "Full screen · sides cropped" etc. (UTF-8) */
int xdj_convert(const xdj_image *im, int kind, xdj_pictures *p);    /* 0 or -1 (out of memory) */
int xdj_simplify(const xdj_pictures *src, int level, xdj_pictures *out);
int xdj_pictures_equal(const xdj_pictures *a, const xdj_pictures *b);
void xdj_pictures_free(xdj_pictures *p);
const char *xdj_write_pictures(const xdj_pictures *p, unsigned char *img, size_t n);  /* NULL or the stop message */

/* ---- newer builds from GitHub (release.c, ed25519.c; design/idbl/publish) ---- */
typedef struct {
	char version[32], build[32];
	long seq;
	char img_sha[65], upd_sha[65];
	unsigned char *patch;   /* zlib of stock XOR new image, already checked against the signed manifest */
	size_t patch_len;
	int picture;            /* the build has room for a start-up picture */
} xdj_release;
/* GET url: 0 and a malloc'd body (at most limit bytes) for HTTP 200; 1 for any other HTTP status; -1 if it failed. */
typedef int (*xdj_fetch_fn)(const char *url, size_t limit, unsigned char **body, size_t *len, void *ctx);
int xdj_downloads_enabled(void);   /* built with the project's public key */
/* 1: *rel is a newer signed build (free it with xdj_release_free). 0: use the built-in one; note says why ("" if no
 * check was made). $XDJ_PLUS_RELEASE_URL replaces the built-in address (for testing; signatures still required). */
int xdj_newer(xdj_fetch_fn fetch, void *fctx, xdj_release *rel, char *note, size_t noten);
void xdj_release_free(xdj_release *rel);

/* ---- a newer version of this program (the manifest's "apps" entry; signed like the builds) ---- */
#define XDJ_APP_BUILD 1   /* this program's own build number: raise it by one for every app release */
typedef struct {
	char version[32];
	long build;
	char file[128];          /* e.g. XDJ-Plus-Firmware-Patcher-1.4.exe, on the same release as the manifest */
	long size;
	char sha256[65];
} xdj_appupd;
/* 1: the release offers a newer build of this program for platform ("windows"), in *u. 0: none (note says why).
 * Read whatever the manifest's format, so an old program can always be told about a new one. */
int xdj_app_newer(xdj_fetch_fn fetch, void *fctx, const char *platform, xdj_appupd *u, char *note, size_t noten);
/* Downloads u->file and checks its size and sha256 against the signed manifest. 1: *body (malloc'd) holds it. */
int xdj_app_download(xdj_fetch_fn fetch, void *fctx, const xdj_appupd *u, unsigned char **body, size_t *len);
int xdj_ed25519_verify(const unsigned char pk[32], const unsigned char *m, size_t n, const unsigned char sig[64]);
void xdj_sha512(const unsigned char *d, size_t n, unsigned char out[64]);

/* Runs like the patcher's main(): banner, the action, and "Nothing was written." after a stop.
 * logo: NULL for the build's own logo. rel: a newer build from xdj_newer, or NULL for the built-in one; note: what
 * xdj_newer said (NULL or "" for no "Looking for a newer build" line). Returns 1 on success and sets *written
 * (malloc'd, caller frees) to the output file; 0 after a stop. *simplified (if given) gets the simplify step that made
 * the picture fit (0 = as chosen). */
int xdj_run(const xchar *src, const xdj_pictures *logo, const xdj_release *rel, const char *note, xdj_out_fn out,
            void *ctx, xchar **written, int *simplified);

const char *xdj_version(void);
const char *xdj_build(void);
const char *xdj_out_dir(void);    /* "XDJ1KMK2-plus" */
const char *xdj_out_name(void);   /* "XDJ1KMK2.UPD" */

/* helpers, also used by the tests */
void xdj_sha256(const unsigned char *d, size_t n, unsigned char out[32]);
int xdj_zlib_inflate(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *outlen);

#endif
