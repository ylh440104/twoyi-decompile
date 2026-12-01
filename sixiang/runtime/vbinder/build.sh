#!/usr/bin/env bash
# Build the vbinder shim for an Android 17 guest.
#
# The shim must be a bionic-loadable aarch64 shared object, but it only needs
# libc through undefined symbols resolved by the guest linker.  A plain
# aarch64-linux-gnu gcc is enough; do not link libc.
set -euo pipefail
cd "$(dirname "$0")"

: "${OUT:=system/lib64}"
gcc -shared -fPIC -nostdlib -fno-stack-protector \
    -o "$OUT/libvb17.so" vb17.c
echo "built $OUT/libvb17.so"
