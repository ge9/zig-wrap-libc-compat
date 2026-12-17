/*
 * shims.c - calls every function that zigwrap's shims provide, so a missing
 * symbol shows up as a link error ("undefined symbol") and a missing
 * declaration as a compile error.
 *
 * Which of these functions the target libc really lacks depends on the target
 * (e.g. FreeBSD 11.4 lacks copy_file_range and pthread_setname_np; glibc 2.12
 * lacks aligned_alloc and getauxval), so the program only checks that every call
 * links and behaves sanely; a function may legitimately fail with ENOSYS.
 *
 * The declarations of copy_file_range / pthread_*name_np are missing from old
 * FreeBSD headers; the header part of those shims must be requested by name:
 *
 * Build (Linux; runs on the host):
 *   ZIGWRAP_SHIMS="copy_file_range" zigwrap cc -target x86_64-linux-gnu.2.12 -D_GNU_SOURCE shims.c -o shims
 * Build (FreeBSD 11):
 *   ZIGWRAP_SHIMS="copy_file_range pthread_name_np-freebsd clock_nanosleep" \
 *     zigwrap cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 shims.c -o shims -lpthread
 * Expected output when run: "shims ok"
 */
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/auxv.h>
#endif
#ifdef __FreeBSD__
#include <pthread_np.h>
#endif

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED line %d: %s (errno %d)\n", __LINE__, #c, errno); return 1; } } while (0)

int main(void)
{
    /* aligned_alloc */
    void *p = aligned_alloc(64, 128);
    CHECK(p && ((unsigned long)p % 64) == 0);
    free(p);

    /* pipe2 */
    int fds[2];
    CHECK(pipe2(fds, O_CLOEXEC) == 0);
    CHECK((fcntl(fds[0], F_GETFD) & FD_CLOEXEC) != 0);
    close(fds[0]); close(fds[1]);

    /* clock_nanosleep, relative and absolute */
    struct timespec ts = { 0, 1000000 };
    CHECK(clock_nanosleep(CLOCK_MONOTONIC, 0, &ts, NULL) == 0);
    clock_gettime(CLOCK_MONOTONIC, &ts);
    ts.tv_nsec += 1000000;
    if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
    CHECK(clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) == 0);

    /* futimens / utimensat */
    char tmpl[] = "/tmp/zigwrap-shims-XXXXXX";
    int fd = mkstemp(tmpl);
    CHECK(fd >= 0);
    struct timespec times[2] = { { 1000000000, 0 }, { 1100000000, 0 } };
    CHECK(futimens(fd, times) == 0);
    struct stat st;
    CHECK(fstat(fd, &st) == 0 && st.st_mtime == 1100000000);
    times[1].tv_sec = 1200000000;
    CHECK(utimensat(AT_FDCWD, tmpl, times, 0) == 0);
    CHECK(stat(tmpl, &st) == 0 && st.st_mtime == 1200000000);

    /* fdatasync */
    CHECK(write(fd, "x", 1) == 1 && fdatasync(fd) == 0);

    /* copy_file_range: the shim just returns ENOSYS, a real libc copies */
    int out = open("/dev/null", O_WRONLY);
    ssize_t n = copy_file_range(fd, NULL, out, NULL, 0, 0);
    CHECK(n >= 0 || errno == ENOSYS || errno == EINVAL || errno == EXDEV);   /* a real one may refuse /dev/null */
    close(out); close(fd); unlink(tmpl);

    /* pthread_setname_np / pthread_getname_np */
    char name[32] = "x";
    CHECK(pthread_setname_np(pthread_self(), "zigwrap") == 0);
    CHECK(pthread_getname_np(pthread_self(), name, sizeof name) == 0);   /* may be "" with the shim */

#ifdef __linux__
    CHECK(getauxval(AT_PAGESZ) >= 4096);
#endif
    puts("shims ok");
    return 0;
}
