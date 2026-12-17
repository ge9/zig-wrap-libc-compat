#!/bin/sh
# run-tests.sh - tests for zigwrap / zigwrap-env, from plan checks to building and running C / C++ / Zig programs.
#
# Usage: tests/run-tests.sh [options] [pattern]
#   pattern                 only the tests whose name matches this grep pattern (default: all)
#   -l, --list              list the test names and exit
#   --linux                 only Linux tests (names containing "linux"; no FreeBSD sysroot needed)
#   --freebsd               only FreeBSD tests (names containing "fbsd") plus the target-independent ones
#   --linux-versions "V.."  glibc versions to test (default "2.5 2.12 2.28", env LINUX_VERSIONS)
#   --freebsd-version V     FreeBSD target version, which should match the sysroot (default 11.0, env FBSD_VERSION)
#   --sysroot DIR           FreeBSD sysroot (default ~/A/claude/tools/freebsd/sysroot-11.4, env FBSD_SYSROOT)
#   --timeout SEC           kill a test that runs longer than this (default 600, env TEST_TIMEOUT)
#   -k, --keep              keep the work directory (build outputs and one log per test)
# Examples:
#   tests/run-tests.sh --freebsd --freebsd-version 13.0 --sysroot ~/fbsd/13.0
#   tests/run-tests.sh --linux --linux-versions 2.17 build/
#
# Needed: zig on PATH (0.16 and 0.17 were used), a POSIX sh, python3 (only for the json / ELF checks).
# Linux binaries are RUN when the host is x86_64 Linux. FreeBSD binaries are only built and linked, never run.
# The FreeBSD sysroot is the extracted lib/, usr/lib/ and usr/include/ of base.txz of the release.
#   NOTE: zigwrap-env writes into the sysroot (it fixes absolute symlinks and linker scripts, adds zigwrap/).
# readelf: the sysroot symbol scan needs it. If the host has none, tests/bin/readelf (a tiny python stand-in) is used.

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
SRC=$ROOT/tests/src
ZW=$ROOT/zigwrap
ZE=$ROOT/zigwrap-env
FBSD_SYSROOT=${FBSD_SYSROOT:-$HOME/A/claude/tools/freebsd/sysroot-11.4}
FBSD_VERSION=${FBSD_VERSION:-11.0}
LINUX_VERSIONS=${LINUX_VERSIONS:-"2.5 2.12 2.28"}
TEST_TIMEOUT=${TEST_TIMEOUT:-600}
ONLY=""; FILTER=""; LIST=""
while [ $# -gt 0 ]; do
    case "$1" in
        -l|--list)           LIST=1 ;;
        --linux)             ONLY=linux ;;
        --freebsd)           ONLY=fbsd ;;
        --linux-versions)    LINUX_VERSIONS=$2; shift ;;
        --freebsd-version)   FBSD_VERSION=$2; shift ;;
        --sysroot)           FBSD_SYSROOT=$2; shift ;;
        --timeout)           TEST_TIMEOUT=$2; shift ;;
        -k|--keep)           KEEP=1 ;;
        -*)                  echo "unknown option: $1" >&2; exit 2 ;;
        *)                   FILTER=$1 ;;
    esac
    shift
