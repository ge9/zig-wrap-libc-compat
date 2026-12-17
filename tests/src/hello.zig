//! hello.zig - Zig program that links libc and calls C functions (malloc, strcpy, puts).
//! The C functions are declared with `extern "c"` (not @cImport, which newer Zig versions removed).
//!
//! Build with zig build (see build.zig next to this file) through zigwrap-env run, so that the plan
//! (shim objects, libc file) is available to build.zig. The target and sysroot go through the environment:
//!   zigwrap-env run -- zig build -Dtarget=x86_64-linux-gnu.2.12
//!   ZIGWRAP_TARGET=x86_64-freebsd.11.0 ZIGWRAP_SYSROOT=/path/to/sysroot-11.4 \
//!     zigwrap-env run -- zig build -Dtarget=x86_64-freebsd.11.0
//! Do not give --libc / --sysroot to zig build itself: they would also apply to the build runner (a HOST program).
//! Expected output when run: "zig ok"
extern "c" fn malloc(size: usize) ?*anyopaque;
extern "c" fn free(p: ?*anyopaque) void;
extern "c" fn strcpy(dst: [*:0]u8, src: [*:0]const u8) [*:0]u8;
extern "c" fn puts(s: [*:0]const u8) c_int;

pub fn main() !void {
    const p: [*:0]u8 = @ptrCast(malloc(16) orelse return error.OutOfMemory);
    defer free(p);
    _ = strcpy(p, "zig ok");
    _ = puts(p);
}
