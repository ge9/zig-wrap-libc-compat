#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#ifndef O_CLOEXEC
#define O_CLOEXEC 0x00100000
#endif

/* pipe + fcntl での代用。fork/exec と競合する窓があるのでアトミックではない */
int pipe2(int fds[2], int flags)
{
    int saved;
    if (flags & ~(O_CLOEXEC | O_NONBLOCK)) {
        errno = EINVAL;
        return -1;
    }
    if (pipe(fds) != 0)
        return -1;
    for (int i = 0; i < 2; i++) {
        if (flags & O_CLOEXEC) {
            if (fcntl(fds[i], F_SETFD, FD_CLOEXEC) == -1) goto fail;
        }
        if (flags & O_NONBLOCK) {
            int fl = fcntl(fds[i], F_GETFL);
            if (fl == -1 || fcntl(fds[i], F_SETFL, fl | O_NONBLOCK) == -1) goto fail;
        }
    }
    return 0;
fail:
    saved = errno;
    close(fds[0]);
    close(fds[1]);
    errno = saved;
    return -1;
}