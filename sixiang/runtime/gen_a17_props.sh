#!/usr/bin/env bash
# Generate an Android 17 /dev/__properties__ tree by running the real init.
#
# init is the only component that knows how to build the 17 property area.
# It needs a real chroot with a writable tmpfs /dev (proot cannot fake this),
# so this script runs in CI with sudo. It stops after the area exists; init
# may still abort later on the qemu debuggerd thread.
#
#   sudo ./gen_a17_props.sh system.img outdir
set -euo pipefail

IMG=${1:?usage: gen_a17_props.sh system.img outdir}
OUT=${2:?usage: gen_a17_props.sh system.img outdir}
REPO=$(cd "$(dirname "$0")/../.." && pwd)
ROOT=$(mktemp -d)
mkdir -p "$OUT" "$ROOT"

cleanup() {
    umount "$ROOT/dev" 2>/dev/null || true
    umount "$ROOT/proc" 2>/dev/null || true
    umount "$ROOT/sys" 2>/dev/null || true
}
trap cleanup EXIT

echo "== unpack system =="
debugfs -R "rdump /system $ROOT" "$IMG" >/dev/null
# debugfs rdump puts the source basename under the destination
if [ -d "$ROOT/system/system" ]; then
    mv "$ROOT/system/system" "$ROOT/system.tmp"
    rmdir "$ROOT/system"
    mv "$ROOT/system.tmp" "$ROOT/system"
fi

echo "== unpack apex =="
python3 "$REPO/sixiang/apex/unpack.py" "$IMG" "$ROOT" >/dev/null

ln -sfn /apex/com.android.runtime/bin/linker64 "$ROOT/system/bin/linker64"
mkdir -p "$ROOT/linkerconfig" "$ROOT/dev" "$ROOT/proc" "$ROOT/sys"
# libselinux reads the vendor policy version before property_init. GSI
# system.img does not carry it (it is a vendor image file on devices);
# 10000.0 is the current platform sepolicy version.
mkdir -p "$ROOT/vendor/etc/selinux"
printf '10000.0\n' > "$ROOT/vendor/etc/selinux/plat_sepolicy_vers.txt"

RUN=()
if [ "$(uname -m)" != "aarch64" ]; then
    cp /usr/bin/qemu-aarch64-static "$ROOT/qemu-aarch64-static"
    RUN=(/qemu-aarch64-static)
fi

echo "== mounts =="
mount -t tmpfs tmpfs "$ROOT/dev"
# tmpfs hides the host /dev; init needs these before it can create
# /dev/__properties__.
mknod -m 666 "$ROOT/dev/null" c 1 3 2>/dev/null || cp -a /dev/null "$ROOT/dev/"
mknod -m 666 "$ROOT/dev/zero" c 1 5 2>/dev/null || cp -a /dev/zero "$ROOT/dev/"
mknod -m 666 "$ROOT/dev/random" c 1 8 2>/dev/null || cp -a /dev/random "$ROOT/dev/"
mknod -m 666 "$ROOT/dev/urandom" c 1 9 2>/dev/null || cp -a /dev/urandom "$ROOT/dev/"
mknod -m 600 "$ROOT/dev/kmsg" c 1 11 2>/dev/null || true
mount -t proc proc "$ROOT/proc"
mount -t sysfs sysfs "$ROOT/sys"

echo "== linkerconfig =="
chroot "$ROOT" "${RUN[@]}" /apex/com.android.runtime/bin/linkerconfig --target /linkerconfig \
    > "$OUT/linkerconfig.log" 2>&1 || true
ls -l "$ROOT/linkerconfig" >> "$OUT/linkerconfig.log" 2>&1 || true

echo "== init =="
# init must be PID 1. Never fall back to a plain chroot here: that would
# overwrite a useful PID-1 log with a guaranteed SIGABRT.
if command -v unshare >/dev/null 2>&1; then
    timeout 30 unshare --pid --fork --mount-proc \
        strace -D -f -o "$OUT/init.strace" \
        chroot "$ROOT" "${RUN[@]}" /system/bin/init second_stage \
        > "$OUT/init.log" 2>&1 || true
else
    timeout 25 chroot "$ROOT" "${RUN[@]}" /system/bin/init second_stage \
        > "$OUT/init.log" 2>&1 || true
fi

dmesg > "$OUT/dmesg.txt" 2>&1 || true

echo "== collect =="
if [ -d "$ROOT/dev/__properties__" ]; then
    cp -a "$ROOT/dev/__properties__" "$OUT/"
    find "$OUT/__properties__" -maxdepth 1 -type f -printf '%f %s\n' | sort \
        > "$OUT/properties.txt"
    # Same libc property path servicemanager uses; proves the area works.
    timeout 8 chroot "$ROOT" /system/bin/getprop ro.build.version.sdk \
        > "$OUT/getprop.txt" 2>&1 || true

    # App-side /dev rewrite: patch the 19-byte property path in bionic and
    # keep the area on fd 3. Remove /dev/__properties__ so a success can only
    # come through the fd.
    cp "$ROOT/system/lib64/libc.so" "$ROOT/system/lib64/libc.so.orig"
    python3 "$REPO/sixiang/runtime/patch_a17_libc.py" \
        "$ROOT/system/lib64/libc.so" > "$OUT/patch.log" 2>&1 || true
    exec 3< "$OUT/__properties__"
    rm -rf "$ROOT/dev/__properties__"
    timeout 8 chroot "$ROOT" /system/bin/getprop ro.build.version.sdk \
        > "$OUT/getprop-fd3.txt" 2>&1 || true
    timeout 8 chroot "$ROOT" /system/bin/servicemanager \
        > "$OUT/servicemanager.log" 2>&1 || true
    exec 3<&-
    echo "OK: $(du -sh "$OUT/__properties__" | cut -f1)"
else
    echo "MISSING /dev/__properties__" >&2
    ls -la "$ROOT/dev" > "$OUT/dev.txt" 2>&1 || true
    cp -a "$ROOT/system/etc/init" "$OUT/" 2>/dev/null || true
    exit 0
fi

if [ -d "$ROOT/linkerconfig" ]; then
    cp -a "$ROOT/linkerconfig" "$OUT/"
fi
echo "done"