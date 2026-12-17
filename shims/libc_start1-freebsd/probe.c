// この shim が要るかの判定用: リンクできれば不要。
// zig 自身の crt1 が __libc_start1 を参照することがある（sysroot が無く、zig 同梱の crt1 を使うとき）。
// sysroot があれば、その crt1.o が使われるので、libc に __libc_start1 が無くても要らない。
int main(void) { return 0; }
