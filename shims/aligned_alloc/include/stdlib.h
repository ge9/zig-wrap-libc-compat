#ifndef ZIG_FBSD_ALIGNED_ALLOC_DECL
#define ZIG_FBSD_ALIGNED_ALLOC_DECL
#include <sys/types.h>
__BEGIN_DECLS
void *aligned_alloc(size_t, size_t);
__END_DECLS
#endif
