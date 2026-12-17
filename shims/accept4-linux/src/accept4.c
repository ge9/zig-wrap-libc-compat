#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <unistd.h>

int accept4(int fd, struct sockaddr *addr, socklen_t *len, int flags)
{
    int s, saved;
    long r = syscall(SYS_accept4, fd, addr, len, flags);
    if (r != -1 || errno != ENOSYS)
        return (int)r;
    // old kernel: not atomic
    if (flags & ~(SOCK_CLOEXEC | SOCK_NONBLOCK)) {
        errno = EINVAL;
        return -1;
    }
    s = accept(fd, addr, len);
    if (s < 0)
        return -1;
    if (flags & SOCK_CLOEXEC && fcntl(s, F_SETFD, FD_CLOEXEC) == -1) goto fail;
    if (flags & SOCK_NONBLOCK) {
        int fl = fcntl(s, F_GETFL);
        if (fl == -1 || fcntl(s, F_SETFL, fl | O_NONBLOCK) == -1) goto fail;
    }
    return s;
fail:
    saved = errno;
    close(s);
    errno = saved;
    return -1;
}
