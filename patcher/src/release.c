/* Newer builds from GitHub: the same rules as the Python patcher's newer() (patcher/template.py) and the Mac app's
 * Release.swift. The download itself is the caller's (WinHTTP in win.c, curl in test_main.c): xdj_fetch_fn. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"
#include "patchdata.h"

int xdj_downloads_enabled(void) { return XDJ_PUBLIC_KEY[0] != 0 && XDJ_RELEASE_URL[0] != 0; }

void xdj_release_free(xdj_release *r) {
	if (r) { free(r->patch); memset(r, 0, sizeof *r); }
}

/* ---- a small JSON reader: enough for manifest.json (objects, strings without escapes, integers, true/false) ---- */

static const char *ws(const char *p, const char *e) {
	while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++;
	return p;
}
static const char *skip_value(const char *p, const char *e, int depth);
static const char *skip_string(const char *p, const char *e) {
	if (p >= e || *p != '"') return NULL;
	for (p++; p < e; p++) {
		if (*p == '\\') { if (++p >= e) return NULL; continue; }
		if (*p == '"') return p + 1;
	}
	return NULL;
}
static const char *skip_value(const char *p, const char *e, int depth) {
	p = ws(p, e);
	if (p >= e || depth > 16) return NULL;
	if (*p == '"') return skip_string(p, e);
	if (*p == '{' || *p == '[') {
		char close = *p == '{' ? '}' : ']';
		p = ws(p + 1, e);
		if (p < e && *p == close) return p + 1;
		for (;;) {
			if (close == '}') {
				if (!(p = skip_string(ws(p, e), e))) return NULL;
				p = ws(p, e);
				if (p >= e || *p != ':') return NULL;
				p++;
			}
			if (!(p = skip_value(p, e, depth + 1))) return NULL;
			p = ws(p, e);
			if (p < e && *p == ',') { p++; continue; }
			if (p < e && *p == close) return p + 1;
			return NULL;
		}
	}
	while (p < e && (*p == '-' || *p == '+' || *p == '.' || (*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'z') ||
	                 *p == 'E'))
		p++;
	return p;
}
/* The value of key in the object starting at obj (p..e), or NULL. */
static const char *member(const char *obj, const char *e, const char *key) {
	const char *p = ws(obj, e), *k, *ke;
	size_t kl = strlen(key);
	if (!p || p >= e || *p != '{') return NULL;
	p = ws(p + 1, e);
	if (p < e && *p == '}') return NULL;
	for (;;) {
		k = ws(p, e);
		if (!(ke = skip_string(k, e))) return NULL;
		p = ws(ke, e);
		if (p >= e || *p != ':') return NULL;
		p = ws(p + 1, e);
		if ((size_t)(ke - k) == kl + 2 && !memcmp(k + 1, key, kl)) return p;
		if (!(p = skip_value(p, e, 1))) return NULL;
		p = ws(p, e);
		if (p < e && *p == ',') { p++; continue; }
		return NULL;
	}
}
static int get_str(const char *v, const char *e, char *out, size_t n) {
	const char *end;
	if (!v || !(end = skip_string(v, e)) || (size_t)(end - v - 2) >= n || memchr(v + 1, '\\', (size_t)(end - v - 2)))
		return 0;
	memcpy(out, v + 1, (size_t)(end - v - 2));
	out[end - v - 2] = 0;
	return 1;
}
static int get_int(const char *v, const char *e, long *out) {
	long x = 0;
	int any = 0;
	if (!v) return 0;
	for (; v < e && *v >= '0' && *v <= '9'; v++, any = 1) {
		if (x > 100000000L) return 0;
		x = x * 10 + (*v - '0');
	}
	*out = x;
	return any;
}
static int get_bool(const char *v, const char *e, int *out) {
	if (v && e - v >= 4 && !memcmp(v, "true", 4)) { *out = 1; return 1; }
	if (v && e - v >= 5 && !memcmp(v, "false", 5)) { *out = 0; return 1; }
	return 0;
}
static int is_hex64(const char *s) {
	int i;
	for (i = 0; i < 64; i++)
		if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) return 0;
	return s[64] == 0;
}

/* ---- base64 (manifest.sig) and hex (the public key) ---- */

static int b64(const unsigned char *s, size_t n, unsigned char *out, size_t cap, size_t *len) {
	unsigned v = 0;
	int bits = 0, pad = 0;
	size_t i, o = 0;
	for (i = 0; i < n; i++) {
		int c = s[i], d;
		if (c == '\n' || c == '\r' || c == ' ') continue;
		if (c == '=') { pad++; continue; }
		if (pad) return 0;
		if (c >= 'A' && c <= 'Z') d = c - 'A';
		else if (c >= 'a' && c <= 'z') d = c - 'a' + 26;
		else if (c >= '0' && c <= '9') d = c - '0' + 52;
		else if (c == '+') d = 62;
		else if (c == '/') d = 63;
		else return 0;
		v = v << 6 | (unsigned)d; bits += 6;
		if (bits >= 8) { bits -= 8; if (o >= cap) return 0; out[o++] = (unsigned char)(v >> bits); }
	}
	*len = o;
	return 1;
}
static int unhex32(const char *s, unsigned char out[32]) {
	int i;
	for (i = 0; i < 64; i++) {
		int c = s[i], d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
		if (d < 0) return 0;
		if (i & 1) out[i / 2] |= (unsigned char)d; else out[i / 2] = (unsigned char)(d << 4);
	}
	return s[64] == 0;
}

