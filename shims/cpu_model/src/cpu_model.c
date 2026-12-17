// __builtin_cpu_supports / __builtin_cpu_is / target_clones が参照する、コンパイラ側のシンボルの弱い代用品。
// 本物（compiler-rt）が無い zig（0.16 など）のためのもの。CPU の機能は「何も無い」と答えるので、
// 実行時の振り分けは常に既定の実装になる（遅くなることはあっても壊れない）。
// probe.c がリンクできる環境（本物がある zig）では使われない。
struct zig_processor_model {
    unsigned int cpu_vendor;
    unsigned int cpu_type;
    unsigned int cpu_subtype;
    unsigned int cpu_features[1];
};

__attribute__((weak)) struct zig_processor_model __cpu_model;
__attribute__((weak)) unsigned int __cpu_features2[3];   /* 32 番以降の機能（新しい clang が参照する） */

__attribute__((weak)) int __cpu_indicator_init(void) { return 0; }
