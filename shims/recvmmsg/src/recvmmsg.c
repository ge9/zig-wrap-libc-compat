#define _GNU_SOURCE   /* glibc は _GNU_SOURCE のときだけ struct mmsghdr を定義する */
#include <sys/types.h>
#include <sys/socket.h>
#include <time.h>
#include "../include/sys/socket.h"   /* 古い FreeBSD の sysroot には struct mmsghdr が無い */

#ifdef __linux__   /* glibc の宣言に合わせる（FreeBSD は ssize_t / size_t / const） */
typedef int mm_ret;
typedef unsigned int mm_len;
typedef struct timespec *mm_timeout;
#else
typedef ssize_t mm_ret;
typedef size_t mm_len;
typedef const struct timespec *mm_timeout;
#endif

/* timeout は無視する */
__attribute__((weak))
mm_ret recvmmsg(int s, struct mmsghdr *v, mm_len vlen, int flags, mm_timeout timeout)
{
    mm_len n;
    (void)timeout;
    for (n = 0; n < vlen; n++) {
        ssize_t r = recvmsg(s, &v[n].msg_hdr, flags);
        if (r == -1)
            return n > 0 ? (mm_ret)n : -1;
        v[n].msg_len = (unsigned int)r;
        flags |= MSG_DONTWAIT;
    }
    return (mm_ret)n;
}
