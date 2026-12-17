#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/syscall.h>
#include <unistd.h>

int epoll_create1(int flags)
{
    int fd;
    long r = syscall(SYS_epoll_create1, flags);
    if (r != -1 || errno != ENOSYS)
        return (int)r;
    // old kernel: not atomic
    if (flags & ~EPOLL_CLOEXEC) {
        errno = EINVAL;
        return -1;
    }
    fd = epoll_create(1);
    if (fd >= 0 && (flags & EPOLL_CLOEXEC))
        fcntl(fd, F_SETFD, FD_CLOEXEC);
    return fd;
}
