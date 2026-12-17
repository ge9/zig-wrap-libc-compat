#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifndef UTIME_NOW
#define UTIME_NOW  ((1 << 30) - 1)
#endif
#ifndef UTIME_OMIT
#define UTIME_OMIT ((1 << 30) - 2)
#endif
#ifndef AT_FDCWD
#define AT_FDCWD (-100)
#endif
#ifndef AT_SYMLINK_NOFOLLOW
#define AT_SYMLINK_NOFOLLOW 0x200
#endif

static int needs_stat(const struct timespec *ts)
{
    return ts && (ts[0].tv_nsec == UTIME_OMIT || ts[1].tv_nsec == UTIME_OMIT);
}

/* timespec[2] (NOW/OMIT 付き) を timeval[2] に変換する。マイクロ秒に丸められる */
static int fill_tv(const struct timespec *ts, struct timeval tv[2], const struct stat *st)
{
    struct timeval now;
    gettimeofday(&now, NULL);
    if (!ts) {
        tv[0] = now;
        tv[1] = now;
        return 0;
    }
    for (int i = 0; i < 2; i++) {
        long ns = ts[i].tv_nsec;
        if (ns == UTIME_NOW) {
            tv[i] = now;
        } else if (ns == UTIME_OMIT) {
            const struct timespec *cur = (i == 0) ? &st->st_atim : &st->st_mtim;
            tv[i].tv_sec = cur->tv_sec;
            tv[i].tv_usec = cur->tv_nsec / 1000;
        } else if (ns >= 0 && ns < 1000000000L) {
            tv[i].tv_sec = ts[i].tv_sec;
            tv[i].tv_usec = ns / 1000;
        } else {
            errno = EINVAL;
            return -1;
        }
    }
    return 0;
}

int futimens(int fd, const struct timespec ts[2])
{
    struct stat st;
    struct timeval tv[2];
    if (ts && ts[0].tv_nsec == UTIME_OMIT && ts[1].tv_nsec == UTIME_OMIT)
        return 0;
    if (needs_stat(ts) && fstat(fd, &st) != 0)
        return -1;
    if (fill_tv(ts, tv, &st) != 0)
        return -1;
    return futimes(fd, tv);
}

int utimensat(int dirfd, const char *path, const struct timespec ts[2], int flag)
{
    struct stat st;
    struct timeval tv[2];
    int nofollow = flag & AT_SYMLINK_NOFOLLOW;

    if (flag & ~AT_SYMLINK_NOFOLLOW) {
        errno = EINVAL;
        return -1;
    }
    if (ts && ts[0].tv_nsec == UTIME_OMIT && ts[1].tv_nsec == UTIME_OMIT)
        return 0;

    if (dirfd == AT_FDCWD || path[0] == '/') {
        if (needs_stat(ts) && (nofollow ? lstat(path, &st) : stat(path, &st)) != 0)
            return -1;
        if (fill_tv(ts, tv, &st) != 0)
            return -1;
        return nofollow ? lutimes(path, tv) : utimes(path, tv);
    }

    /* dirfd 相対: openat して futimens。読み取り権限のないファイルでは失敗する */
    if (nofollow) {
        errno = ENOSYS;
        return -1;
    }
    int fd = openat(dirfd, path, O_RDONLY);
    if (fd < 0)
        return -1;
    int r = futimens(fd, ts);
    int saved = errno;
    close(fd);
    errno = saved;
    return r;
}