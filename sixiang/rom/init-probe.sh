#!/usr/bin/env bash
# Probe: how far does the real Android 37 `init` get inside our container?
#
# Runs on the device (or in any proot with the aarch64 loader). It stages the
# bionic-api37 bundle, drops in a real libc/linker64/libm closure, and then runs
#
#     mini_loader --interp <linker64> init
#
# printing what init itself prints before it dies. Each round it resolves one
# "library X not found" by copying X from the given lib dirs, so the report ends
# with the *first* dependency the staged set cannot satisfy.
#
#   ./init-probe.sh <loader> <guest-bundle.zip> [extra-lib-dir ...]
#
# Example on the phone:
#   ./init-probe.sh /tmp/mini_loader \
#       sixiang/guest/dist/sixiang-guest.zip /sdcard/twoyi/libs33
set -uo pipefail

LOADER=${1:?usage: init-probe.sh <loader> <guest-bundle.zip> [libdir ...]}
BUNDLE=${2:?missing guest bundle}
shift 2 || true
EXTRA_LIBS=("$@")

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(mktemp -d)
BIN=$ROOT/system/bin
LIB=$ROOT/system/lib64
mkdir -p "$BIN" "$LIB"

say() { echo "[init-probe] $*"; }

say "staging $HERE/bionic-api37.zip"
unzip -q "$HERE/bionic-api37.zip" -d "$BIN" || exit 1

say "staging libc/linker64 closure from $BUNDLE"
unzip -q -o "$BUNDLE" -d "$ROOT/g" || exit 1
cp -f "$ROOT"/g/system/lib64/*.so "$LIB"/ 2>/dev/null
cp -f "$ROOT"/g/system/bin/linker64 "$BIN"/linker64 2>/dev/null
[ -f "$LIB/libc.so" ] || { say "no libc.so in the bundle"; exit 1; }

for d in "${EXTRA_LIBS[@]:-}"; do
    [ -n "$d" ] && [ -d "$d" ] || continue
    say "merging extra libs from $d"
    cp -f "$d"/*.so "$LIB"/ 2>/dev/null
done

RUN=(env LD_LIBRARY_PATH="$LIB" timeout 8 "$LOADER"
     --interp "$BIN/linker64" "$BIN/init")

for round in 1 2 3 4 5 6 7 8; do
    out=$("${RUN[@]}" 2>&1)
    miss=$(printf '%s\n' "$out" | grep -o 'library "[^"]*" not found' | head -1 \
           | sed 's/library "//; s/" not found//')
    if [ -z "$miss" ]; then
        say "no unresolved library (round $round) -- init code is running"
        printf '%s\n' "$out" | head -30
        say "VERDICT: init reached its own code"
        exit 0
    fi
    copied=0
    for d in "${EXTRA_LIBS[@]:-}"; do
        if [ -n "$d" ] && [ -f "$d/$miss" ]; then
            cp -f "$d/$miss" "$LIB"/ && copied=1 && break
        fi
    done
    if [ "$copied" = "1" ]; then
        say "round $round: + $miss"
        continue
    fi
    say "round $round: MISSING $miss (not in any provided lib dir)"
    printf '%s\n' "$out" | tail -4
    say "VERDICT: stuck on the lib closure, not on a syscall"
    exit 2
done

say "VERDICT: gave up after 8 rounds"
exit 3