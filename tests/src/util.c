/*
 * util.c - openpty() and humanize_number() live in libutil on FreeBSD, not in libc.
 * Same situation as execinfo.c: -lutil is not found by plain zig cc, ZIGWRAP_SYSROOT_LIBS=util fixes it.
 *
 * Build (FreeBSD):
 *   ZIGWRAP_SYSROOT_LIBS=util zigwrap cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 util.c -o util -lutil
 * Expected output when run: "util ok"
 */
#include <sys/types.h>
#include <libutil.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

int main(void)
{
    char buf[8];
    if (humanize_number(buf, sizeof buf, 1024 * 1024, "", HN_AUTOSCALE, HN_DECIMAL) < 0) return 1;
    int master, slave;
    if (openpty(&master, &slave, NULL, NULL, NULL) != 0) return 1;
    close(master); close(slave);
    puts("util ok");
    return 0;
}
