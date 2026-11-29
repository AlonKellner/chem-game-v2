// The files a test entry opens (Stage 118, tools/impact.py): a library inserted into an entry's process in the
// coverage tree (DYLD_INSERT_LIBRARIES, tools/cov_launcher.sh) that writes every path opened for reading to
// CHEM_TRACE_READS_FILE, a line each, and opens it as asked. dyld's interposing: the process's own calls to open
// and fopen (libc++'s streams' among them) come here first. Only the coverage tree builds it; no game code knows it.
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
	// (the raw open, not ours: no note of the note)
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
