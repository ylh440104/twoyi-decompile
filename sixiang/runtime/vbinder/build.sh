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

# Same shim plus the property overlay (ro.zygote, ro.hardware.egl, ...).
# The overlay calls into bionic through dlopen("/system/lib64/libc.so",
# RTLD_NOLOAD); a plain "libc.so" lookup would load a second copy of libc.
gcc -shared -fPIC -nostdlib -fno-stack-protector \
    -o "$OUT/libvb17p.so" vb17.c propov.c
echo "built $OUT/libvb17p.so"