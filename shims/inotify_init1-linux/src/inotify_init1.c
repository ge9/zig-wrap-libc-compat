#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/inotify.h>
#include <sys/syscall.h>
#include <unistd.h>

int inotify_init1(int flags)
{
    int fd;
    long r = syscall(SYS_inotify_init1, flags);
    if (r != -1 || errno != ENOSYS)
        return (int)r;
    // old kernel: not atomic
    fd = inotify_init();
    if (fd < 0)
        return -1;
    if (flags & IN_CLOEXEC)
        fcntl(fd, F_SETFD, FD_CLOEXEC);
    if (flags & IN_NONBLOCK)
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
    return fd;
}
