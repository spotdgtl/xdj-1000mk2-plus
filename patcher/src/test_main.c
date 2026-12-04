/* The shared core as a command-line program for macOS and Linux (build/xdjtest on the Mac, build-linux.sh on Linux):
 *   xdj-plus [--logo picture.png] <XDJ1KMK2.UPD>
 * Prints what the Windows program shows in its log, like the Mac app's --cli (the picture's shape picks logo or full
 * screen). Exit 0 on success, 1 after a stop, 2 for a usage error. PNG only here; the Windows program also opens JPEG. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"

static void out(const char *s, void *ctx) { (void)ctx; fputs(s, stdout); fflush(stdout); }

static int load_picture(const char *path, xdj_pictures *p) {
	FILE *f = fopen(path, "rb");
	unsigned char *d = NULL;
	size_t n = 0, cap = 0, k;
	xdj_image im;
	const char *why;
	int kind;
	if (f) {
		for (;;) {
			if (n == cap) {
				unsigned char *nd = realloc(d, cap = cap ? cap * 2 : 1 << 20);
				if (!nd) break;
				d = nd;
			}
			k = fread(d + n, 1, cap - n, f);
			n += k;
			if (!k) break;
		}
		fclose(f);
	}
	if (!d || xdj_png_load(d, n, &im, &why)) {
		free(d);
		printf("this image could not be opened. Use a PNG.\n");
		return -1;
	}
	free(d);
	kind = xdj_auto_kind(im.w, im.h);
	printf("%s\n\n", xdj_note(im.w, im.h, kind));
	if (xdj_convert(&im, kind, p)) { xdj_image_free(&im); printf("the logo could not be converted.\n"); return -1; }
	xdj_image_free(&im);
	return 0;
}

int main(int argc, char **argv) {
	int i, ok;
	const char *src = NULL, *logo = NULL;
	char *w = NULL;
	xdj_pictures pics;
	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--logo") && i + 1 < argc) logo = argv[++i];
		else if (!src && argv[i][0] != '-') src = argv[i];
		else { src = NULL; break; }
	}
	if (!src) {
		fprintf(stderr, "usage: xdj-plus [--logo picture.png] XDJ1KMK2.UPD\n");
		return 2;
	}
	if (logo && load_picture(logo, &pics)) return 1;
	ok = xdj_run(src, logo ? &pics : NULL, out, NULL, &w, NULL);
	if (logo) xdj_pictures_free(&pics);
	free(w);
	return ok ? 0 : 1;
}
