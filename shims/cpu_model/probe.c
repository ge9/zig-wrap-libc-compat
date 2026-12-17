// この shim が要るかの判定用: リンクできれば不要（本物の __cpu_model がある）。zigwrap-env が target 向けにビルドして試す
#include <stdio.h>

#if defined(__x86_64__) || defined(__i386__)
__attribute__((target_clones("avx2", "default")))
static int add(int a, int b) { return a + b; }

int main(void)
{
    __builtin_cpu_init();
    int sse2 = __builtin_cpu_supports("sse2");     /* every x86_64 CPU */
    int amd = __builtin_cpu_is("amd");
    int intel = __builtin_cpu_is("intel");
    if (!sse2 || add(1, 2) != 3) return 1;
    printf("cpu ok%s\n", (amd || intel) ? "" : " (unknown vendor)");
    return 0;
}
#else
int main(void) { puts("cpu ok"); return 0; }
#endif
