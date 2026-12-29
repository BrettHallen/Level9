/* ex_card.c - files in \LEVEL9\ and its folders on the SD card, and the C library's file calls on top of them.
 * The card routines are from homebrew/forth/hal/ex_card.c in https://github.com/BrettHallen/Casio_Ex-word.
 *
 * The OS's file calls are used in the plainest way that is known to work: whole files, read or written from start to end, one
 * open at a time. A file that is replaced is never lost: the new one is first written to SAVE.TMP and checked, then it replaces
 * the old file, is checked again, and only then SAVE.TMP is deleted. */
#include <errno.h>
#include <fcntl.h>
#include <reent.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include "ex.h"

#define CHUNK 0x4000
enum { E_NOMEM = 1, E_NOTFOUND, E_IO, E_FULL, E_NAME, E_NOTREADY };
const char *ex_error(int e)
{
	static const char *const text[] = { "", "Not enough memory", "File not found", "The card can't be read or checked", "The card is full",
		"Not a usable file name", "No card, or no \\LEVEL9\\ folder on it" };
	return text[e];
}

char ex_dir[sizeof DIR + MAXNAME + 1] = DIR;

/* A name -> the path in the game's folder. No other folders, no drives */
bool ex_path(char *to, const char *name)
{
	size_t n = strlen(name), i;
	if (!n || n > MAXNAME || strchr("._", name[0]) || name[n - 1] == '.') return false;
	for (i = 0; i < n; i++) if ((u8)name[i] <= ' ' || (u8)name[i] > 126 || strchr("\\/:\"<>|*?", name[i])) return false;
	strcpy(to, ex_dir);
	strcat(to, name);
	return true;
}
/* ---- whole files ---- */
int ex_read(const char *path, u8 **data, size_t *size)
{
	int fd = sys_open(path, 1), n, got, at = 0;
	if (fd < 0) return E_NOTFOUND;
	n = sys_get_filesize(fd);
	*data = n < 0 ? 0 : malloc((size_t)n + 1);
	if (!*data) { sys_close(fd); return n < 0 ? E_IO : E_NOMEM; }
	while (at < n) {
		got = sys_read(fd, *data + at, n - at > CHUNK ? CHUNK : n - at);
		if (got <= 0) { sys_close(fd); free(*data); return E_IO; }
		at += got;
	}
	sys_close(fd);
	*size = (size_t)n;
	return 0;
}
static int card_put(const char *path, const u8 *data, size_t size)
{
	static u8 back[CHUNK];
	int fd, n, e = 0; size_t at;
	sys_delete(path);
	if (sys_create(path, 1) < 0 || (fd = sys_open(path, 2)) < 0) return E_NOTREADY;      /* no card, or no LEVEL9 folder */
	for (at = 0; !e && at < size; at += (size_t)n) {
		n = size - at > CHUNK ? CHUNK : (int)(size - at);
		if (sys_write(fd, data + at, n) != n) e = E_FULL;
	}
	sys_close(fd);
	if (e) { sys_delete(path); return e; }
	if ((fd = sys_open(path, 1)) < 0) return E_IO;
	if (sys_get_filesize(fd) != (int)size) e = E_IO;
	for (at = 0; !e && at < size; at += (size_t)n) {
		n = size - at > CHUNK ? CHUNK : (int)(size - at);
		if (sys_read(fd, back, n) != n || memcmp(back, data + at, (size_t)n)) e = E_IO;
	}
	sys_close(fd);
	return e;
}
static bool card_has(const char *path)
{
	int fd = sys_open(path, 1);
	if (fd >= 0) sys_close(fd);
	return fd >= 0;
}
int ex_write(const char *path, const void *data, size_t size)
{
	char tmp[sizeof ex_dir + 8]; int e;
	if (!card_has(path)) return card_put(path, data, size);
	strcpy(tmp, ex_dir);
	strcat(tmp, "SAVE.TMP");
	if ((e = card_put(tmp, data, size))) return e;
	if ((e = card_put(path, data, size))) return e;         /* SAVE.TMP stays: it has the saved game */
	sys_delete(tmp);
	return 0;
}