static void hex(const unsigned char *d, size_t n, char *out) {
	static const char h[] = "0123456789abcdef";
	size_t i;
	for (i = 0; i < n; i++) { out[2 * i] = h[d[i] >> 4]; out[2 * i + 1] = h[d[i] & 15]; }
	out[2 * n] = 0;
}

#define NOTE(...) do { snprintf(note, noten, __VA_ARGS__); goto done; } while (0)

int xdj_newer(xdj_fetch_fn fetch, void *fctx, xdj_release *rel, char *note, size_t noten) {
	unsigned char *raw = NULL, *sigtext = NULL, *blob = NULL, sig[64], pk[32], h[32];
	size_t rawn = 0, sign = 0, blobn = 0, siglen = 0;
	char base[512], url[640], ver[32], bld[32], name[128], psha[65], imgsha[65], updsha[65], ssu[65], ssi[65], enc[32], got[65];
	const char *env = getenv("XDJ_PLUS_RELEASE_URL"), *e, *j, *stock, *res, *pat;
	long format, seq, minEngine, size;
	int picture, r, ok = 0;

	memset(rel, 0, sizeof *rel);
	if (noten) note[0] = 0;
	if (!xdj_downloads_enabled()) return 0;
	snprintf(base, sizeof base, "%s", env && *env ? env : XDJ_RELEASE_URL);
	if (strlen(base) + 1 < sizeof base && base[strlen(base) - 1] != '/') strcat(base, "/");

	snprintf(url, sizeof url, "%smanifest.json", base);
	r = fetch(url, 65536, &raw, &rawn, fctx);
	if (r == 0) {
		snprintf(url, sizeof url, "%smanifest.sig", base);
		r = fetch(url, 1024, &sigtext, &sign, fctx);
	}
	if (r == 1) NOTE("could not check (the server answered with an error)");
	if (r != 0) NOTE("could not check (no internet?)");
	if (!b64(sigtext, sign, sig, sizeof sig, &siglen) || siglen != 64 || !unhex32(XDJ_PUBLIC_KEY, pk) ||
	    !xdj_ed25519_verify(pk, raw, rawn, sig))
		NOTE("the published build is not signed by this project, ignored");

	j = (const char *)raw; e = j + rawn;
	if (!get_int(member(j, e, "format"), e, &format)) NOTE("the published build could not be read, ignored");
	if (format != 1) NOTE("the published build needs a newer version of this program");
	stock = member(j, e, "stock"); res = member(j, e, "result"); pat = member(j, e, "patch");
	if (!get_int(member(j, e, "seq"), e, &seq) || !get_int(member(j, e, "min_engine"), e, &minEngine) ||
	    !get_str(member(j, e, "version"), e, ver, sizeof ver) || !get_str(member(j, e, "build"), e, bld, sizeof bld) ||
	    !get_bool(member(j, e, "start_up_picture"), e, &picture) || !stock || !res || !pat ||
	    !get_str(member(stock, e, "upd_sha256"), e, ssu, sizeof ssu) ||
	    !get_str(member(stock, e, "img_sha256"), e, ssi, sizeof ssi) ||
	    !get_str(member(res, e, "img_sha256"), e, imgsha, sizeof imgsha) || !is_hex64(imgsha) ||
	    !get_str(member(res, e, "upd_sha256"), e, updsha, sizeof updsha) || !is_hex64(updsha) ||
	    !get_str(member(pat, e, "file"), e, name, sizeof name) || !get_int(member(pat, e, "size"), e, &size) ||
	    !get_str(member(pat, e, "sha256"), e, psha, sizeof psha) || !is_hex64(psha) ||
	    !get_str(member(pat, e, "encoding"), e, enc, sizeof enc) || strcmp(enc, "zlib-xor"))
		NOTE("the published build could not be read, ignored");
	if (seq <= XDJ_SEQ) NOTE("none newer");
	if (minEngine > XDJ_ENGINE)
		NOTE("%s needs a newer version of this program; get it from the project's GitHub page", ver);
	if (strcmp(ssu, XDJ_STOCK_UPD_SHA) || strcmp(ssi, XDJ_STOCK_IMG_SHA))
		NOTE("the published build is for a different file, ignored");
	if (strncmp(name, "plus-patch-", 11) || strpbrk(name, "/\\?#%") || size <= 0)
		NOTE("the published build could not be read, ignored");

	snprintf(url, sizeof url, "%s%s", base, name);
	if (fetch(url, (size_t)size, &blob, &blobn, fctx) != 0) NOTE("the download of %s failed", ver);
	xdj_sha256(blob, blobn, h);
	hex(h, 32, got);
	if (blobn != (size_t)size || strcmp(got, psha)) NOTE("the download of %s was damaged, ignored", ver);

	snprintf(rel->version, sizeof rel->version, "%s", ver);
	snprintf(rel->build, sizeof rel->build, "%s", bld);
	rel->seq = seq;
	memcpy(rel->img_sha, imgsha, 65);
	memcpy(rel->upd_sha, updsha, 65);
	rel->patch = blob; rel->patch_len = blobn; blob = NULL;
	rel->picture = picture;
	ok = 1;
done:
	free(raw); free(sigtext); free(blob);
	return ok;
}

