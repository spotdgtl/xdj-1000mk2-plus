#include <stddef.h>
/* decode: out must hold cap bytes (the patcher uses n*20+4096). encode: out must hold n+n/8+64 bytes. */
size_t xdj_lzss_decode(const unsigned char *in, size_t n, unsigned char *out, size_t cap);
size_t xdj_lzss_encode(const unsigned char *in, size_t n, unsigned char *out);
