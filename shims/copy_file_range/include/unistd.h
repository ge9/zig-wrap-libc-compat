#ifndef ZIG_FBSD_COPY_FILE_RANGE_DECL
#define ZIG_FBSD_COPY_FILE_RANGE_DECL
#include <sys/types.h>
__BEGIN_DECLS
ssize_t copy_file_range(int, off_t *, int, off_t *, size_t, unsigned int);
__END_DECLS
#endif
