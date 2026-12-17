#ifndef ZIG_FBSD_UTIMENS_DECL
#define ZIG_FBSD_UTIMENS_DECL
#ifndef UTIME_NOW
#define UTIME_NOW  ((1 << 30) - 1)
#define UTIME_OMIT ((1 << 30) - 2)
#endif
struct timespec;
__BEGIN_DECLS
int futimens(int, const struct timespec *);
int utimensat(int, const char *, const struct timespec *, int);
__END_DECLS
#endif