done
case "$FBSD_SYSROOT" in /*) ;; *) FBSD_SYSROOT=$PWD/$FBSD_SYSROOT ;; esac

command -v zig >/dev/null 2>&1 || { echo "zig not found in PATH" >&2; exit 2; }
command -v readelf >/dev/null 2>&1 || PATH=$ROOT/tests/bin:$PATH

OUT=$(mktemp -d "${TMPDIR:-/tmp}/zigwrap-tests.XXXXXX") || exit 2
export ZIGWRAP_CACHE_DIR=$OUT/cache
unset ZIGWRAP_TARGET ZIGWRAP_SYSROOT ZIGWRAP_SHIMS ZIGWRAP_EXTRA_FLAGS ZIGWRAP_SYSROOT_LIBS ZIGWRAP_NO_ISYSTEM \
      ZIGWRAP_ALLOW_NO_SYSROOT ZIGWRAP_AUTO_SHIMS ZIGWRAP_SHIM_DIR ZIGWRAP_DRY_RUN ZIGWRAP_VERBOSE ZIG_LIBC
[ -n "$KEEP" ] || trap 'rm -rf "$OUT"' EXIT

CAN_RUN=0
[ "$(uname -s)" = Linux ] && [ "$(uname -m)" = x86_64 ] && CAN_RUN=1
HAVE_FBSD=0
[ -d "$FBSD_SYSROOT/usr/include" ] && HAVE_FBSD=1
LTARGETS=""; for v in $LINUX_VERSIONS; do LTARGETS="$LTARGETS linux-$v"; done
FTARGET=fbsd-$FBSD_VERSION
LV1=${LINUX_VERSIONS%% *}      # the Linux version used by the single-target tests

NPASS=0; NFAIL=0; NSKIP=0

kill_tree() {   # kill a process and all its descendants
    for _c in $(pgrep -P "$1" 2>/dev/null); do kill_tree "$_c"; done
    kill -TERM "$1" 2>/dev/null
}

# t NAME 'shell snippet'   run the snippet in a subshell (set -e); PASS if it exits 0
t() {
    case "$ONLY" in
        linux) case "$1" in *fbsd*) return 0 ;; esac ;;
        fbsd)  case "$1" in *linux*) return 0 ;; esac ;;
    esac
    [ -n "$LIST" ] && { echo "$1"; return; }
    [ -z "$FILTER" ] || echo "$1" | grep -q -- "$FILTER" || return 0
    log=$OUT/log.$(echo "$1" | tr -c 'A-Za-z0-9._-' '_')
    [ -t 1 ] && printf 'RUN   %s\r' "$1"
    ( set -e; eval "$2" ) >"$log" 2>&1 &
    pid=$!
    ( i=0; while [ "$i" -lt "$TEST_TIMEOUT" ] && kill -0 "$pid" 2>/dev/null; do sleep 1; i=$((i + 1)); done
      if kill -0 "$pid" 2>/dev/null; then echo "TIMEOUT after ${TEST_TIMEOUT}s" >> "$log"; kill_tree "$pid"; fi ) &
    wd=$!
    wait "$pid"; rc=$?
    kill "$wd" 2>/dev/null
    [ -t 1 ] && printf '\033[K'
    if [ "$rc" -eq 0 ]; then
        echo "PASS  $1"; NPASS=$((NPASS + 1))
    else
        echo "FAIL  $1"; NFAIL=$((NFAIL + 1)); tail -n 15 "$log" | sed 's/^/        | /'
    fi
}
# tf NAME 'snippet'   the snippet must FAIL (non-zero exit); its output must contain $EXPECT
tf() {
    t "$1" "if ( $2 ) >\$OUT/neg.out 2>&1; then echo 'unexpectedly succeeded'; exit 1; fi; cat \$OUT/neg.out; grep -q -- \"\$EXPECT\" \$OUT/neg.out"
}
skip() { [ -n "$LIST" ] && return; echo "SKIP  $1 ($2)"; NSKIP=$((NSKIP + 1)); }

# ---------------------------------------------------------------------------------------------
# helpers used inside the snippets
# ---------------------------------------------------------------------------------------------
# target_args NAME (linux-2.12 | fbsd-11.0) -> sets TARGET, SR (the --sysroot option, empty for Linux)
target_args() {
    case "$1" in
        linux-*) TARGET=x86_64-linux-gnu.${1#linux-}; SR="" ;;
        fbsd-*)  TARGET=x86_64-freebsd.${1#fbsd-};    SR="--sysroot=$FBSD_SYSROOT" ;;
    esac
}
# is_freebsd_elf FILE: an ELF file whose interpreter is the FreeBSD one (zig leaves EI_OSABI at 0)
is_freebsd_elf() { python3 -I -c 'import sys; d=open(sys.argv[1],"rb").read(); sys.exit(0 if d[:4]==b"\x7fELF" and b"/libexec/ld-elf.so.1" in d else 1)' "$1"; }
# check_bin NAME EXE EXPECTED_OUTPUT: run it for Linux targets on a Linux host, otherwise only check the ELF type
check_bin() {
    case "$1" in
        fbsd-*) is_freebsd_elf "$2" ;;
        *)  if [ "$CAN_RUN" = 1 ]; then [ "$("$2")" = "$3" ]; else echo "(not run: host is not x86_64 Linux)"; fi ;;
    esac
}
# build_run NAME KIND SRCFILE EXPECTED [SHIMS [EXTRA_ARGS...]]: build SRCFILE (KIND = cc or c++) for target NAME and check it
build_run() {
    _n=$1; _k=$2; _s=$3; _e=$4; _shims=${5:-}; shift $(($# < 5 ? $# : 5))
    target_args "$_n"
    ZIGWRAP_SHIMS=$_shims "$ZW" "$_k" -target "$TARGET" $SR "$@" "$SRC/$_s" -o "$OUT/$_n-$_s.exe"
    check_bin "$_n" "$OUT/$_n-$_s.exe" "$_e"
}
# zig_build NAME: zig build of hello.zig through `zigwrap-env run` (build.zig links the shim objects and sets the libc file)
zig_build() {
    target_args "$1"
    rm -rf "$OUT/zig-$1"; mkdir -p "$OUT/zig-$1"; cp "$SRC/hello.zig" "$SRC/build.zig" "$OUT/zig-$1/"
    cd "$OUT/zig-$1"
    # Target and sysroot go through the environment, not zig build options: --libc / --sysroot given to `zig build`
    # would also apply to the build runner, which is built for the HOST (and breaks on a FreeBSD host).
    case "$1" in
        fbsd-*) ZIGWRAP_TARGET=$TARGET ZIGWRAP_SYSROOT=$FBSD_SYSROOT "$ZE" run -- zig build -Dtarget=$TARGET ;;
        *)      "$ZE" run -- zig build -Dtarget=$TARGET ;;
    esac
    case "$1" in
        fbsd-*) is_freebsd_elf zig-out/bin/hello-zig ;;
        *)      check_bin "$1" zig-out/bin/hello-zig "zig ok" ;;
    esac
}

# ---------------------------------------------------------------------------------------------
# 1. plan / option handling
# ---------------------------------------------------------------------------------------------
# Test names contain "linux" or "fbsd" when they need that kind of target (see --linux / --freebsd).
t plan/list-shims          '"$ZE" --list-shims | grep -q "^copy_file_range "'
t plan/no-target-passthrough '"$ZW" cc --version | grep -qi clang'
t plan/cc-D-target-is-a-macro  'cd "$OUT"; "$ZW" cc -Dtarget=foo -c "$SRC/hello.c" -o "$OUT/macro.o"'      # must NOT be taken as -target foo
t plan/linux-json-valid    '"$ZE" --format=json -target x86_64-linux-gnu.2.12 | python3 -I -c "import json,sys; json.load(sys.stdin)"'
t plan/linux-2.12-shims    'j=$("$ZE" --format=json -target x86_64-linux-gnu.2.12); echo "$j" | grep -q "getauxval-linux"; echo "$j" | grep -q "sendmmsg"'
t plan/linux-cpu-model-matches-zig '
    # the cpu_model shim is active exactly when this zig lacks __cpu_model (decided by linking probe.c)
    if zig cc -target x86_64-linux-gnu.2.12 "$SRC/cpu-features.c" -o "$OUT/cpu-probe" >/dev/null 2>&1; then want=0; else want=1; fi
    "$ZE" --format=json -target x86_64-linux-gnu.2.12 | grep -q "\"cpu_model\"" && have=1 || have=0
    echo "zig links __cpu_model by itself: want shim=$want have shim=$have"; [ "$want" = "$have" ]'
t plan/linux-2.28-no-getauxval '! "$ZE" --format=json -target x86_64-linux-gnu.2.28 | grep -q "getauxval-linux"'
t plan/linux-target-from-env   'ZIGWRAP_TARGET=x86_64-linux-gnu.2.12 "$ZE" --format=json | grep -q getauxval-linux'
t plan/linux-target-from-extra-flags 'ZIGWRAP_EXTRA_FLAGS="-target x86_64-linux-gnu.2.12" "$ZE" --format=json | grep -q getauxval-linux'
t plan/linux-dry-run-link    'ZIGWRAP_DRY_RUN=1 "$ZW" cc -target x86_64-linux-gnu.2.12 "$SRC/hello.c" -o "$OUT/x" | grep -q "^\[zigwrap link\] zig cc .*getauxval"'
t plan/linux-dry-run-compile 'ZIGWRAP_DRY_RUN=1 "$ZW" cc -target x86_64-linux-gnu.2.12 -c "$SRC/hello.c" -o "$OUT/x.o" | grep "^\[zigwrap compile\]" | grep -qv "getauxval"'
EXPECT="not supported for Linux" tf plan/linux-rejects-sysroot '"$ZE" -target x86_64-linux-gnu.2.12 --sysroot /tmp'
EXPECT="provide the same symbol" tf plan/linux-duplicate-provides '
    mkdir -p "$OUT/dupshims/a/src" "$OUT/dupshims/b/src"
    for n in a b; do echo "int zw_dup(void){return 1;}" > "$OUT/dupshims/$n/src/x.c"; echo zw_dup > "$OUT/dupshims/$n/provides.txt"; done
    ZIGWRAP_SHIM_DIR="$OUT/dupshims" "$ZE" -target x86_64-linux-gnu.2.12'

EXPECT="requires --sysroot"      tf plan/fbsd-needs-sysroot   '"$ZE" -target x86_64-freebsd.$FBSD_VERSION'
EXPECT="must not be"             tf plan/fbsd-rejects-usr-lib-sysroot '"$ZE" -target x86_64-freebsd.$FBSD_VERSION --sysroot /usr/lib'
EXPECT="not a directory"         tf plan/fbsd-rejects-missing-sysroot '"$ZE" -target x86_64-freebsd.$FBSD_VERSION --sysroot "$OUT/nonexistent"'
t plan/fbsd-header-merge '
    # two shims that both provide unistd.h are merged into one forwarding header
    d=$(ZIGWRAP_AUTO_SHIMS=0 ZIGWRAP_SHIMS="copy_file_range pipe2-freebsd" ZIGWRAP_ALLOW_NO_SYSROOT=1 "$ZE" -target x86_64-freebsd.$FBSD_VERSION --force 2>/dev/null | tr -d "\047" | sed -n "s/.*COMPILE_ARGS=.*-I\([^ ]*\).*/\1/p")
    f=$d/unistd.h; cat "$f"
    [ "$(grep -c "^#include \"" "$f")" = 2 ]; grep -q "^#include_next <unistd.h>" "$f"'
if [ "$HAVE_FBSD" = 1 ]; then
t plan/fbsd-libc-start1-not-needed-with-sysroot '
    # with a sysroot the crt1.o of the sysroot is used, so the libc_start1 shim (for the crt1 bundled with zig) is not needed
    ! "$ZE" --format=json -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" | grep -q libc_start1'
fi
t plan/fbsd-no-sysroot-allowed '
    ZIGWRAP_ALLOW_NO_SYSROOT=1 "$ZW" cc -target x86_64-freebsd.$FBSD_VERSION "$SRC/hello.c" -o "$OUT/nosr.exe"; is_freebsd_elf "$OUT/nosr.exe"'

if [ "$HAVE_FBSD" = 1 ]; then
t plan/fbsd-sysroot-ready '
    # the first use of a sysroot rewrites symlinks and linker scripts; this can take a while for a big sysroot
    ZIGWRAP_VERBOSE=1 "$ZE" -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" >/dev/null
    grep -q "$FBSD_SYSROOT/lib/libc.so" "$FBSD_SYSROOT/usr/lib/libc.so"; [ -e "$FBSD_SYSROOT$FBSD_SYSROOT/lib/libc.so.7" ]'
t plan/fbsd-relative-sysroot '
    cd "$(dirname "$FBSD_SYSROOT")"; "$ZE" -target x86_64-freebsd.$FBSD_VERSION --sysroot "$(basename "$FBSD_SYSROOT")" >/dev/null
    grep -q "$FBSD_SYSROOT" "$FBSD_SYSROOT/usr/lib/libc.so"'
t plan/fbsd-sysroot-from-env '
    ZIGWRAP_TARGET=x86_64-freebsd.$FBSD_VERSION ZIGWRAP_SYSROOT=$FBSD_SYSROOT "$ZW" cc "$SRC/hello.c" -o "$OUT/envsr.exe"; is_freebsd_elf "$OUT/envsr.exe"'
t plan/fbsd-dry-run-no-isystem '
    ZIGWRAP_DRY_RUN=1 "$ZW" cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" -c "$SRC/hello.c" | grep -q -- "-isystem"
    ! ZIGWRAP_NO_ISYSTEM=1 ZIGWRAP_DRY_RUN=1 "$ZW" cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" -c "$SRC/hello.c" | grep -q -- "-isystem"'
t plan/fbsd-sysroot-local-dirs '
    # a sysroot without usr/local/lib makes lld warn on every link
    sr=$OUT/sr-local; rm -rf "$sr"; cp -a "$FBSD_SYSROOT" "$sr"; rm -rf "$sr/usr/local"
    "$ZW" cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$sr" "$SRC/hello.c" -o "$OUT/local.exe" 2>"$OUT/local.err"
    [ -d "$sr/usr/local/lib" ]; ! grep -q "unable to open library directory" "$OUT/local.err"
    rm -rf "$sr"'
t plan/fbsd-fixes-ss_sp-type '
    # FreeBSD 9.x - 10.x have "char *ss_sp" (11 has "void *"): simulate it on a copy of the sysroot
    sr=$OUT/sr-ss; rm -rf "$sr"; cp -a "$FBSD_SYSROOT" "$sr"
    sed -i.bak -E "s/void[[:space:]]*\*[[:space:]]*ss_sp;/char *ss_sp;/" "$sr/usr/include/sys/signal.h"
    grep -q "char[[:space:]]*\*[[:space:]]*ss_sp;" "$sr/usr/include/sys/signal.h"
    printf "#include <signal.h>\nvoid f(void *p) { stack_t ss; ss.ss_sp = p; }\n" > "$OUT/ss.cpp"
    "$ZW" c++ -target x86_64-freebsd.$FBSD_VERSION --sysroot "$sr" -c "$OUT/ss.cpp" -o "$OUT/ss.o"
    grep -q "void[[:space:]]*\*[[:space:]]*ss_sp;" "$sr/usr/include/sys/signal.h"; [ -f "$sr/usr/include/sys/signal.h.orig" ]
    rm -rf "$sr"'
else
skip "plan/fbsd-*" "no FreeBSD sysroot at $FBSD_SYSROOT"
fi

# ---------------------------------------------------------------------------------------------
# 2. building C / C++ programs: the same sources for every target
# ---------------------------------------------------------------------------------------------
for n in $LTARGETS $FTARGET; do
    case $n in
        fbsd-*)
            if [ "$HAVE_FBSD" = 0 ]; then skip "build/$n/*" "no FreeBSD sysroot"; continue; fi
            # Nothing is named here on purpose: a shim whose function the libc lacks turns on its header too.
            # (zig builds its own libc++ for the target, and libc++ calls copy_file_range, so the declaration
            # must be visible through the include dir of the ZIG_LIBC file.)
            S="" ;;
        *)  S="" ;;
    esac
    t build/$n/c-hello   "build_run $n cc  hello.c   'hello ok'"
    t build/$n/c-threads "build_run $n cc  threads.c 'threads ok 4000 dtors=4' '' -lpthread"
    t build/$n/cxx-hello "build_run $n c++ hello.cpp 'cpp ok 45 caught tls-dtor=1' '$S' -std=c++17"
    t build/$n/c-shims   "build_run $n cc  shims.c   'shims ok' '$S' -D_GNU_SOURCE -lpthread"
    case $n in linux-*) t build/$n/c-linux-shims "build_run $n cc linux-shims.c 'linux shims ok' '' -D_GNU_SOURCE -lpthread" ;; esac
    # __builtin_cpu_supports / target_clones need __cpu_model (zig 0.16 lacks it: the cpu_model shim is then used)
    t build/$n/c-cpu-features   "build_run $n cc  cpu-features.c   'cpu ok'"
    t build/$n/cxx-cpu-features "build_run $n c++ cpu-features.cpp 'cpu ok' '' -std=c++17"
