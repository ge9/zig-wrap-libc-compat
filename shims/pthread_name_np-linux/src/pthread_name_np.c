#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <sys/prctl.h>

int pthread_setname_np(pthread_t t, const char *name)
{
    if (!pthread_equal(t, pthread_self()))
        return ENOSYS;
    if (strlen(name) > 15)          // same as glibc: the name is at most 15 bytes plus NUL
        return ERANGE;
    return prctl(PR_SET_NAME, name) == 0 ? 0 : errno;
}

int pthread_getname_np(pthread_t t, char *buf, size_t len)
{
    char tmp[16];
    if (!pthread_equal(t, pthread_self()))
        return ENOSYS;
    if (len < 16)
        return ERANGE;
    if (prctl(PR_GET_NAME, tmp) != 0)
        return errno;
    tmp[15] = 0;
    strcpy(buf, tmp);
    return 0;
}
