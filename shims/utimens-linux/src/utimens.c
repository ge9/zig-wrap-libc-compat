#define _GNU_SOURCE
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

int utimensat(int dirfd, const char *path, const struct timespec times[2], int flags)
{
    return (int)syscall(SYS_utimensat, dirfd, path, times, flags);
}

int futimens(int fd, const struct timespec times[2])
{
    return (int)syscall(SYS_utimensat, fd, (const char *)0, times, 0);
}
