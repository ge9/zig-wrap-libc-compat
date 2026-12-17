#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/eventfd.h>
#include <sys/syscall.h>
#include <unistd.h>

int eventfd(unsigned int initval, int flags)
{
    int fd;
    long r = syscall(SYS_eventfd2, initval, flags);
    if (r != -1 || errno != ENOSYS)
        return (int)r;
    // old kernel: no flags
    fd = (int)syscall(SYS_eventfd, initval);
    if (fd < 0)
        return -1;
    if (flags & EFD_CLOEXEC)
        fcntl(fd, F_SETFD, FD_CLOEXEC);
    if (flags & EFD_NONBLOCK)
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
    return fd;
}
