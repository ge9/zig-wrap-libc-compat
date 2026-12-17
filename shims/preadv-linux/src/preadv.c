#define _GNU_SOURCE
#include <errno.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <unistd.h>

// x86_64 and other LP64: the offset goes in the low word, the high word is 0.
// Fallback for old kernels: pread/pwrite per segment (not atomic).
static ssize_t rw(int w, int fd, const struct iovec *iov, int cnt, long long off)
{
    ssize_t total = 0;
    long r = syscall(w ? SYS_pwritev : SYS_preadv, fd, iov, cnt, (long)off, 0L);
    if (r != -1 || errno != ENOSYS)
        return r;
    for (int i = 0; i < cnt; i++) {
        ssize_t n = w ? pwrite(fd, iov[i].iov_base, iov[i].iov_len, off + total)
                      : pread(fd, iov[i].iov_base, iov[i].iov_len, off + total);
        if (n < 0)
            return total ? total : -1;
        total += n;
        if ((size_t)n < iov[i].iov_len)
            break;
    }
    return total;
}

ssize_t preadv(int fd, const struct iovec *iov, int cnt, off_t off) { return rw(0, fd, iov, cnt, off); }
ssize_t preadv64(int fd, const struct iovec *iov, int cnt, off_t off) { return rw(0, fd, iov, cnt, off); }
ssize_t pwritev(int fd, const struct iovec *iov, int cnt, off_t off) { return rw(1, fd, iov, cnt, off); }
ssize_t pwritev64(int fd, const struct iovec *iov, int cnt, off_t off) { return rw(1, fd, iov, cnt, off); }
