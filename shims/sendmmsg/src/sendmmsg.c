#define _GNU_SOURCE   /* glibc は _GNU_SOURCE のときだけ struct mmsghdr を定義する */
#include <sys/types.h>
#include <sys/socket.h>
#include "../include/sys/socket.h"   /* 古い FreeBSD の sysroot には struct mmsghdr が無い */

#ifdef __linux__   /* glibc の宣言に合わせる（FreeBSD は ssize_t / size_t） */
typedef int mm_ret;
typedef unsigned int mm_len;
#else
typedef ssize_t mm_ret;
typedef size_t mm_len;
#endif

__attribute__((weak))
mm_ret sendmmsg(int s, struct mmsghdr *v, mm_len vlen, int flags)
{
    mm_len n;
    for (n = 0; n < vlen; n++) {
        ssize_t r = sendmsg(s, &v[n].msg_hdr, flags);
        if (r == -1)
            return n > 0 ? (mm_ret)n : -1;
        v[n].msg_len = (unsigned int)r;
    }
    return (mm_ret)n;
}
