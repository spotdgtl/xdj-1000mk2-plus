/* The start-up picture, as the Mac app's BootLogo.swift (design/idbl/macapp/src) and xdj-patch-1.2.py --fullscreen.
 * The image's shape picks the mode: wider than about 3.16 : 1 becomes the 600 x 100 fading logo (pictures 0x225..0x227,
 * three brightness stages, fitted inside on black); anything else fills the 800 x 480 screen (one picture, the
 * overhang cropped equally on both sides). Transparency goes on black. Colours are made RGB565 with the Mac app's
 * rounding. xdj_simplify is the same palette ladder as the app and the script (256 / 64 / 32 / 16 / 8 colours).
 * PNG reading is our own (all PNG kinds; 16-bit samples keep their high byte; colour profiles are ignored, as the
 * script does), so the same PNG gives the same bytes on every system. */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "core.h"

#define LOGO_W 600
#define LOGO_H 100
#define LOGO_BYTES (LOGO_W * LOGO_H * 2)
#define FULL_W 800
#define FULL_H 480
#define FULL_BYTES (FULL_W * FULL_H * 2)

/* ---------- PNG ---------- */

static unsigned long be32(const unsigned char *p) {
	return (unsigned long)p[0] << 24 | (unsigned long)p[1] << 16 | (unsigned long)p[2] << 8 | p[3];
}

static int paeth(int a, int b, int c) {
	int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);
	return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}

/* Undoes the filters of one (sub)image of w x h pixels; returns the bytes used, or 0 if the data is short/bad. */
static size_t unfilter(unsigned char *d, size_t avail, size_t w, size_t h, int bpp, size_t stride) {
	size_t y, x, used = h * (stride + 1);
	unsigned char *prev = NULL;
	if (!w || !h) return 0;
	if (used > avail) return 0;
	for (y = 0; y < h; y++) {
		unsigned char *l = d + y * (stride + 1) + 1;
		int ft = l[-1];
		for (x = 0; x < stride; x++) {
			int a = x >= (size_t)bpp ? l[x - bpp] : 0, b = prev ? prev[x] : 0,
			    c = prev && x >= (size_t)bpp ? prev[x - bpp] : 0;
			switch (ft) {
			case 0: break;
			case 1: l[x] = (unsigned char)(l[x] + a); break;
			case 2: l[x] = (unsigned char)(l[x] + b); break;
			case 3: l[x] = (unsigned char)(l[x] + (a + b) / 2); break;
			case 4: l[x] = (unsigned char)(l[x] + paeth(a, b, c)); break;
			default: return 0;
			}
		}
		prev = l;
	}
	return used;
}

static int sample(const unsigned char *l, size_t x, int depth, int k) {
	/* k-th sample of pixel x (all samples in a pixel have the same depth) */
	(void)k;
	if (depth == 8) return l[x];
	if (depth == 16) return l[x * 2];
	{
		size_t bit = x * (size_t)depth;
		return (l[bit / 8] >> (8 - depth - (int)(bit % 8))) & ((1 << depth) - 1);
	}
}

