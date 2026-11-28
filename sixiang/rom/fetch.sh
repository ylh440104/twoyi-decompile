#!/usr/bin/env bash
# Fetch a guest Android system image and pull out the files R7 needs.
#
# This does NOT boot anything. It is the step before that: it turns "we need a
# ROM" into a concrete set of files in out/system/... that a later init/zygote
# attempt can be built against.
#
# It is parameterised on purpose: the image must be pinned by URL + sha256 by
# whoever runs it, so the same input always produces the same bundle.
#
#   ./fetch.sh <url> <sha256> [outdir]
#
# Typical inputs
#   * twoyi's ROM release asset   (github.com/twoyi/twoyi/releases)   <- patched, GPL-3.0
#   * an AOSP GSI                 (developer.android.com/topic/generic-system-image/releases)
#
# A stock GSI is not enough to *boot* under an app uid: init calls mount(),
# setuid() and property_set(), all of which fail for untrusted_app. twoyi ships
# patched binaries for exactly that reason. This script only stages files.
set -uo pipefail

URL=${1:?usage: fetch.sh <url> <sha256> [outdir]}
SHA=${2:?missing sha256}
OUT=${3:-sixiang/rom/out}
WORK=$(mktemp -d)

say() { echo "[rom] $*"; }

say "url: $URL"
mkdir -p "$OUT"
ZIP=$WORK/rom.zip

if [ -f "$OUT/.download.zip" ]; then
    say "reusing $OUT/.download.zip"
    ZIP=$OUT/.download.zip
else
    say "downloading"
    curl -fL --retry 3 -o "$ZIP" "$URL" || { say "download failed"; exit 1; }
    cp "$ZIP" "$OUT/.download.zip"
fi

say "size: $(wc -c < "$ZIP") B"
GOT=$(sha256sum "$ZIP" | cut -d' ' -f1)
if [ "$GOT" != "$SHA" ]; then
    say "sha256 mismatch"
    say "  expected $SHA"
    say "  got      $GOT"
    exit 1
fi
say "sha256 ok"

say "unpacking"
unzip -q "$ZIP" -d "$WORK/x" || { say "unzip failed"; exit 1; }
say "contents:"
ls -l "$WORK/x" | head -20

IMG=$(find "$WORK/x" -maxdepth 2 -name 'system*.img' | head -1)
if [ -z "$IMG" ]; then
    say "no system image inside the zip"
    exit 1
fi
say "system image: $IMG ($(wc -c < "$IMG") B)"

MNT=$WORK/mnt
mkdir -p "$MNT"
if ! sudo mount -o ro,loop "$IMG" "$MNT" 2>/dev/null; then
    say "cannot mount the image (sparse ext4 needs a loop device; CI needs sudo)"
    exit 1
fi
trap 'sudo umount "$MNT" 2>/dev/null || true' EXIT

# The list matters: it is exactly what ROADMAP-R6-R9.md §1 asks for.
FILES="
bin/init
bin/app_process64
bin/linker64
bin/servicemanager
bin/surfaceflinger
bin/bootanim
bin/installd
etc/init.rc
etc/ld.config.txt
framework/framework.jar
framework/services.jar
framework/framework-res.apk
framework/ext.jar
"

missing=0
for f in $FILES; do
    if [ -e "$MNT/system/$f" ]; then
        mkdir -p "$OUT/system/$(dirname "$f")"
        cp -a "$MNT/system/$f" "$OUT/system/$f" 2>/dev/null || \
            sudo cp -a "$MNT/system/$f" "$OUT/system/$f"
        say "  + system/$f"
    else
        say "  - system/$f (missing in this image)"
        missing=$((missing + 1))
    fi
done

# whole library directories: the closure is easier to copy than to compute here
for d in lib64 framework/oat; do
    if [ -d "$MNT/system/$d" ]; then
        mkdir -p "$OUT/system/$d"
        sudo cp -a "$MNT/system/$d/." "$OUT/system/$d/" 2>/dev/null || true
        say "  + system/$d/ ($(du -sh "$OUT/system/$d" 2>/dev/null | cut -f1))"
    fi
done

say "staged into $OUT: $(du -sh "$OUT" 2>/dev/null | cut -f1), missing=$missing"
say "manifest:"
find "$OUT/system" -type f | sed 's|^|  |' | head -40
echo "$URL $SHA" > "$OUT/PINNED.txt"
say "DONE"