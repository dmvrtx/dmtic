#ifndef DMTIC_POSIX_COMPAT_H
#define DMTIC_POSIX_COMPAT_H

#ifdef DMTIC_POSIX

/* Include before other system headers (strict C builds need POSIX.1-2008). */
#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE 700
#endif
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define stricmp  strcasecmp
#define strnicmp strncasecmp

#define _A_NORMAL 0x00
#define _A_RDONLY 0x01
#define _A_HIDDEN 0x02
#define _A_SYSTEM 0x04
#define _A_VOLID  0x08
#define _A_SUBDIR 0x10
#define _A_ARCH   0x20

struct find_t {
    char name[NAME_MAX + 1];
    unsigned attrib;

    /* Private search state; do not copy a live find_t. */
    DIR *dir;
    char *pattern;
    unsigned mask;
};

struct dosdate_t {
    unsigned char day, month;
    unsigned short year;
    unsigned char dayofweek;
};

struct dostime_t {
    unsigned char hour, minute, second, hsecond;
};

struct diskfree_t {
    unsigned long long total_clusters, avail_clusters;
    unsigned long long sectors_per_cluster, bytes_per_sector;
};

static inline unsigned dmtic_posix_attrib(const char *name, size_t length,
                                         mode_t mode)
{
    unsigned attr = _A_NORMAL;

    if (S_ISDIR(mode))
        attr |= _A_SUBDIR;
    else if (!S_ISREG(mode))
        attr |= _A_SYSTEM;

    if (!(mode & (S_IWUSR | S_IWGRP | S_IWOTH)))
        attr |= _A_RDONLY;
    if (length > 1 && name[0] == '.' && !(length == 2 && name[1] == '.'))
        attr |= _A_HIDDEN;

    /* POSIX has no DOS archive bit; ordinary writable files are normal. */
    return attr;
}

static inline unsigned _dos_getfileattr(const char *path, unsigned *attr)
{
    struct stat st;
    const char *name, *end = path + strlen(path);

    *attr = _A_NORMAL;
    if (stat(path, &st) == -1)
        return (unsigned)errno;

    /* Ignore trailing POSIX separators when looking for a dot basename. */
    while (end > path && end[-1] == '/')
        --end;
    name = end;
    while (name > path && name[-1] != '/')
        --name;
    *attr = dmtic_posix_attrib(name, (size_t)(end - name), st.st_mode);
    return 0;
}

/* Only read-only is mutable; hidden is inferred from the basename. */
static inline unsigned _dos_setfileattr(const char *path, unsigned attr)
{
    struct stat st;
    mode_t mode;

    if (stat(path, &st) == -1)
        return (unsigned)errno;
    mode = st.st_mode & 07777;
    if (attr & _A_RDONLY)
        mode &= ~(S_IWUSR | S_IWGRP | S_IWOTH);
    else
        mode |= S_IWUSR;
    if (mode != (st.st_mode & 07777) && chmod(path, mode) == -1)
        return (unsigned)errno;
    return 0;
}

static inline unsigned char dmtic_posix_dos_fold(unsigned char c)
{
    if (c >= 'A' && c <= 'Z')
        return (unsigned char)(c + ('a' - 'A'));
    return c;
}

/* DOS wildcards, not shell globs: brackets are literal; '?' is optional
 * at a period or the end, and 'name.*' also matches 'name'. */
static inline int dmtic_posix_dos_match(const char *pattern, const char *name)
{
    const char *after_star = NULL;
    const char *star_end = NULL;
    const char *last_dot = strrchr(name, '.');

    if (strcmp(pattern, "*.*") == 0)
        return 1;

    for (;;) {
        if (*pattern == '*') {
            after_star = ++pattern;
            star_end = name;
        } else if (*pattern == '?') {
            ++pattern;
            if (*name && *name != '.')
                ++name;
        } else if (*pattern && *name &&
                   dmtic_posix_dos_fold((unsigned char)*pattern) ==
                   dmtic_posix_dos_fold((unsigned char)*name)) {
            ++pattern;
            ++name;
        } else if (*pattern == '.' && !*name && !last_dot &&
                   (pattern[1] == '\0' || strcmp(pattern + 1, "*") == 0)) {
            ++pattern;
        } else if (!*pattern && !*name) {
            return 1;
        } else if (after_star && *star_end) {
            name = ++star_end;
            pattern = after_star;
        } else {
            return 0;
        }
    }
}