int xdj_png_load(const unsigned char *d, size_t n, xdj_image *im, const char **why) {
	static const unsigned char sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
	static const int chans[7] = {1, 0, 3, 1, 2, 0, 4};
	size_t i = 8, idatLen = 0, w = 0, h = 0, rawCap, rawLen, pass, off = 0;
	unsigned char *idat = NULL, *raw = NULL, *rgba = NULL;
	const unsigned char *pal = NULL, *trns = NULL;
	size_t palLen = 0, trnsLen = 0;
	int depth = 0, ctype = -1, inter = 0, ch, bitsPP, gotHdr = 0;
	memset(im, 0, sizeof *im);
	*why = "this image could not be opened. Use a PNG or JPEG.";
	if (n < 8 || memcmp(d, sig, 8)) return -1;
	for (i = 8; i + 12 <= n;) {
		size_t len = be32(d + i);
		const unsigned char *t = d + i + 4, *c = d + i + 8;
		if (len > n - i - 12) break;
		if (!memcmp(t, "IHDR", 4) && len >= 13) {
			w = be32(c); h = be32(c + 4); depth = c[8]; ctype = c[9]; inter = c[12]; gotHdr = 1;
		} else if (!memcmp(t, "PLTE", 4)) { pal = c; palLen = len; }
		else if (!memcmp(t, "tRNS", 4)) { trns = c; trnsLen = len; }
		else if (!memcmp(t, "IDAT", 4)) {
			unsigned char *ni = realloc(idat, idatLen + len + 1);
			if (!ni) goto fail;
			idat = ni;
			memcpy(idat + idatLen, c, len);
			idatLen += len;
		} else if (!memcmp(t, "IEND", 4)) break;
		i += 12 + len;
	}
	if (!gotHdr || !idat || !w || !h || w > 20000 || h > 20000 || ctype < 0 || ctype > 6 || !chans[ctype] || inter > 1)
		goto fail;
	if (!(depth == 8 || depth == 16 || ((ctype == 0 || ctype == 3) && (depth == 1 || depth == 2 || depth == 4))))
		goto fail;
	if (ctype == 3 && (!pal || palLen < 3)) goto fail;
	ch = chans[ctype];
	bitsPP = ch * depth;
	/* room for every Adam7 pass (each row has a filter byte), or the plain image */
	rawCap = h * (1 + (w * bitsPP + 7) / 8) + 7 * (h + 8) * 2 + 64;
	raw = malloc(rawCap);
	rgba = malloc(w * h * 4);
	if (!raw || !rgba) goto fail;
	if (xdj_zlib_inflate(idat, idatLen, raw, rawCap, &rawLen)) goto fail;
	for (pass = inter ? 1 : 0; pass <= (inter ? 7u : 0u); pass++) {
		static const int x0[8] = {0, 0, 4, 0, 2, 0, 1, 0}, y0[8] = {0, 0, 0, 4, 0, 2, 0, 1},
		                 dx[8] = {1, 8, 8, 4, 4, 2, 2, 1}, dy[8] = {1, 8, 8, 8, 4, 4, 2, 2};
		size_t pw = w > (size_t)x0[pass] ? (w - x0[pass] + dx[pass] - 1) / dx[pass] : 0,
		       ph = h > (size_t)y0[pass] ? (h - y0[pass] + dy[pass] - 1) / dy[pass] : 0;
		size_t stride = (pw * bitsPP + 7) / 8, used, y, x;
		int bpp = (bitsPP + 7) / 8;
		if (!pw || !ph) continue;
		used = unfilter(raw + off, rawLen - off, pw, ph, bpp, stride);
		if (!used) goto fail;
		for (y = 0; y < ph; y++) {
			const unsigned char *l = raw + off + y * (stride + 1) + 1;
			for (x = 0; x < pw; x++) {
				unsigned char *o = rgba + ((y0[pass] + y * dy[pass]) * w + x0[pass] + x * dx[pass]) * 4;
				int r, g, b, a = 255, s = depth == 16 ? 2 : 1;
				if (ctype == 0) {
					int v = sample(l, x, depth, 0), raw16 = depth == 16 ? l[x * 2] << 8 | l[x * 2 + 1] : v;
					if (trns && trnsLen >= 2 && raw16 == (depth == 16 ? (int)(trns[0] << 8 | trns[1]) : (trns[1] & ((1 << depth) - 1))))
						a = 0;
					if (depth < 8) v = v * 255 / ((1 << depth) - 1);
					r = g = b = v;
				} else if (ctype == 3) {
					int k = sample(l, x, depth, 0);
					if ((size_t)k * 3 + 3 > palLen) goto fail;
					r = pal[k * 3]; g = pal[k * 3 + 1]; b = pal[k * 3 + 2];
					if (trns && (size_t)k < trnsLen) a = trns[k];
				} else {
					const unsigned char *q = l + x * ch * s;
					if (ctype == 4) { r = g = b = q[0]; a = q[s]; }
					else {
						r = q[0]; g = q[s]; b = q[2 * s];
						if (ctype == 6) a = q[3 * s];
						else if (trns && trnsLen >= 6) {
							int m = depth == 16
							    ? (q[0] << 8 | q[1]) == (trns[0] << 8 | trns[1]) && (q[2] << 8 | q[3]) == (trns[2] << 8 | trns[3]) &&
							      (q[4] << 8 | q[5]) == (trns[4] << 8 | trns[5])
							    : r == trns[1] && g == trns[3] && b == trns[5];
							if (m) a = 0;
						}
					}
				}
				o[0] = (unsigned char)r; o[1] = (unsigned char)g; o[2] = (unsigned char)b; o[3] = (unsigned char)a;
			}
		}
		off += used;
	}
	free(idat); free(raw);
	im->w = (int)w; im->h = (int)h; im->rgba = rgba;
	*why = NULL;
	return 0;
fail:
	free(idat); free(raw); free(rgba);
	return -1;
}

