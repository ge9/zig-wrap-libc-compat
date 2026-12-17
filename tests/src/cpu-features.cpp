/*
 * cpu-features.cpp - the same as cpu-features.c, but in C++ (libc++ and the C++ runtime are linked too).
 *
 * Build:
 *   zigwrap c++ -target x86_64-freebsd.11.0 --sysroot /path/to/sysroot-11.4 cpu-features.cpp -o cpu-features-cpp
 * Expected output when run: "cpu ok"
 */
#include <iostream>

int main()
{
#if defined(__x86_64__) || defined(__i386__)
    __builtin_cpu_init();
    (void)__builtin_cpu_supports("sse2");
#endif
    std::cout << "cpu ok" << std::endl;
    return 0;
}
