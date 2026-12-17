// zig cc -target x86_64-freebsd.6.0 zig-shim.c -c -o zig-shim.o
// sometimes -fno-sanitize=undefined is needed?
#include <errno.h>
#include <stdlib.h>

__attribute__((weak))
void __libc_start1(int argc, char **argv, char **env, 
                   void (*cleanup)(void), 
                   int (*main_func)(int, char **, char **)) 
{
    if (cleanup) atexit(cleanup);
    exit(main_func(argc, argv, env));
}