void xdj_image_free(xdj_image *im) { free(im->rgba); im->rgba = NULL; }

/* ---------- mode and caption ---------- */

int xdj_auto_kind(int w, int h) {
	return (double)w / (double)(h > 1 ? h : 1) > sqrt(6.0 * 5.0 / 3.0) ? XDJ_LOGO : XDJ_FULL;
}

const char *xdj_note(int w0, int h0, int kind) {
	double w = w0, h = h0, k;
	if (kind == XDJ_FULL) {
		k = 800 / w > 480 / h ? 800 / w : 480 / h;
		if (w * k > 801) return "Full screen \xC2\xB7 sides cropped";
		if (h * k > 481) return "Full screen \xC2\xB7 top and bottom cropped";
		return "Full screen";
	}
	k = LOGO_W / w < LOGO_H / h ? LOGO_W / w : LOGO_H / h;
	return w * k < LOGO_W - 1 || h * k < LOGO_H - 1 ? "Logo \xC2\xB7 scaled to fit" : "Logo";
}

/* ---------- drawing: the image into width x height on black ---------- */

/* Straight RGBA -> premultiplied (on black), rounded as Core Graphics and the script round it. */
static unsigned char pm(int v, int a) { return (unsigned char)((v * a + 127) / 255); }

/* Core Graphics' high-quality drawing, measured on macOS 15 (impulse images): a separable Lanczos-2 filter (stretched
 * by 1 / scale when shrinking), with the first and last source pixels mapped onto the first and last pixels of the
 * drawn rectangle, edge pixels repeated, on the premultiplied colours. At scale 1 with whole-pixel offsets it is an exact
 * copy (the usual case: an 800 x 480 picture). */
static double sinc(double x) { return x == 0 ? 1.0 : sin(M_PI * x) / (M_PI * x); }
static double lanczos2(double x) { x = fabs(x); return x < 2 ? sinc(x) * sinc(x / 2) : 0; }

typedef struct { int first, n; double *w; } Taps;

