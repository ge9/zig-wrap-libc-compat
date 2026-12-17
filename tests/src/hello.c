/*
 * hello.c - the smallest C test: plain libc only, no shim needed.
 *
 * Build (Linux, old glibc; runs on the host):
 *   zigwrap cc -target x86_64-linux-gnu.2.12 hello.c -o hello
 * Build (FreeBSD 11; needs a sysroot of the real release; cannot run on a Linux host):
 *   zigwrap cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 hello.c -o hello
 * Same, but without the extra -isystem flags that zigwrap-env normally adds
 * (headers then come only from the ZIG_LIBC file):
 *   ZIGWRAP_NO_ISYSTEM=1 zigwrap cc -target x86_64-freebsd.11.0 --sysroot ... hello.c -o hello
 * Expected output when run: "hello ok"
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char *p = malloc(16);
    if (!p) return 1;
    strcpy(p, "hello ok");
    puts(p);
    free(p);
    return 0;
}
