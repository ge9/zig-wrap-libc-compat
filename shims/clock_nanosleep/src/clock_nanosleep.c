#include <errno.h>
#include <time.h>

#ifndef TIMER_ABSTIME
#define TIMER_ABSTIME 1
#endif

// clock_nanosleep の簡易版（nanosleep ベース）。エラーは errno ではなく戻り値で返す。
// CLOCK_REALTIME / CLOCK_MONOTONIC 以外の時計は nanosleep では待てないので、それらはそのまま通す
int clock_nanosleep(clockid_t clock_id, int flags,
                    const struct timespec *rqtp, struct timespec *rmtp)
{
    struct timespec rel;
    if (flags & ~TIMER_ABSTIME) return EINVAL;
    if (!rqtp || rqtp->tv_nsec < 0 || rqtp->tv_nsec >= 1000000000L) return EINVAL;
    if (flags & TIMER_ABSTIME) {
        struct timespec now;
        if (clock_gettime(clock_id, &now) != 0) return errno;
        rel.tv_sec = rqtp->tv_sec - now.tv_sec;
        rel.tv_nsec = rqtp->tv_nsec - now.tv_nsec;
        if (rel.tv_nsec < 0) { rel.tv_sec--; rel.tv_nsec += 1000000000L; }
        if (rel.tv_sec < 0) return 0;          /* もう過ぎている */
        rqtp = &rel;
        rmtp = 0;                               /* 絶対時刻のときは残り時間を返さない（仕様どおり） */
    }
    if (nanosleep(rqtp, rmtp) == 0) return 0;
    return errno;
}