/* For each of the `out` target pixels: the source taps. off = where source pixel 0 lands (target pixels), k = scale. */
static Taps *taps_for(int out, int in, double k, double off) {
	Taps *t = calloc((size_t)out, sizeof *t);
	double span = (in > 1 ? (in - 1) : 1), dspan = in * k - 1, sup = k < 1 ? 2 / k : 2, f = k < 1 ? k : 1;
	int d, i;
	if (!t) return NULL;
	for (d = 0; d < out; d++) {
		double c = dspan > 0 ? (d - off) * span / dspan : 0, sum = 0;
		int a = (int)floor(c - sup) + 1, b = (int)ceil(c + sup) - 1;
		if (c < -0.5 - sup || c > in - 0.5 + sup) { t[d].n = 0; continue; }
		t[d].first = a; t[d].n = b - a + 1;
		t[d].w = malloc(sizeof(double) * (size_t)t[d].n);
		if (!t[d].w) { t[d].n = 0; continue; }
		for (i = 0; i < t[d].n; i++) { t[d].w[i] = lanczos2((a + i - c) * f); sum += t[d].w[i]; }
		for (i = 0; i < t[d].n; i++) t[d].w[i] /= sum;
	}
	return t;
}
static void taps_free(Taps *t, int n) { int i; if (!t) return; for (i = 0; i < n; i++) free(t[i].w); free(t); }

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* Inside the drawn rectangle only (outside it stays black). Returns -1 when out of memory. */
static int render(const xdj_image *im, int W, int H, int fill, unsigned char *out /* W*H*3 */) {
	double sw = im->w, sh = im->h, kx = W / sw, ky = H / sh, k = fill ? (kx > ky ? kx : ky) : (kx < ky ? kx : ky);
	double w = sw * k, h = sh * k, ox = (W - w) / 2, oy = (H - h) / 2;
	int x0 = clampi((int)floor(ox + 0.5), 0, W), x1 = clampi((int)floor(ox + w + 0.5), 0, W);
	int y0 = clampi((int)floor(oy + 0.5), 0, H), y1 = clampi((int)floor(oy + h + 0.5), 0, H);
	Taps *tx = taps_for(W, im->w, k, ox), *ty = taps_for(H, im->h, k, oy);
	double *mid = malloc(sizeof(double) * 3 * (size_t)im->h * (size_t)W);
	int X, Y, y, i, c;
	memset(out, 0, (size_t)W * H * 3);
	if (!tx || !ty || !mid) { taps_free(tx, W); taps_free(ty, H); free(mid); return -1; }
	/* horizontal pass on every source row */
	for (y = 0; y < im->h; y++) {
		const unsigned char *row = im->rgba + (size_t)y * im->w * 4;
		for (X = x0; X < x1; X++) {
			double a[3] = {0, 0, 0};
			for (i = 0; i < tx[X].n; i++) {
				const unsigned char *p = row + (size_t)clampi(tx[X].first + i, 0, im->w - 1) * 4;
				for (c = 0; c < 3; c++) a[c] += tx[X].w[i] * pm(p[c], p[3]);
			}
			for (c = 0; c < 3; c++) mid[((size_t)y * W + X) * 3 + c] = a[c];
		}
	}
	/* vertical pass */
	for (Y = y0; Y < y1; Y++)
		for (X = x0; X < x1; X++) {
			double a[3] = {0, 0, 0};
			for (i = 0; i < ty[Y].n; i++) {
				const double *p = mid + ((size_t)clampi(ty[Y].first + i, 0, im->h - 1) * W + X) * 3;
				for (c = 0; c < 3; c++) a[c] += ty[Y].w[i] * p[c];
			}
			for (c = 0; c < 3; c++) {
				double v = floor(a[c] + 0.5);
				out[((size_t)Y * W + X) * 3 + c] = (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v);
			}
		}
	taps_free(tx, W); taps_free(ty, H); free(mid);
	return 0;
}

/* RGB -> the screen's 16-bit colour (RGB565 little-endian) at brightness st, rounded as the Mac app rounds. */
static void rgb565(const unsigned char *rgb, size_t n, double st, unsigned char *px) {
	size_t i;
	for (i = 0; i < n; i++) {
		unsigned v = (unsigned)floor(rgb[i * 3] * st / 255 * 31 + 0.5) << 11 |
		             (unsigned)floor(rgb[i * 3 + 1] * st / 255 * 63 + 0.5) << 5 |
		             (unsigned)floor(rgb[i * 3 + 2] * st / 255 * 31 + 0.5);
		px[i * 2] = (unsigned char)(v & 0xFF);
		px[i * 2 + 1] = (unsigned char)(v >> 8);
	}
}

int xdj_convert(const xdj_image *im, int kind, xdj_pictures *p) {
	static const double stages[3] = {0.25, 0.5, 1.0};
	int W = kind == XDJ_FULL ? FULL_W : LOGO_W, H = kind == XDJ_FULL ? FULL_H : LOGO_H, i;
	unsigned char *rgb = malloc((size_t)W * H * 3);
	memset(p, 0, sizeof *p);
	if (!rgb) return -1;
	if (render(im, W, H, kind == XDJ_FULL, rgb)) { free(rgb); return -1; }
	p->kind = kind;
	p->count = kind == XDJ_FULL ? 1 : 3;
	p->len = (size_t)W * H * 2;
	for (i = 0; i < p->count; i++) {
		p->px[i] = malloc(p->len);
		if (!p->px[i]) { free(rgb); xdj_pictures_free(p); return -1; }
		rgb565(rgb, (size_t)W * H, kind == XDJ_FULL ? 1.0 : stages[i], p->px[i]);
	}
	free(rgb);
	return 0;
}

