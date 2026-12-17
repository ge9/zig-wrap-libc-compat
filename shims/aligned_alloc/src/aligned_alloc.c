#include <stdlib.h>

__attribute__((weak))
void *aligned_alloc(size_t alignment, size_t size)
{
    void *p;
    if (alignment < sizeof(void *))
        alignment = sizeof(void *);
    if (posix_memalign(&p, alignment, size) != 0)
        return NULL;
    return p;
}