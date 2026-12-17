#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

struct zw_auxv { unsigned long type, val; };

unsigned long getauxval(unsigned long type)
{
    struct zw_auxv e;
    unsigned long result = 0;
    int found = 0;
    int fd = open("/proc/self/auxv", O_RDONLY | O_CLOEXEC);

    if (fd < 0) { errno = ENOENT; return 0; }
    while (read(fd, &e, sizeof e) == (ssize_t)sizeof e) {
        if (e.type == 0) break;                      /* AT_NULL */
        if (e.type == type) { result = e.val; found = 1; break; }
    }
    close(fd);
    if (!found) errno = ENOENT;                      /* glibcの getauxval と同じ */
    return result;
}