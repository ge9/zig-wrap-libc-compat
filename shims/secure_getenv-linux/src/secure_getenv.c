#include <stdlib.h>
#include <unistd.h>

char *secure_getenv(const char *name)
{
    if (getuid() != geteuid() || getgid() != getegid())
        return NULL;
    return getenv(name);
}
