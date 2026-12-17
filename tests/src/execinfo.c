/*
 * execinfo.c - backtrace() and backtrace_symbols() live in libexecinfo on FreeBSD, not in libc.
 * Node.js / V8 link it with -lexecinfo. Plain `zig cc ... -lexecinfo` does not find the library
 * (see tests/run-tests.sh); linking the library file by absolute path works, and so does
 * ZIGWRAP_SYSROOT_LIBS=execinfo, which makes zigwrap-env add that path to the link.
 *
 * Build (FreeBSD; the name is in the sysroot as usr/lib/libexecinfo.so):
 *   ZIGWRAP_SYSROOT_LIBS=execinfo zigwrap cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 execinfo.c -o execinfo -lexecinfo
 * Expected output when run: "execinfo ok"
 */
#include <sys/types.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    void *buffer[10];
    int n = backtrace(buffer, 10);
    char **symbols = backtrace_symbols(buffer, n);
    if (n <= 0 || symbols == NULL) return 1;
    free(symbols);
    puts("execinfo ok");
    return 0;
}
