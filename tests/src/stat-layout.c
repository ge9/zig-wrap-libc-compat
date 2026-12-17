/*
 * stat-layout.c - zig's built-in FreeBSD headers describe the newest struct stat (64-bit inodes, FreeBSD 12 and later,
 * 224 bytes), while FreeBSD 11 and older use the old layout (120 bytes). Compiling against the wrong layout gives a
 * binary that links to stat@FBSD_1.0 but reads the 12+ layout: broken at run time with no error.
 * This file fails to COMPILE unless the headers are those of FreeBSD 11 or older.
 *
 * Build (EXPECT_STAT_SIZE=120 for FreeBSD 11 and older):
 *   zig cc -target x86_64-freebsd.11.0 -DEXPECT_STAT_SIZE=120 -c stat-layout.c -o /dev/null                       # fails: zig's headers
 *   zig cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 -DEXPECT_STAT_SIZE=120 -c ...              # fails: --sysroot alone does not change the headers
 *   zigwrap cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 -DEXPECT_STAT_SIZE=120 -c ...          # succeeds: sysroot headers via the ZIG_LIBC file
 */
#include <sys/stat.h>

#ifndef EXPECT_STAT_SIZE
#define EXPECT_STAT_SIZE 120
#endif
_Static_assert(sizeof(struct stat) == EXPECT_STAT_SIZE, "struct stat does not have the expected layout");

int main(void) { return 0; }