void xdj_pictures_free(xdj_pictures *p) {
	int i;
	for (i = 0; i < 3; i++) { free(p->px[i]); p->px[i] = NULL; }
	p->count = 0;
}

int xdj_pictures_equal(const xdj_pictures *a, const xdj_pictures *b) {
	int i;
	if (a->count != b->count || a->len != b->len) return 0;
	for (i = 0; i < a->count; i++) if (memcmp(a->px[i], b->px[i], a->len)) return 0;
	return 1;
}

/* ---------- simplifying to fit ---------- */

const int xdj_palette_sizes[XDJ_MAX_SIMPLIFY] = {256, 64, 32, 16, 8};

static const unsigned *sort_count;
static int by_use(const void *x, const void *y) {
	unsigned a = *(const unsigned *)x, b = *(const unsigned *)y;
	if (sort_count[a] != sort_count[b]) return sort_count[a] > sort_count[b] ? -1 : 1;
	return a < b ? -1 : a > b;
}

/* Step n keeps the xdj_palette_sizes[n - 1] most-used colours of each picture (ties: the lower RGB565 value first)
 * and moves every other colour to the nearest kept one (4 dR^2 + dG^2 + 4 dB^2; ties: the more-used one). */
int xdj_simplify(const xdj_pictures *src, int level, xdj_pictures *out) {
	unsigned *count = NULL, *used = NULL, *map = NULL;
	int i;
	memset(out, 0, sizeof *out);
	out->kind = src->kind; out->count = src->count; out->len = src->len;
	for (i = 0; i < src->count; i++) {
		out->px[i] = malloc(src->len);
		if (!out->px[i]) goto fail;
		memcpy(out->px[i], src->px[i], src->len);
	}
	if (level <= 0) return 0;
	count = malloc(65536 * sizeof *count);
	used = malloc(65536 * sizeof *used);
	map = malloc(65536 * sizeof *map);
	if (!count || !used || !map) goto fail;
	for (i = 0; i < src->count; i++) {
		const unsigned char *px = src->px[i];
		unsigned char *o = out->px[i];
		size_t n = src->len / 2, j;
		unsigned nu = 0, k = (unsigned)xdj_palette_sizes[level - 1], c, q;
		memset(count, 0, 65536 * sizeof *count);
		for (j = 0; j < n; j++) count[px[2 * j] | px[2 * j + 1] << 8]++;
		for (c = 0; c < 65536; c++) if (count[c]) used[nu++] = c;
		/* the palette: the k most-used, in that order, at the front of a sorted copy */
		{
			unsigned *pal = malloc(nu * sizeof *pal);
			if (!pal) goto fail;
			memcpy(pal, used, nu * sizeof *pal);
			sort_count = count;
			qsort(pal, nu, sizeof *pal, by_use);
			if (k > nu) k = nu;
			for (c = 0; c < nu; c++) {
				unsigned col = used[c], best = pal[0];
				long bd = -1;
				for (q = 0; q < k; q++) {
					int dr = (int)(col >> 11) - (int)(pal[q] >> 11), dg = (int)((col >> 5) & 63) - (int)((pal[q] >> 5) & 63),
					    db = (int)(col & 31) - (int)(pal[q] & 31);
					long d = 4L * dr * dr + (long)dg * dg + 4L * db * db;
					if (bd < 0 || d < bd) { bd = d; best = pal[q]; }
				}
				map[col] = best;
			}
			free(pal);
		}
		for (j = 0; j < n; j++) {
			unsigned w = map[px[2 * j] | px[2 * j + 1] << 8];
			o[2 * j] = (unsigned char)(w & 0xFF); o[2 * j + 1] = (unsigned char)(w >> 8);
		}
	}
	free(count); free(used); free(map);
	return 0;
fail:
	free(count); free(used); free(map);
	xdj_pictures_free(out);
	return -1;
}

