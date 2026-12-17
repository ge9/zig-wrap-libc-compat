#ifndef ZIG_CLOCK_NANOSLEEP_DECL
#define ZIG_CLOCK_NANOSLEEP_DECL
#include <sys/types.h>
#ifndef TIMER_ABSTIME
#define TIMER_ABSTIME 1
#endif
struct timespec;
__BEGIN_DECLS
int clock_nanosleep(clockid_t, int, const struct timespec *, struct timespec *);
__END_DECLS
#endif