/* ---- a newer version of this program ---- */

static void release_base(char *base, size_t n) {
	const char *env = getenv("XDJ_PLUS_RELEASE_URL");
	snprintf(base, n, "%s", env && *env ? env : XDJ_RELEASE_URL);
	if (strlen(base) + 1 < n && base[strlen(base) - 1] != '/') strcat(base, "/");
}

/* XDJ_APP_BUILD as text inside the program, so publish/mk_manifest.py reads the app build from the .exe itself instead
 * of a number typed by hand (a typed number higher than this one would offer the same update again and again). */
#define XDJ_STR2(x) #x
#define XDJ_STR(x) XDJ_STR2(x)
const char xdj_app_build_mark[] = "XDJ-APP-BUILD=" XDJ_STR(XDJ_APP_BUILD) ";";

int xdj_app_newer(xdj_fetch_fn fetch, void *fctx, const char *platform, xdj_appupd *u, char *note, size_t noten) {
	unsigned char *raw = NULL, *sigtext = NULL, sig[64], pk[32];
	size_t rawn = 0, sign = 0, siglen = 0;
	char base[512], url[640];
	const char *e, *j, *apps, *a;
	int r, ok = 0;
	size_t fl;

	memset(u, 0, sizeof *u);
	if (noten) note[0] = 0;
	if (!xdj_downloads_enabled()) return 0;
	release_base(base, sizeof base);
	snprintf(url, sizeof url, "%smanifest.json", base);
	r = fetch(url, 65536, &raw, &rawn, fctx);
	if (r == 0) {
		snprintf(url, sizeof url, "%smanifest.sig", base);
		r = fetch(url, 1024, &sigtext, &sign, fctx);
	}
	if (r == 1) NOTE("none published");
	if (r != 0) NOTE("could not check (no internet?)");
	if (!b64(sigtext, sign, sig, sizeof sig, &siglen) || siglen != 64 || !unhex32(XDJ_PUBLIC_KEY, pk) ||
	    !xdj_ed25519_verify(pk, raw, rawn, sig))
		NOTE("not signed by this project, ignored");
	j = (const char *)raw; e = j + rawn;
	if (!(apps = member(j, e, "apps")) || !(a = member(apps, e, platform))) NOTE("no app in this release");
	if (!get_str(member(a, e, "version"), e, u->version, sizeof u->version) ||
	    !get_int(member(a, e, "build"), e, &u->build) ||
	    !get_str(member(a, e, "file"), e, u->file, sizeof u->file) || !get_int(member(a, e, "size"), e, &u->size) ||
	    !get_str(member(a, e, "sha256"), e, u->sha256, sizeof u->sha256) || !is_hex64(u->sha256) || u->size <= 0)
		NOTE("the app entry could not be read, ignored");
	fl = strlen(u->file);
	if (strncmp(u->file, "XDJ-Plus-Firmware-Patcher-", 26) || strpbrk(u->file, "/\\?#%:") || fl < 31 ||
	    strcmp(u->file + fl - 4, ".exe"))
		NOTE("the app entry could not be read, ignored");
	if (u->build <= XDJ_APP_BUILD) NOTE("this app is up to date");
	ok = 1;
done:
	if (!ok) memset(u, 0, sizeof *u);
	free(raw); free(sigtext);
	return ok;
}

int xdj_app_download(xdj_fetch_fn fetch, void *fctx, const xdj_appupd *u, unsigned char **body, size_t *len) {
	char base[512], url[700], got[65];
	unsigned char h[32], *b = NULL;
	size_t n = 0;
	*body = NULL; *len = 0;
	if (!u->file[0] || u->size <= 0) return 0;
	release_base(base, sizeof base);
	snprintf(url, sizeof url, "%s%s", base, u->file);
	if (fetch(url, (size_t)u->size, &b, &n, fctx) != 0) return 0;
	xdj_sha256(b, n, h);
	hex(h, 32, got);
	if (n != (size_t)u->size || strcmp(got, u->sha256)) { free(b); return 0; }
	*body = b; *len = n;
	return 1;
}
