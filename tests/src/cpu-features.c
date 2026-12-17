/*
 * cpu-features.c - runtime CPU feature detection with __builtin_cpu_supports / __builtin_cpu_is, and a function
 * with target_clones. The compiler turns these into references to the data symbol __cpu_model (and the function
 * __cpu_indicator_init), which normally come from compiler-rt / libgcc. zig 0.16 has none of them (the link fails with
 * "undefined symbol: __cpu_indicator_init / __cpu_model"); zig 0.17 has. The cpu_model shim (weak stubs that report
 * no CPU features) is used automatically when a probe program does not link.
 *
 * Build (any x86_64 target):
 *   zigwrap cc -target x86_64-linux-gnu.2.12 cpu-features.c -o cpu-features
 *   zigwrap cc -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 cpu-features.c -o cpu-features
 * Expected output when run: "cpu ok"
 */
#include <stdio.h>

#if defined(__x86_64__) || defined(__i386__)
__attribute__((target_clones("avx2", "default")))
static int add(int a, int b) { return a + b; }

int main(void)
{
    __builtin_cpu_init();
    int sse2 = __builtin_cpu_supports("sse2");     /* 1 on a real x86_64; the weak stub answers 0 */
    (void)sse2;
    (void)__builtin_cpu_is("amd");
    (void)__builtin_cpu_is("intel");
    if (add(1, 2) != 3) return 1;
    puts("cpu ok");
    return 0;
}
#else
int main(void) { puts("cpu ok"); return 0; }
#endif