done
# Without the -isystem flags zigwrap-env normally adds, the headers must still be found through the ZIG_LIBC file.
if [ "$HAVE_FBSD" = 1 ]; then
    t build/$FTARGET/no-isystem/c-hello   "export ZIGWRAP_NO_ISYSTEM=1; build_run $FTARGET cc  hello.c   'hello ok'"
    t build/$FTARGET/no-isystem/cxx-hello "export ZIGWRAP_NO_ISYSTEM=1; build_run $FTARGET c++ hello.cpp 'cpp ok 45 caught tls-dtor=1' 'copy_file_range' -std=c++17"
    t build/$FTARGET/no-isystem/c-shims   "export ZIGWRAP_NO_ISYSTEM=1; build_run $FTARGET cc  shims.c   'shims ok' 'copy_file_range pthread_name_np-freebsd clock_nanosleep' -lpthread"
fi
# -lexecinfo / -lutil: zig does not look for the real libraries on FreeBSD; zigwrap-env links the sysroot file for every -lNAME it finds there.
if [ "$HAVE_FBSD" = 1 ]; then
    # every library of the sysroot: where plain zig does not use the real file, zigwrap must (see tests/probe-libs.sh)
    t lib/$FTARGET/sweep-all-l-libs '"$ROOT/tests/probe-libs.sh" x86_64-freebsd.$FBSD_VERSION "$FBSD_SYSROOT" | tee "$OUT/sweep.txt"'
    t claim/$FTARGET-plain-zig-ignores-lexecinfo '
        ! zig cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" "$SRC/execinfo.c" -o "$OUT/ei.exe" -lexecinfo 2>"$OUT/ei.err"; grep -q "undefined symbol: backtrace" "$OUT/ei.err"'
    t build/$FTARGET/lib-execinfo "build_run $FTARGET cc execinfo.c 'execinfo ok' '' -lexecinfo"
    t build/$FTARGET/lib-util     "build_run $FTARGET cc util.c     'util ok'     '' -lutil"
    t build/$FTARGET/lib-execinfo-sysroot-libs "export ZIGWRAP_SYSROOT_LIBS=execinfo; build_run $FTARGET cc execinfo.c 'execinfo ok'"
    t plan/fbsd-sysroot-libs-in-link-args '
        # (an assignment in front of a shell function call is not exported by every sh, so it is exported explicitly)
        export ZIGWRAP_SYSROOT_LIBS=execinfo
        ZIGWRAP_DRY_RUN=1 "$ZW" cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" "$SRC/execinfo.c" -o "$OUT/x" | grep -q "libexecinfo.so"'
    t build/$FTARGET/lib-execinfo-cxx "build_run $FTARGET c++ execinfo.c 'execinfo ok' '' -lexecinfo -x c"
