/* The shared core as a command-line program for macOS and Linux (build/xdjtest on the Mac, build-linux.sh on Linux):
 *   xdj-plus [--offline] [--logo picture.png] <XDJ1KMK2.UPD>
 * It first looks for a newer signed build on GitHub (release.c), fetched with the system's curl; --offline skips it.
 * Prints what the Windows program shows in its log, like the Mac app's --cli (the picture's shape picks logo or full
 * screen). Exit 0 on success, 1 after a stop, 2 for a usage error. PNG only here; the Windows program also opens JPEG. */
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "core.h"
#include "patchdata.h"

extern char **environ;

/* GET url with curl (no shell): 0 + body for HTTP 200, 1 for another status, -1 if curl failed or is missing. */
static int curl_fetch(const char *url, size_t limit, unsigned char **body, size_t *len, void *ctx) {
	const char *tmpdir = getenv("TMPDIR");
	char path[1024], lim[32], code[16] = "";
	int fd, pfd[2], st, ret = -1;
	pid_t pid;
	posix_spawn_file_actions_t fa;
	FILE *f;
	size_t n = 0, k;
	unsigned char *buf;
	(void)ctx;
	*body = NULL; *len = 0;
	snprintf(path, sizeof path, "%s/xdjplusXXXXXX", tmpdir && *tmpdir ? tmpdir : "/tmp");
	if ((fd = mkstemp(path)) < 0) return -1;
	close(fd);
	snprintf(lim, sizeof lim, "%lu", (unsigned long)limit);
	{
		char *args[] = {"curl", "-sL", "--proto", "=https,http", "--connect-timeout", "20", "--max-time", "120",
		                "--max-filesize", lim, "-A", "xdj-plus-patcher/" XDJ_VERSION, "-o", path, "-w", "%{http_code}",
		                (char *)url, NULL};
		if (pipe(pfd)) { unlink(path); return -1; }
		posix_spawn_file_actions_init(&fa);
		posix_spawn_file_actions_adddup2(&fa, pfd[1], 1);
		posix_spawn_file_actions_addclose(&fa, pfd[0]);
		if (posix_spawnp(&pid, "curl", &fa, NULL, args, environ)) {
			posix_spawn_file_actions_destroy(&fa); close(pfd[0]); close(pfd[1]); unlink(path); return -1;
		}
		posix_spawn_file_actions_destroy(&fa);
		close(pfd[1]);
		k = (size_t)read(pfd[0], code, sizeof code - 1);
		if (k < sizeof code) code[k] = 0;
		close(pfd[0]);
		waitpid(pid, &st, 0);
	}
	if (!WIFEXITED(st) || WEXITSTATUS(st) != 0 || !code[0] || !strcmp(code, "000")) goto out;
	if (strcmp(code, "200")) { ret = 1; goto out; }
	if (!(f = fopen(path, "rb"))) goto out;
	if (!(buf = malloc(limit + 1))) { fclose(f); goto out; }
	n = fread(buf, 1, limit + 1, f);
	fclose(f);
	if (n > limit) { free(buf); goto out; }
	*body = buf; *len = n;
	ret = 0;
out:
	unlink(path);
	return ret;
}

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
	int i, ok, offline = 0, got = 0;
	const char *src = NULL, *logo = NULL;
	xdj_release r;
	char note[256] = "";
	char *w = NULL;
	xdj_pictures pics;
	if (argc == 3 && !strcmp(argv[1], "--app-check")) {
		/* test only: what the Windows app does at start. Writes the verified new program to argv[2]. */
		xdj_appupd u;
		unsigned char *b;
		size_t n;
		FILE *f;
		if (!xdj_app_newer(curl_fetch, NULL, "windows", &u, note, sizeof note)) { printf("app: %s\n", note); return 3; }
		printf("app: %s (build %ld) offered, %s, %ld bytes\n", u.version, u.build, u.file, u.size);
		if (!xdj_app_download(curl_fetch, NULL, &u, &b, &n)) { printf("app: download failed or damaged\n"); return 4; }
		if (!(f = fopen(argv[2], "wb")) || fwrite(b, 1, n, f) != n || fclose(f)) return 5;
		printf("app: downloaded and checked, %zu bytes\n", n);
		free(b);
		return 0;
	}
	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--logo") && i + 1 < argc) logo = argv[++i];
		else if (!strcmp(argv[i], "--offline")) offline = 1;
		else if (!src && argv[i][0] != '-') src = argv[i];
		else { src = NULL; break; }
	}
	if (!src) {
		fprintf(stderr, "usage: xdj-plus [--offline] [--logo picture.png] XDJ1KMK2.UPD\n");
		return 2;
	}
	if (logo && load_picture(logo, &pics)) return 1;
	if (!offline) got = xdj_newer(curl_fetch, NULL, &r, note, sizeof note);
	ok = xdj_run(src, logo ? &pics : NULL, got ? &r : NULL, note, out, NULL, &w, NULL);
	if (got) xdj_release_free(&r);
	if (logo) xdj_pictures_free(&pics);
	free(w);
	return ok ? 0 : 1;
}
