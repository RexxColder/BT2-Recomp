/* Compatibilidad Windows/Linux del setup: archivos UTF-8, stat de 64 bits, mkdir/unlink/rename,
 * reemplazo atómico (MoveFileExW) y rutas absolutas. En Linux todo es un alias fino de POSIX. */
#ifndef BT2_WIN_COMPAT_H
#define BT2_WIN_COMPAT_H

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <direct.h>
#include <io.h>
#include <sys/stat.h>
#include <wchar.h>

#define strcasecmp _stricmp
#define strncasecmp _strnicmp

static inline wchar_t *bt2_utf8_to_wide(const char *s)
{
    int n;
    wchar_t *w;
    if (s == NULL) {
        return NULL;
    }
    n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (n <= 0) {
        return NULL;
    }
    w = (wchar_t *)malloc((size_t)n * sizeof(wchar_t));
    if (w == NULL) {
        return NULL;
    }
    if (MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n) <= 0) {
        free(w);
        return NULL;
    }
    return w;
}

static inline char *bt2_wide_to_utf8_alloc(const wchar_t *w)
{
    int n;
    char *s;
    if (w == NULL) {
        return NULL;
    }
    n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    if (n <= 0) {
        return NULL;
    }
    s = (char *)malloc((size_t)n);
    if (s == NULL) {
        return NULL;
    }
    if (WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL) <= 0) {
        free(s);
        return NULL;
    }
    return s;
}

static inline FILE *bt2_fopen(const char *path, const char *mode)
{
    wchar_t *wp = bt2_utf8_to_wide(path);
    wchar_t *wm = bt2_utf8_to_wide(mode);
    FILE *f = NULL;
    if (wp != NULL && wm != NULL) {
        f = _wfopen(wp, wm);
    } else {
        errno = EINVAL;
    }
    free(wp);
    free(wm);
    return f;
}

typedef struct _stat64 bt2_stat_t;

static inline int bt2_stat_path(const char *path, bt2_stat_t *st)
{
    wchar_t *w = bt2_utf8_to_wide(path);
    int r;
    if (w == NULL) {
        errno = EINVAL;
        return -1;
    }
    r = _wstat64(w, st);
    free(w);
    return r;
}

static inline int bt2_lstat_path(const char *path, bt2_stat_t *st)
{
    return bt2_stat_path(path, st);
}

#define BT2_S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#define BT2_S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)

static inline int bt2_mkdir(const char *path)
{
    wchar_t *w = bt2_utf8_to_wide(path);
    int r;
    if (w == NULL) {
        errno = EINVAL;
        return -1;
    }
    r = _wmkdir(w);
    free(w);
    return r;
}

static inline int bt2_unlink(const char *path)
{
    wchar_t *w = bt2_utf8_to_wide(path);
    int r;
    if (w == NULL) {
        errno = EINVAL;
        return -1;
    }
    r = _wunlink(w);
    free(w);
    return r;
}

/* rename() en Windows no pisa un destino existente; MoveFileExW con REPLACE_EXISTING sí. */
static inline int bt2_rename_replace(const char *from, const char *to)
{
    wchar_t *wf = bt2_utf8_to_wide(from);
    wchar_t *wt = bt2_utf8_to_wide(to);
    BOOL ok = FALSE;
    DWORD e = 0;
    if (wf != NULL && wt != NULL) {
        ok = MoveFileExW(wf, wt, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        if (!ok) {
            e = GetLastError();
        }
    } else {
        e = ERROR_INVALID_PARAMETER;
    }
    free(wf);
    free(wt);
    if (ok) {
        return 0;
    }
    if (e == ERROR_ACCESS_DENIED) {
        errno = EACCES;
    } else if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) {
        errno = ENOENT;
    } else if (e == ERROR_DISK_FULL || e == ERROR_HANDLE_DISK_FULL) {
        errno = ENOSPC;
    } else if (e == ERROR_ALREADY_EXISTS) {
        errno = EEXIST;
    } else if (e == ERROR_INVALID_PARAMETER) {
        errno = EINVAL;
    } else {
        errno = EIO;
    }
    return -1;
}

/* realpath() de POSIX: ruta absoluta normalizada, tiene que existir; salida UTF-8 con '/' como separador. */
static inline int bt2_realpath(const char *path, char *out, size_t outsz)
{
    wchar_t *w;
    wchar_t *full;
    DWORD n, got, attr;
    int need;
    size_t i;

    if (path == NULL || path[0] == '\0') {
        errno = ENOENT;
        return -1;
    }
    w = bt2_utf8_to_wide(path);
    if (w == NULL) {
        errno = EINVAL;
        return -1;
    }
    attr = GetFileAttributesW(w);
    if (attr == INVALID_FILE_ATTRIBUTES) {
        free(w);
        errno = ENOENT;
        return -1;
    }
    n = GetFullPathNameW(w, 0, NULL, NULL);
    if (n == 0) {
        free(w);
        return -1;
    }
    full = (wchar_t *)malloc((size_t)n * sizeof(wchar_t));
    if (full == NULL) {
        free(w);
        errno = ENOMEM;
        return -1;
    }
    got = GetFullPathNameW(w, n, full, NULL);
    free(w);
    if (got == 0 || got >= n) {
        free(full);
        return -1;
    }
    need = WideCharToMultiByte(CP_UTF8, 0, full, -1, NULL, 0, NULL, NULL);
    if (need <= 0) {
        free(full);
        return -1;
    }
    if ((size_t)need > outsz) {
        free(full);
        errno = ENAMETOOLONG;
        return -1;
    }
    WideCharToMultiByte(CP_UTF8, 0, full, -1, out, need, NULL, NULL);
    free(full);
    for (i = 0; out[i] != '\0'; i++) {
        if (out[i] == '\\') {
            out[i] = '/';
        }
    }
    return 0;
}

static inline struct tm *bt2_localtime_r(const time_t *t, struct tm *out)
{
    return localtime_s(out, t) == 0 ? out : NULL;
}
#define localtime_r(t, out) bt2_localtime_r((t), (out))

#define bt2_fseeko _fseeki64
#define bt2_ftello _ftelli64

#else /* !_WIN32 */

#include <dirent.h>
#include <limits.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

/* realpath es XSI: con _POSIX_C_SOURCE solo (C, no C++) glibc no lo declara en stdlib.h. */
extern char *realpath(const char *, char *);

typedef struct stat bt2_stat_t;

static inline int bt2_stat_path(const char *path, bt2_stat_t *st) { return stat(path, st); }
static inline int bt2_lstat_path(const char *path, bt2_stat_t *st) { return lstat(path, st); }

#define BT2_S_ISREG(m) S_ISREG(m)
#define BT2_S_ISDIR(m) S_ISDIR(m)

static inline int bt2_mkdir(const char *path) { return mkdir(path, 0755); }
static inline int bt2_unlink(const char *path) { return unlink(path); }
static inline int bt2_rename_replace(const char *from, const char *to) { return rename(from, to); }

static inline int bt2_realpath(const char *path, char *out, size_t outsz)
{
    char *r = realpath(path, out);
    if (r == NULL) {
        return -1;
    }
    if (strlen(out) >= outsz) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
}

#define bt2_fopen fopen
#define bt2_fseeko fseeko
#define bt2_ftello ftello

static inline struct tm *bt2_localtime_r(const time_t *t, struct tm *out) { return localtime_r(t, out); }
#define localtime_r(t, out) bt2_localtime_r((t), (out))

#endif

#endif /* BT2_WIN_COMPAT_H */
