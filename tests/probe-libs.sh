#!/bin/sh
# probe-libs.sh - which `-lNAME` does zig fail to resolve to the real library on FreeBSD, and does zigwrap fix it?
#
# Usage: tests/probe-libs.sh TARGET SYSROOT [name ...]      e.g. tests/probe-libs.sh x86_64-freebsd.11.0 ~/fbsd/11
#   (run by tests/run-tests.sh as the test "lib/fbsd-sweep"; run it by hand to see the full table)
#
# For every usr/lib/libNAME.so and lib/libNAME.so in the sysroot (or only the given names) it
#   1. picks one function that the library defines (readelf),
#   2. links a tiny program that stores the address of that function in a volatile, with `-lNAME`,
#        a. by plain `zig cc`  -> "zig" column
#        b. by zigwrap         -> "zigwrap" column
# A library counts as AFFECTED when plain zig fails with "undefined symbol: <that function>",
# i.e. zig did not use the real library. The exit status is 1 if zigwrap fails on an affected library.
# Why it happens: zig's FreeBSD support has its own stub libraries (generated from lib/libc/freebsd/abilists) for the
# names m, stdthreads, thr, c, dl, rt, ld, util, execinfo, sys; a `-l` with one of these names is satisfied by the
# stub, which may not contain what the real library of an older release has, and the real file is never searched.
# Other names (kvm, procstat, ...) are searched in the -L directories as usual.

TARGET=$1; SYSROOT=$2; shift 2 2>/dev/null
[ -n "$TARGET" ] && [ -d "$SYSROOT" ] || { echo "usage: $0 TARGET SYSROOT [name ...]" >&2; exit 2; }
ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
ZW=${ZW:-$ROOT/zigwrap}
command -v readelf >/dev/null 2>&1 || PATH=$ROOT/tests/bin:$PATH
W=$(mktemp -d "${TMPDIR:-/tmp}/probe-libs.XXXXXX") || exit 2
trap 'rm -rf "$W"' EXIT

if [ $# -gt 0 ]; then NAMES=$*
else
    NAMES=$(for f in "$SYSROOT"/usr/lib/lib*.so "$SYSROOT"/lib/lib*.so; do [ -e "$f" ] && basename "$f" .so; done | sed 's/^lib//' | sort -u)
fi

pick_symbol() {   # $1 = library file. A function it defines (not a private/underscore one if possible)
    readelf -W --dyn-syms "$1" 2>/dev/null |
        awk '$1 ~ /^[0-9]+:$/ && $4 == "FUNC" && $5 != "LOCAL" && $7 != "UND" && $8 !~ /FBSDprivate/ { n=$8; sub(/@.*/, "", n); print n }' |
        sort -u | { grep -v '^_' || true; } | head -1
}

printf '%-14s %-28s %-6s %s\n' library symbol zig zigwrap
bad=0; affected=""
for n in $NAMES; do
    f=""
    for d in usr/lib lib; do [ -e "$SYSROOT/$d/lib$n.so" ] && { f=$(readlink -f "$SYSROOT/$d/lib$n.so"); break; }; done
    [ -n "$f" ] || { printf '%-14s %s\n' "$n" "(no such library)"; continue; }
    sym=$(pick_symbol "$f")
    [ -n "$sym" ] || { printf '%-14s %s\n' "$n" "(no function to probe)"; continue; }
    printf 'extern void %s(void);\nvoid *volatile keep = (void *)&%s;\nint main(void) { return keep == 0; }\n' "$sym" "$sym" > "$W/p.c"
    if zig cc -target "$TARGET" --sysroot="$SYSROOT" "$W/p.c" -o "$W/p1" -l"$n" >"$W/e1" 2>&1; then z=ok; else
        if grep -q "undefined symbol: $sym\$" "$W/e1"; then z=MISSING; else z=other; fi
    fi
    if "$ZW" cc -target "$TARGET" --sysroot="$SYSROOT" "$W/p.c" -o "$W/p2" -l"$n" >"$W/e2" 2>&1; then w=ok; else
        if grep -q "undefined symbol: $sym\$" "$W/e2"; then w=MISSING; else w=other; fi
    fi
    printf '%-14s %-28s %-6s %s\n' "$n" "$sym" "$z" "$w"
    if [ "$z" = MISSING ]; then
        affected="$affected $n"
        [ "$w" = ok ] || bad=1
    fi
    rm -f "$W/p1" "$W/p2"
done
echo "affected by zig ignoring the real library:${affected:- (none)}"
[ "$bad" -eq 0 ] || { echo "zigwrap does not fix every affected library" >&2; exit 1; }
