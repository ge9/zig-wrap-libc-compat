#define _GNU_SOURCE
#include <sys/syscall.h>
#include <unistd.h>

// Like glibc: ENOSYS on a kernel without it (callers fall back).
int close_range(unsigned int first, unsigned int last, int flags)
{
    return (int)syscall(SYS_close_range, first, last, flags);
}
