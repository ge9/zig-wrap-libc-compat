//! build.zig for hello.zig - see the comments in hello.zig.
//! Reads the plan that `zigwrap-env run` puts into the environment:
//!   ZIGWRAP_LIBC_FILE     libc paths file for the target (FreeBSD + sysroot), set on the executable only
//!   ZIGWRAP_SHIM_OBJECTS  shim implementations (.o) built for the target, linked in
//!   ZIGWRAP_LINK_ARGS     extra link args; only the file paths (not -L...) are used here
const std = @import("std");

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    const exe = b.addExecutable(.{
        .name = "hello-zig",
        .root_module = b.createModule(.{
            .root_source_file = b.path("hello.zig"),
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        }),
    });

    // The libc file of the plan (FreeBSD + sysroot). It is set on this executable only: giving `--libc` to `zig build`
    // would also apply to the build runner, which is built for the host.
    if (b.graph.environ_map.get("ZIGWRAP_LIBC_FILE")) |f| {
        if (f.len > 0) exe.setLibCFile(.{ .cwd_relative = f });
    }

    for ([_][]const u8{ "ZIGWRAP_SHIM_OBJECTS", "ZIGWRAP_LINK_ARGS" }) |name| {
        const v = b.graph.environ_map.get(name) orelse continue;
        var it = std.mem.tokenizeAny(u8, v, " \t\n");
        while (it.next()) |tok| {
            if (std.mem.startsWith(u8, tok, "-")) continue;
            exe.root_module.addObjectFile(.{ .cwd_relative = tok });
        }
    }
    b.installArtifact(exe);
}
