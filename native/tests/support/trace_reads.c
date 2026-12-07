// The files a test entry opens (Stage 118, tools/impact.py): a library inserted into an entry's process in the
// coverage tree (DYLD_INSERT_LIBRARIES on macOS, LD_PRELOAD on Linux: tools/cov_launcher.sh) that writes every path
// opened for reading to CHEM_TRACE_READS_FILE, a line each, and opens it as asked. On macOS dyld's interposing: the
// process's own calls to open and fopen (libc++'s streams' among them) come here first. (Stage 274) On Linux the
// preloaded library's own open, open64, openat, fopen and fopen64 (and the fortified __open_2) stand before libc's,
// each passing on to libc's by dlsym(RTLD_NEXT). Only the coverage tree builds it; no game code knows it.
#if defined(__linux__)
#define _GNU_SOURCE
#undef _FORTIFY_SOURCE // (glibc's fortified open is an inline wrapper of its own: ours must be the plain definition)
#include <dlfcn.h>
#endif
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void note(const char *path, int flags) {
	if (path == NULL || (flags & (O_WRONLY | O_RDWR)) != 0) {
		return;
	}
	const char *out = getenv("CHEM_TRACE_READS_FILE");
	if (out == NULL || strcmp(out, path) == 0) {
		return;
	}
	// (the raw open, not ours: no note of the note; on Linux ours notes only reads, and this one writes)
	int fd = open(out, O_WRONLY | O_CREAT | O_APPEND, 0644);
	if (fd < 0) {
		return;
	}
	char line[4096];
	int n = snprintf(line, sizeof line, "%s\n", path);
	if (n > 0 && n < (int)sizeof line) {
		if (write(fd, line, (size_t)n) < 0) {
			// (a note lost, as rare as a full disk: main's next mapping writes the entry's reads again)
		}
	}
	close(fd);
}

#if defined(__APPLE__)
static int traced_open(const char *path, int flags, ...) {
	int mode = 0;
	if (flags & O_CREAT) {
		va_list ap;
		va_start(ap, flags);
		mode = va_arg(ap, int);
		va_end(ap);
	}
	note(path, flags);
	return open(path, flags, mode);
}

static FILE *traced_fopen(const char *path, const char *mode) {
	note(path, (mode != NULL && (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+'))) ? O_WRONLY : O_RDONLY);
	return fopen(path, mode);
}

typedef struct {
	const void *replacement;
	const void *replacee;
} interpose_t;

__attribute__((used)) static const interpose_t interposers[] __attribute__((section("__DATA,__interpose"))) = {
	{ (const void *)traced_open, (const void *)open },
	{ (const void *)traced_fopen, (const void *)fopen },
};
#elif defined(__linux__)

static int mode_of(int flags, va_list ap) {
	return (flags & O_CREAT) || (flags & O_TMPFILE) == O_TMPFILE ? va_arg(ap, int) : 0;
}

typedef int (*open_fn)(const char *, int, ...);
typedef int (*openat_fn)(int, const char *, int, ...);
typedef int (*open2_fn)(const char *, int);
typedef FILE *(*fopen_fn)(const char *, const char *);

// (libc's own, found once: the next definition after this library's)
#define CHEM_NEXT(name, type) \
	static type next_##name = NULL; \
	if (next_##name == NULL) \
		next_##name = (type)dlsym(RTLD_NEXT, #name)

int open(const char *path, int flags, ...) {
	CHEM_NEXT(open, open_fn);
	va_list ap;
	va_start(ap, flags);
	const int mode = mode_of(flags, ap);
	va_end(ap);
	note(path, flags);
	return next_open(path, flags, mode);
}

int open64(const char *path, int flags, ...) {
	CHEM_NEXT(open64, open_fn);
	va_list ap;
	va_start(ap, flags);
	const int mode = mode_of(flags, ap);
	va_end(ap);
	note(path, flags);
	return next_open64(path, flags, mode);
}

int openat(int dir, const char *path, int flags, ...) {
	CHEM_NEXT(openat, openat_fn);
	va_list ap;
	va_start(ap, flags);
	const int mode = mode_of(flags, ap);
	va_end(ap);
	note(path, flags);
	return next_openat(dir, path, flags, mode);
}

int __open_2(const char *path, int flags) {
	CHEM_NEXT(__open_2, open2_fn);
	note(path, flags);
	return next___open_2(path, flags);
}

static int flags_of(const char *mode) {
	return (mode != NULL && (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+'))) ? O_WRONLY : O_RDONLY;
}

FILE *fopen(const char *path, const char *mode) {
	CHEM_NEXT(fopen, fopen_fn);
	note(path, flags_of(mode));
	return next_fopen(path, mode);
}

FILE *fopen64(const char *path, const char *mode) {
	CHEM_NEXT(fopen64, fopen_fn);
	note(path, flags_of(mode));
	return next_fopen64(path, mode);
}
#endif