/* Safe after a failed findfirst, exhaustion, or a previous close. */
static inline unsigned _dos_findclose(struct find_t *find)
{
    DIR *dir = find->dir;
    find->dir = NULL;
    free(find->pattern);
    find->pattern = NULL;
    if (dir && closedir(dir) == -1)
        return (unsigned)errno;
    return 0;
}

static inline unsigned _dos_findnext(struct find_t *find)
{
    struct dirent *entry;

    if (!find->dir) {
        errno = ENOENT;
        return ENOENT;
    }
    for (;;) {
        struct stat st;
        unsigned attr;
        size_t length;

        errno = 0;
        entry = readdir(find->dir);
        if (!entry) {
            int error = errno ? errno : ENOENT;
            _dos_findclose(find);
            errno = error;
            return (unsigned)error;
        }
        if (!dmtic_posix_dos_match(find->pattern, entry->d_name))
            continue;
        length = strlen(entry->d_name);
        if (length >= sizeof(find->name) ||
            fstatat(dirfd(find->dir), entry->d_name, &st, 0) == -1)
            continue;
        attr = dmtic_posix_attrib(entry->d_name, length, st.st_mode);
        /* DOS masks opt into special entries, not out of ordinary files. */
        if (attr & (_A_HIDDEN | _A_SYSTEM | _A_SUBDIR) & ~find->mask)
            continue;
        find->attrib = attr;
        memcpy(find->name, entry->d_name, length + 1);
        return 0;
    }
}

/* The directory prefix is a literal POSIX path. Only the basename pattern
 * is matched case-insensitively. Close before restarting a live search. */
static inline unsigned _dos_findfirst(const char *spec, unsigned mask,
                                      struct find_t *find)
{
    const char *slash = strrchr(spec, '/');
    const char *pattern = slash ? slash + 1 : spec;

    find->dir = NULL;
    find->pattern = NULL;
    find->mask = mask;
    find->name[0] = '\0';
    find->attrib = _A_NORMAL;
    if (!*pattern || (mask & _A_VOLID)) {
        errno = ENOENT;
        return ENOENT;
    }
    if (slash) {
        size_t length = (size_t)(pattern - spec);
        char *base = malloc(length + 1);
        int error;

        if (!base)
            return (unsigned)errno;
        memcpy(base, spec, length);
        base[length] = '\0';
        find->dir = opendir(base);
        error = errno;
        free(base);
        if (!find->dir) {
            errno = error;
            return (unsigned)error;
        }
    } else {
        find->dir = opendir(".");
        if (!find->dir)
            return (unsigned)errno;
    }
    find->pattern = strdup(pattern);
    if (!find->pattern) {
        int error = errno;
        _dos_findclose(find);
        errno = error;
        return (unsigned)error;
    }
    return _dos_findnext(find);
}

static inline void _dos_getdate(struct dosdate_t *date)
{
    time_t now = time(NULL);
    struct tm tm;

    *date = (struct dosdate_t){0};
    if (now == (time_t)-1 || !localtime_r(&now, &tm))
        return;
    date->day = (unsigned char)tm.tm_mday;
    date->month = (unsigned char)(tm.tm_mon + 1);
    date->year = (unsigned short)(tm.tm_year + 1900);
    date->dayofweek = (unsigned char)tm.tm_wday;
}

static inline void _dos_gettime(struct dostime_t *timeinfo)
{
    struct timeval now;
    struct tm tm;
    time_t seconds;

    *timeinfo = (struct dostime_t){0};
    if (gettimeofday(&now, NULL) == -1)
        return;
    seconds = now.tv_sec;
    if (!localtime_r(&seconds, &tm))
        return;
    timeinfo->hour = (unsigned char)tm.tm_hour;
    timeinfo->minute = (unsigned char)tm.tm_min;
    timeinfo->second = (unsigned char)tm.tm_sec;
    timeinfo->hsecond = (unsigned char)(now.tv_usec / 10000);
}

/* POSIX has no drive letters; report the filesystem containing cwd. */
static inline unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *space)
{
    struct statvfs st;
    (void)drive;

    if (statvfs(".", &st) == -1)
        return (unsigned)errno;
    space->total_clusters = st.f_blocks;
    space->avail_clusters = st.f_bavail;
    space->sectors_per_cluster = 1;
    space->bytes_per_sector = st.f_frsize ? st.f_frsize : st.f_bsize;
    return 0;
}

static inline long filelength(int fd)
{
    struct stat st;

    if (fstat(fd, &st) == -1)
        return -1;
    if (st.st_size > LONG_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    return (long)st.st_size;
}

#endif /* DMTIC_POSIX */
#endif /* DMTIC_POSIX_COMPAT_H */