/* ---- what the C library asks for. fopen() only reads: the game and script files. Saved games go through ex_write() ---- */
#define FILES 4
static struct { u8 *data; size_t size, at; } files[FILES];      /* C library number 3 is files[0] */
static int bad(struct _reent *r, int why) { r->_errno = why; return -1; }
static bool is_file(int fd) { return fd >= 3 && fd < 3 + FILES && files[fd - 3].data; }

int _open_r(struct _reent *r, const char *path, int flags, int mode)
{
	int i, e; (void)mode;
	if ((flags & O_ACCMODE) != O_RDONLY) return bad(r, EACCES);
	for (i = 0; i < FILES && files[i].data; i++) ;
	if (i == FILES) return bad(r, EMFILE);
	if ((e = ex_read(path, &files[i].data, &files[i].size))) { files[i].data = 0; return bad(r, e == E_NOTFOUND ? ENOENT : e == E_NOMEM ? ENOMEM : EIO); }
	files[i].at = 0;
	return i + 3;
}
int _close_r(struct _reent *r, int fd)
{
	if (!is_file(fd)) return bad(r, EBADF);
	free(files[fd - 3].data);
	files[fd - 3].data = 0;
	return 0;
}
_ssize_t _read_r(struct _reent *r, int fd, void *to, size_t n)
{
	size_t left;
	if (!is_file(fd)) return bad(r, EBADF);
	left = files[fd - 3].size - files[fd - 3].at;
	if (n > left) n = left;
	memcpy(to, files[fd - 3].data + files[fd - 3].at, n);
	files[fd - 3].at += n;
	return (_ssize_t)n;
}
_off_t _lseek_r(struct _reent *r, int fd, _off_t at, int how)
{
	if (!is_file(fd)) return bad(r, EBADF);
	if (how == SEEK_CUR) at += (_off_t)files[fd - 3].at;
	if (how == SEEK_END) at += (_off_t)files[fd - 3].size;
	if (at < 0 || (size_t)at > files[fd - 3].size) return bad(r, EINVAL);
	files[fd - 3].at = (size_t)at;
	return at;
}
_ssize_t _write_r(struct _reent *r, int fd, const void *from, size_t n)
{
	size_t i;
	if (fd != 1 && fd != 2) return bad(r, EBADF);
	for (i = 0; i < n; i++) ex_putc(((const u8 *)from)[i]);         /* the interpreter's "out of memory" messages */
	return (_ssize_t)n;
}
int _fstat_r(struct _reent *r, int fd, struct stat *st)
{
	memset(st, 0, sizeof *st);
	if (fd >= 0 && fd < 3) { st->st_mode = S_IFCHR; return 0; }
	if (!is_file(fd)) return bad(r, EBADF);
	st->st_mode = S_IFREG;
	st->st_size = (_off_t)files[fd - 3].size;
	return 0;
}
int _isatty_r(struct _reent *r, int fd) { (void)r; return fd >= 0 && fd < 3; }
int _gettimeofday_r(struct _reent *r, struct timeval *tv, void *tz)
{
	int t[6]; (void)r; (void)tz;
	ex_clock(t);                                            /* only seeds the random numbers, so months of 31 days will do */
	tv->tv_sec = ((((t[0] - 1970) * 12 + t[1]) * 31 + t[2]) * 24 + t[3]) * 3600 + t[4] * 60 + t[5];
	tv->tv_usec = 0;
	return 0;
}
void *_sbrk_r(struct _reent *r, ptrdiff_t n)
{
	static char *top;
	char *was;
	if (!top) top = E->heap;
	was = top;
	if (n > E->heap_end - top || n < E->heap - top) { r->_errno = ENOMEM; return (void *)-1; }
	top += n;
	return was;
}
int _kill_r(struct _reent *r, int pid, int sig) { (void)r; (void)pid; (void)sig; return -1; }
pid_t _getpid_r(struct _reent *r) { (void)r; return 1; }
