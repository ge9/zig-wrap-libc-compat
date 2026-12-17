/*
 * getauxval.c - zig's glibc headers declare getauxval for every target version, but glibc has it only since 2.16.
 * So with -target x86_64-linux-gnu.2.15 or older this COMPILES, and only the link fails ("undefined symbol: getauxval").
 *
 * Build:
 *   zig cc -target x86_64-linux-gnu.2.12 -c getauxval.c -o getauxval.o     # succeeds
 *   zig cc -target x86_64-linux-gnu.2.12 getauxval.o -o getauxval          # fails below 2.16
 *   zigwrap cc -target x86_64-linux-gnu.2.12 getauxval.c -o getauxval      # succeeds: the getauxval-linux shim is linked in
 * Expected output when run: "pagesz ok"
 */
#include <stdio.h>
#include <sys/auxv.h>

int main(void)
{
    if (getauxval(AT_PAGESZ) < 4096) return 1;
    puts("pagesz ok");
    return 0;
}