fi
# <malloc.h> does not work on FreeBSD (the real one is an #error); the opt-in malloc_h-freebsd shim replaces it.
if [ "$HAVE_FBSD" = 1 ]; then
    t build/$FTARGET/malloc-h-shim "build_run $FTARGET cc malloc-h.c 'malloc.h ok' malloc_h-freebsd"
    t build/$FTARGET/malloc-h-needs-opt-in '! "$ZW" cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" -c "$SRC/malloc-h.c" -o "$OUT/m.o"'
fi
# a compile-only step followed by a separate link step (the way make / cmake do it)
t build/linux-$LV1/separate-compile-link "
    \"\$ZW\" cc -target x86_64-linux-gnu.$LV1 -c \"\$SRC/hello.c\" -o \"\$OUT/sep.o\"
    \"\$ZW\" cc -target x86_64-linux-gnu.$LV1 \"\$OUT/sep.o\" -o \"\$OUT/sep.exe\"; check_bin linux-$LV1 \"\$OUT/sep.exe\" 'hello ok'"
# the target given through the environment only (CC="zigwrap cc" style)
t build/linux-$LV1/target-from-env "
    ZIGWRAP_TARGET=x86_64-linux-gnu.$LV1 \"\$ZW\" cc \"\$SRC/hello.c\" -o \"\$OUT/envt.exe\"; check_bin linux-$LV1 \"\$OUT/envt.exe\" 'hello ok'"