/* ---------- writing into the program ---------- */

#define TABLE 0x120000UL
#define FULL_HOME 0x2E8
#define ELEMENT_REC 0x160DBD8UL
#define STEP_TABLE 0x15F5E38UL

static unsigned u16(const unsigned char *b, size_t o) { return b[o] | b[o + 1] << 8; }
static unsigned long u32(const unsigned char *b, size_t o) {
	return (unsigned long)b[o] | (unsigned long)b[o + 1] << 8 | (unsigned long)b[o + 2] << 16 | (unsigned long)b[o + 3] << 24;
}
static void put16(unsigned char *b, size_t o, unsigned v) { b[o] = (unsigned char)(v & 0xFF); b[o + 1] = (unsigned char)(v >> 8); }

static const char *write_full(const unsigned char *px, unsigned char *img, size_t n) {
	const char *notFound = "the start-up screen was not found.";
	static const unsigned want[6] = {0x225, 0x226, 0x227, 0x227, 0x227, 0x227};
	size_t d = TABLE + 0x227 * 44, h = TABLE + FULL_HOME * 44, old, home, i, k;
	if (h + 0x24 > n || ELEMENT_REC + 6 > n || STEP_TABLE + 72 > n) return notFound;
	if (u16(img, d + 4) != LOGO_W || u16(img, d + 6) != LOGO_H || img[d + 0x18] != 2) return notFound;
	old = TABLE + u32(img, d + 0x20); home = TABLE + u32(img, h + 0x20);
	if (old + LOGO_BYTES > n || home + FULL_BYTES > n) return notFound;
	for (i = 0; i < FULL_BYTES; i++) if (img[home + i]) return notFound;
	if (u16(img, ELEMENT_REC) != 100 || u16(img, ELEMENT_REC + 4) != 0x225) return notFound;
	for (k = 0; k < 6; k++) {
		size_t o = STEP_TABLE + k * 12;
		if (u16(img, o) != 2 || u16(img, o + 2) != want[k] || u16(img, o + 4) != 100) return notFound;
	}
	memcpy(img + home, px, FULL_BYTES);
	memset(img + old, 0, LOGO_BYTES);
	put16(img, d + 4, FULL_W); put16(img, d + 6, FULL_H);
	for (i = 0; i < 4; i++) img[d + 0x20 + i] = (unsigned char)(((home - TABLE) >> (8 * i)) & 0xFF);
	put16(img, ELEMENT_REC, 0); put16(img, ELEMENT_REC + 2, 0); put16(img, ELEMENT_REC + 4, 0x227);
	for (k = 0; k < 6; k++) { put16(img, STEP_TABLE + k * 12 + 2, 0x227); put16(img, STEP_TABLE + k * 12 + 4, 0); }
	return NULL;
}

const char *xdj_write_pictures(const xdj_pictures *p, unsigned char *img, size_t n) {
	static const unsigned ids[3] = {0x225, 0x226, 0x227};
	size_t offs[3];
	int i;
	if (p->kind == XDJ_FULL && p->count == 1 && p->len == FULL_BYTES) return write_full(p->px[0], img, n);
	for (i = 0; i < 3; i++) {
		size_t d = TABLE + ids[i] * 44, off;
		if (d + 0x24 > n) return "the start-up logo was not found.";
		off = TABLE + u32(img, d + 0x20);
		if (u16(img, d + 4) != LOGO_W || u16(img, d + 6) != LOGO_H || img[d + 0x18] != 2 || off + LOGO_BYTES > n)
			return "the start-up logo was not found.";
		offs[i] = off;
	}
	if (p->count != 3 || p->len != LOGO_BYTES) return "the logo could not be converted.";
	for (i = 0; i < 3; i++) memcpy(img + offs[i], p->px[i], LOGO_BYTES);
	return NULL;
}
