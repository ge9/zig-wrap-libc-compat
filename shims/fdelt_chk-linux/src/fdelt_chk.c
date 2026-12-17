#include <stdlib.h>
#include <sys/select.h>

long __fdelt_chk(long d)
{
    if (d < 0 || d >= FD_SETSIZE)
        abort();
    return d / (8 * (long)sizeof(long));
}
