/*
 * linux-shims.c - calls the glibc functions that the Linux shims provide for old glibc
 * (pipe2, accept4, epoll_create1, eventfd, inotify_init1, secure_getenv, utimensat/futimens, preadv/pwritev,
 *  close_range, pthread_set/getname_np, and the host-built-object helpers __isoc99_sscanf, __isoc23_strtol, __fdelt_chk).
 * Build: zigwrap cc -target x86_64-linux-gnu.2.5 -D_GNU_SOURCE linux-shims.c -o linux-shims
 * Expected output when run: "linux shims ok"
 */
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <netinet/in.h>
#include <unistd.h>

// called by objects built on a newer host; declared by hand (the headers would redirect the normal names)
extern int __isoc99_sscanf(const char *, const char *, ...);
extern long __isoc23_strtol(const char *, char **, int);
extern long __fdelt_chk(long);

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAILED line %d: %s (errno %d)\n", __LINE__, #c, errno); return 1; } } while (0)

int main(void)
{
    int p[2], s[2];
    char buf[16];

    CHECK(pipe2(p, O_CLOEXEC | O_NONBLOCK) == 0);
    CHECK(fcntl(p[0], F_GETFD) & FD_CLOEXEC);
    CHECK(fcntl(p[1], F_GETFL) & O_NONBLOCK);
    CHECK(write(p[1], "x", 1) == 1 && read(p[0], buf, 1) == 1);
    close(p[0]); close(p[1]);

    int ls = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
    socklen_t al = sizeof a;
    CHECK(bind(ls, (struct sockaddr *)&a, sizeof a) == 0 && listen(ls, 1) == 0);
    CHECK(getsockname(ls, (struct sockaddr *)&a, &al) == 0);
    int cs = socket(AF_INET, SOCK_STREAM, 0);
    CHECK(connect(cs, (struct sockaddr *)&a, sizeof a) == 0);
    int as = accept4(ls, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
    CHECK(as >= 0 && (fcntl(as, F_GETFD) & FD_CLOEXEC) && (fcntl(as, F_GETFL) & O_NONBLOCK));
    close(as); close(cs); close(ls);

    int ep = epoll_create1(EPOLL_CLOEXEC);
    CHECK(ep >= 0 && (fcntl(ep, F_GETFD) & FD_CLOEXEC));
    close(ep);

    int ev = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    unsigned long long one = 1, got = 0;
    CHECK(ev >= 0 && write(ev, &one, 8) == 8 && read(ev, &got, 8) == 8 && got == 1);
    close(ev);

    int in = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    CHECK(in >= 0 && (fcntl(in, F_GETFD) & FD_CLOEXEC));
    close(in);

    setenv("ZW_TEST", "v", 1);
    CHECK(secure_getenv("ZW_TEST") && strcmp(secure_getenv("ZW_TEST"), "v") == 0);

    char tmpl[] = "/tmp/zw-linux-shims-XXXXXX";
    int fd = mkstemp(tmpl);
    CHECK(fd >= 0);
    struct timespec ts[2] = { { 1000000000, 0 }, { 1000000000, 0 } };
    struct stat st;
    CHECK(futimens(fd, ts) == 0 && fstat(fd, &st) == 0 && st.st_mtime == 1000000000);
    ts[0].tv_sec = ts[1].tv_sec = 1100000000;
    CHECK(utimensat(AT_FDCWD, tmpl, ts, 0) == 0 && stat(tmpl, &st) == 0 && st.st_mtime == 1100000000);

    char b1[3] = "abc", b2[3] = "def", r1[2], r2[4];
    struct iovec w[2] = { { b1, 3 }, { b2, 3 } }, r[2] = { { r1, 2 }, { r2, 4 } };
    CHECK(pwritev(fd, w, 2, 0) == 6);
    CHECK(preadv(fd, r, 2, 0) == 6 && memcmp(r1, "ab", 2) == 0 && memcmp(r2, "cdef", 4) == 0);
    close(fd); unlink(tmpl);

    CHECK(pthread_setname_np(pthread_self(), "zw-test") == 0);
    CHECK(pthread_getname_np(pthread_self(), buf, sizeof buf) == 0 && strcmp(buf, "zw-test") == 0);

    // like glibc, ENOSYS is fine on an old kernel; an unrelated error is not
    CHECK(close_range(1000000, 1000001, 0) == 0 || errno == ENOSYS);

    int n = 0;
    CHECK(__isoc99_sscanf("42", "%d", &n) == 1 && n == 42);
    CHECK(__isoc23_strtol("0x2a", NULL, 0) == 42);
    CHECK(__fdelt_chk(70) == 70 / (8 * (long)sizeof(long)));

    puts("linux shims ok");
    return 0;
}
