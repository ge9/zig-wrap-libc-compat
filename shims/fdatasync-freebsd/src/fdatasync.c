#include <unistd.h>

// fsync also flushes the metadata, which is more than fdatasync promises
__attribute__((weak))
int fdatasync(int fd)
{
    return fsync(fd);
}