# a shared library
t build/linux-$LV1/shared-library "
    \"\$ZW\" cc -target x86_64-linux-gnu.$LV1 -shared -fPIC \"\$SRC/hello.c\" -Dmain=zw_main -o \"\$OUT/libx.so\"; [ -s \"\$OUT/libx.so\" ]"

# ---------------------------------------------------------------------------------------------
# 2b. claims about zig itself (these document how plain `zig cc` behaves, and what zigwrap changes)
# ---------------------------------------------------------------------------------------------
# A function that zig's headers declare but an old glibc lacks: compiles, fails only at link time.
t claim/linux-2.12-getauxval-declared-but-missing '
    zig cc -target x86_64-linux-gnu.2.12 -c "$SRC/getauxval.c" -o "$OUT/ga.o"
    ! zig cc -target x86_64-linux-gnu.2.12 "$OUT/ga.o" -o "$OUT/ga" 2>"$OUT/ga.err"; grep -q "undefined symbol: getauxval" "$OUT/ga.err"'
t claim/linux-2.16-getauxval-exists  'zig cc -target x86_64-linux-gnu.2.16 "$SRC/getauxval.c" -o "$OUT/ga16"'
t claim/linux-2.12-getauxval-fixed-by-zigwrap 'build_run linux-2.12 cc getauxval.c "pagesz ok"'
# FreeBSD <= 11: zig's built-in headers have the FreeBSD 12+ struct stat; only sysroot headers give the right layout.
if [ "$HAVE_FBSD" = 1 ]; then
    case "$FBSD_VERSION" in
    [0-9].*|1[01].*)
    t claim/$FTARGET-zig-builtin-headers-are-newer '
        ! zig cc -target x86_64-freebsd.$FBSD_VERSION -DEXPECT_STAT_SIZE=120 -c "$SRC/stat-layout.c" -o "$OUT/st.o" 2>"$OUT/st.err"; grep -q "static assertion" "$OUT/st.err"'
    t claim/$FTARGET-plain-sysroot-keeps-zig-headers '
        ! zig cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" -DEXPECT_STAT_SIZE=120 -c "$SRC/stat-layout.c" -o "$OUT/st.o" 2>"$OUT/st.err"; grep -q "static assertion" "$OUT/st.err"'
    t claim/$FTARGET-zigwrap-uses-sysroot-headers '
        "$ZW" cc -target x86_64-freebsd.$FBSD_VERSION --sysroot "$FBSD_SYSROOT" -DEXPECT_STAT_SIZE=120 -c "$SRC/stat-layout.c" -o "$OUT/st.o"' ;;
    *) skip "claim/$FTARGET-stat-layout" "struct stat changed in FreeBSD 12; only meaningful for 11 and older" ;;
    esac
fi

# ---------------------------------------------------------------------------------------------
# 3. Zig (zig build through `zigwrap-env run`, which links the shim objects)
# ---------------------------------------------------------------------------------------------
for n in $LTARGETS; do t zig/$n "zig_build $n"; done
if [ "$HAVE_FBSD" = 1 ]; then t zig/$FTARGET "zig_build $FTARGET"; else skip "zig/$FTARGET" "no FreeBSD sysroot"; fi
t zig/run-without-target 'cd "$OUT"; "$ZE" run -- true 2>&1 | grep -q "no target found"'
t zig/linux-run-dry-run  'ZIGWRAP_DRY_RUN=1 "$ZE" run -- zig build -Dtarget=x86_64-linux-gnu.2.12 | grep -q "ZIGWRAP_SHIM_OBJECTS=.*getauxval"'

[ -n "$LIST" ] && exit 0
echo
echo "passed: $NPASS  failed: $NFAIL  skipped: $NSKIP"
[ -n "$KEEP" ] && echo "work directory kept: $OUT"
[ "$NFAIL" -eq 0 ]
