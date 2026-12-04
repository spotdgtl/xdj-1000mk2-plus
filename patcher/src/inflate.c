/* A small zlib (RFC 1950) / deflate (RFC 1951) decoder for the patch data, so the program needs no zlib.
 * Canonical-Huffman decoding in the style of zlib's contrib/puff. The Adler-32 trailer is checked, and the patch
 * itself is checked again afterwards by the image hashes. */
#include <setjmp.h>
#include <string.h>
#include "core.h"

typedef struct {
	const unsigned char *in; size_t inlen, incnt;
	unsigned long bitbuf; int bitcnt;
	unsigned char *out; size_t outcap, outcnt;
	jmp_buf fail;
} St;

typedef struct { short count[16]; short symbol[288]; } Huff;

static int bits(St *s, int need) {
	unsigned long v = s->bitbuf;
	while (s->bitcnt < need) {
		if (s->incnt >= s->inlen) longjmp(s->fail, 1);
		v |= (unsigned long)s->in[s->incnt++] << s->bitcnt;
		s->bitcnt += 8;
	}
	s->bitbuf = v >> need;
	s->bitcnt -= need;
	return (int)(v & ((1UL << need) - 1));
}

static void stored(St *s) {
	unsigned len, nlen;
	s->bitbuf = 0; s->bitcnt = 0;
	if (s->incnt + 4 > s->inlen) longjmp(s->fail, 1);
	len = s->in[s->incnt] | s->in[s->incnt + 1] << 8;
	nlen = s->in[s->incnt + 2] | s->in[s->incnt + 3] << 8;
	s->incnt += 4;
	if (len != (~nlen & 0xffff) || s->incnt + len > s->inlen || s->outcnt + len > s->outcap) longjmp(s->fail, 1);
	memcpy(s->out + s->outcnt, s->in + s->incnt, len);
	s->incnt += len; s->outcnt += len;
}

static int decode(St *s, const Huff *h) {
	int code = 0, first = 0, index = 0, len, count;
	for (len = 1; len <= 15; len++) {
		code |= bits(s, 1);
		count = h->count[len];
		if (code - count < first) return h->symbol[index + (code - first)];
		index += count; first += count; first <<= 1; code <<= 1;
	}
	longjmp(s->fail, 1);
}

/* Returns the number of unused codes: 0 complete, >0 incomplete, <0 over-subscribed. */
static int construct(Huff *h, const short *length, int n) {
	int sym, len, left;
	short offs[16];
	for (len = 0; len < 16; len++) h->count[len] = 0;
	for (sym = 0; sym < n; sym++) h->count[length[sym]]++;
	if (h->count[0] == n) return 0;
	left = 1;
	for (len = 1; len < 16; len++) { left <<= 1; left -= h->count[len]; if (left < 0) return left; }
	offs[1] = 0;
	for (len = 1; len < 15; len++) offs[len + 1] = offs[len] + h->count[len];
	for (sym = 0; sym < n; sym++) if (length[sym]) h->symbol[offs[length[sym]]++] = (short)sym;
	return left;
}

static const short lbase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99,
                                115, 131, 163, 195, 227, 258};
static const short lext[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const short dbase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025,
                                1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const short dext[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12,
                               12, 13, 13};

static void codes(St *s, const Huff *lc, const Huff *dc) {
	int sym, len;
	size_t dist;
	for (;;) {
		sym = decode(s, lc);
		if (sym < 256) {
			if (s->outcnt >= s->outcap) longjmp(s->fail, 1);
			s->out[s->outcnt++] = (unsigned char)sym;
		} else if (sym == 256) {
			return;
		} else {
			sym -= 257;
			if (sym >= 29) longjmp(s->fail, 1);
			len = lbase[sym] + bits(s, lext[sym]);
			sym = decode(s, dc);
			if (sym >= 30) longjmp(s->fail, 1);
			dist = (size_t)(dbase[sym] + bits(s, dext[sym]));
			if (dist > s->outcnt || s->outcnt + len > s->outcap) longjmp(s->fail, 1);
			while (len--) { s->out[s->outcnt] = s->out[s->outcnt - dist]; s->outcnt++; }
		}
	}
}

static void fixed(St *s) {
	static Huff lc, dc;
	static int built = 0;
	if (!built) {
		short l[288];
		int i;
		for (i = 0; i < 144; i++) l[i] = 8;
		for (; i < 256; i++) l[i] = 9;
		for (; i < 280; i++) l[i] = 7;
		for (; i < 288; i++) l[i] = 8;
		construct(&lc, l, 288);
		for (i = 0; i < 30; i++) l[i] = 5;
		construct(&dc, l, 30);
		built = 1;
	}
	codes(s, &lc, &dc);
}

static void dynamic(St *s) {
	static const short order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
	short lengths[320];
	Huff lc, dc;
	int nlen = bits(s, 5) + 257, ndist = bits(s, 5) + 1, ncode = bits(s, 4) + 4, i, sym, len, err;
	if (nlen > 286 || ndist > 30) longjmp(s->fail, 1);
	for (i = 0; i < ncode; i++) lengths[order[i]] = (short)bits(s, 3);
	for (; i < 19; i++) lengths[order[i]] = 0;
	if (construct(&lc, lengths, 19) != 0) longjmp(s->fail, 1);
	i = 0;
	while (i < nlen + ndist) {
		sym = decode(s, &lc);
		if (sym < 16) { lengths[i++] = (short)sym; continue; }
		len = 0;
		if (sym == 16) { if (i == 0) longjmp(s->fail, 1); len = lengths[i - 1]; sym = 3 + bits(s, 2); }
		else if (sym == 17) sym = 3 + bits(s, 3);
		else sym = 11 + bits(s, 7);
		if (i + sym > nlen + ndist) longjmp(s->fail, 1);
		while (sym--) lengths[i++] = (short)len;
	}
	if (lengths[256] == 0) longjmp(s->fail, 1);
	err = construct(&lc, lengths, nlen);
	if (err < 0 || (err > 0 && nlen - lc.count[0] != 1)) longjmp(s->fail, 1);
	err = construct(&dc, lengths + nlen, ndist);
	if (err < 0 || (err > 0 && ndist - dc.count[0] != 1)) longjmp(s->fail, 1);
	codes(s, &lc, &dc);
}

/* Returns 0 and the decoded length in *outlen, or -1 if the data is damaged or does not fit in cap. */
int xdj_zlib_inflate(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *outlen) {
	St s;
	int last, type;
	unsigned long a = 1, b = 0, want;
	size_t i;
	if (n < 6 || (in[0] & 0x0f) != 8 || (in[0] >> 4) > 7 || ((in[0] << 8) | in[1]) % 31 != 0 || (in[1] & 0x20))
		return -1;
	memset(&s, 0, sizeof s);
	s.in = in; s.inlen = n - 4; s.incnt = 2; s.out = out; s.outcap = cap;
	if (setjmp(s.fail)) return -1;
	do {
		last = bits(&s, 1);
		type = bits(&s, 2);
		if (type == 0) stored(&s);
		else if (type == 1) fixed(&s);
		else if (type == 2) dynamic(&s);
		else return -1;
	} while (!last);
	for (i = 0; i < s.outcnt; i++) { a = (a + out[i]) % 65521; b = (b + a) % 65521; }
	want = (unsigned long)in[n - 4] << 24 | (unsigned long)in[n - 3] << 16 | (unsigned long)in[n - 2] << 8 | in[n - 1];
	if ((b << 16 | a) != want) return -1;
	*outlen = s.outcnt;
	return 0;
}
