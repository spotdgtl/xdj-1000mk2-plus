/* Compiles the patcher's own LZSS source (extracted unchanged into generated/lzss_patcher.c) into the app and
 * exposes its two static functions. The patcher's main() is renamed so it is never linked as the program entry. */
#define main xdj_lzss_unused_main
#include "lzss_patcher.c"
#undef main
#include "lzss_bridge.h"

size_t xdj_lzss_decode(const unsigned char *in, size_t n, unsigned char *out, size_t cap) {
	return decode(in, n, out, cap);
}
size_t xdj_lzss_encode(const unsigned char *in, size_t n, unsigned char *out) {
	return encode_opt(in, n, out);
}
