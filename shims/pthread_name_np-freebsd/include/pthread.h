#ifndef ZIG_FBSD_PTHREAD_NAME_NP_DECL
#define ZIG_FBSD_PTHREAD_NAME_NP_DECL
#include <sys/types.h>
__BEGIN_DECLS
int pthread_setname_np(pthread_t, const char *);
int pthread_getname_np(pthread_t, char *, size_t);
__END_DECLS
#endif
