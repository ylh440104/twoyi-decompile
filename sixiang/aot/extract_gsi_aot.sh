#!/usr/bin/env bash
# Extract the precompiled framework code from an Android GSI system.img.
#
# The CP2A GSI already contains the AOT output that twoyi also ships:
# system/framework/oat/arm64 has .odex/.vdex/.art, and each system app has
# its own vdex. Copying this tree is what keeps the first boot from running
# dex2oat. debugfs reads the ext4 image without mount/root.
#
#   ./extract_gsi_aot.sh system.img /tmp/a17
set -euo pipefail

IMG=${1:?usage: extract_gsi_aot.sh system.img rootfs}
OUT=${2:?usage: extract_gsi_aot.sh system.img rootfs}

mkdir -p "$OUT/system"
echo "== framework =="
debugfs -R "rdump /system/framework $OUT/system/framework" "$IMG" >/dev/null
du -sh "$OUT/system/framework"
for ext in odex vdex art; do
    printf '%-5s %s\n' "$ext" "$(find "$OUT/system/framework" -name "*.$ext" | wc -l)"
done

echo "== system app / priv-app vdex =="
for d in app priv-app; do
    n=$(debugfs -R "ls -l /system/$d" "$IMG" 2>/dev/null | grep -c '^ ' || true)
    echo "$d dirs: $n"
done

echo
echo "No dex2oat is needed for the framework: the GSI is already precompiled."
echo "Keep this tree next to system/bin and system/lib64 in the runtime rootfs."