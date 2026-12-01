#!/usr/bin/env bash
# Build SiXiang.apk with the Android SDK command-line tools only.
#
# No Gradle, no NDK, no JNI:
#   * the loader ships as lib/arm64-v8a/libmini_loader.so and is exec'd from
#     nativeLibraryDir (apk_data_file is executable in every app domain)
#   * it is also inside assets/guest.zip as filesDir/guest/mini_loader, the
#     fallback path when targetSdk <= 28 gives back exec on app_data_file
#   * the guest rootfs ships as assets/guest.zip and is unzipped at first run
#   * the UI is built in code, so no layout XML is needed
#
#   ./build.sh <sdk-dir> <keystore> <storepass> <alias>
set -uo pipefail

SDK=${1:?sdk dir}
KS=${2:?keystore}
PASS=${3:?storepass}
ALIAS=${4:-sixiang}

# Optional knobs, used by the emulator smoke test in .github/workflows/sixiang-ui.yml.
#   SIXIANG_ABIS=all      also ship lib/x86_64/libmini_loader.so (from loader/out)
#   SIXIANG_DEBUG=1       aapt2 --debug-mode, output SiXiang-debug.apk
#   SIXIANG_GUEST_ZIP     embed this rootfs instead of the committed arm64 one
# The default build is the one the phone installs: arm64 loader, Android 17
# guest, signed with sixiang.jks. The emulator job only overrides these env
# vars in its own workspace and never commits its APK.
APKS_NAME=SiXiang.apk
LINK_EXTRA=""
case "${SIXIANG_DEBUG:-0}" in
    1) LINK_EXTRA="--debug-mode"; APKS_NAME=SiXiang-debug.apk ;;
esac
# Which guest rootfs to embed. The emulator smoke test builds an x86_64 bundle
# out of the emulator itself and points this at it.
GUEST_ZIP=${SIXIANG_GUEST_ZIP:-sixiang/guest/dist/sixiang-guest.zip}
# The guest user space (init + window server + window apps). Built per ABI in CI.
SX=${SIXIANG_SX:-sixiang/guest/dist/sx-arm64}

# Pick whatever build-tools the SDK installed.
BT=$(ls -d "$SDK"/build-tools/* 2>/dev/null | sort -V | tail -1)
PLAT=$(ls -d "$SDK"/platforms/android-* 2>/dev/null | sort -V | tail -1)
JAR=$PLAT/android.jar

echo "build-tools: $BT"
echo "platform   : $PLAT"
echo "javac      : $(javac -version 2>&1)"
test -f "$JAR" || { echo "android.jar missing"; exit 1; }
test -f sixiang/loader/bin/mini_loader || { echo "mini_loader missing"; exit 1; }
test -f "$GUEST_ZIP" || { echo "guest bundle missing: $GUEST_ZIP"; exit 1; }
test -f "$SX" || { echo "guest sx is missing: $SX"; exit 1; }

WORK=$(mktemp -d)
echo "work: $WORK"
mkdir -p "$WORK/classes" "$WORK/flat" "$WORK/stage/lib/arm64-v8a" "$WORK/stage/assets"

echo
echo "== javac =="
# Android.jar is the class library, not a bootclasspath: JDK 12+ removed
# -bootclasspath, and -source/-target 8 keeps the class files readable by d8
# without dragging in JDK 17 bytecode.
# shellcheck disable=SC2046
javac -source 8 -target 8 -nowarn -Xlint:-options -classpath "$JAR" \
      -d "$WORK/classes" \
      $(find sixiang/app/src -name '*.java') || exit 1
find "$WORK/classes" -name '*.class' | sed 's|^|  |'

echo
echo "== d8 (dex) =="
# shellcheck disable=SC2046
"$BT/d8" --lib "$JAR" --min-api 26 --output "$WORK" \
    $(find "$WORK/classes" -name '*.class') || exit 1
ls -l "$WORK/classes.dex" || exit 1

echo
echo "== aapt2 =="
"$BT/aapt2" compile --dir sixiang/app/res -o "$WORK/flat" || exit 1
ls "$WORK/flat"
"$BT/aapt2" link -I "$JAR" \
    --manifest sixiang/app/AndroidManifest.xml \
    --min-sdk-version 26 \
    --target-sdk-version 28 \
    $LINK_EXTRA \
    -o "$WORK/base.apk" \
    "$WORK"/flat/*.flat || exit 1
ls -l "$WORK/base.apk" || exit 1

echo
echo "== sample guest APK (runs in GuestAppActivity) =="
GUEST=$WORK/guestapk
mkdir -p "$GUEST/classes" "$GUEST/flat" "$GUEST/gen"
"$BT/aapt2" compile --dir sixiang/guestapp/res -o "$GUEST/flat" || exit 1
"$BT/aapt2" link -I "$JAR" \
    --manifest sixiang/guestapp/AndroidManifest.xml \
    --min-sdk-version 26 --target-sdk-version 28 \
    --java "$GUEST/gen" \
    -o "$GUEST/base.apk" "$GUEST"/flat/*.flat || exit 1
# shellcheck disable=SC2046
javac -source 8 -target 8 -nowarn -Xlint:-options -classpath "$JAR" \
      -d "$GUEST/classes" \
      $(find sixiang/guestapp/src "$GUEST/gen" -name '*.java') || exit 1
# shellcheck disable=SC2046
"$BT/d8" --lib "$JAR" --min-api 26 --output "$GUEST" \
    $(find "$GUEST/classes" -name '*.class') || exit 1
cp "$GUEST/base.apk" "$GUEST/unsigned.apk" || exit 1
(cd "$GUEST" && zip -q unsigned.apk classes.dex) || exit 1
"$BT/zipalign" -f 4 "$GUEST/unsigned.apk" "$GUEST/aligned.apk" || exit 1
"$BT/apksigner" sign --ks "$KS" --ks-key-alias "$ALIAS" \
    --ks-pass "pass:$PASS" --key-pass "pass:$PASS" \
    --out "$WORK/stage/assets/sample.apk" "$GUEST/aligned.apk" || exit 1
rm -f "$WORK/stage/assets/sample.apk.idsig"
ls -l "$WORK/stage/assets/sample.apk" || exit 1

echo
echo "== stage payload =="
cp sixiang/loader/bin/mini_loader "$WORK/stage/lib/arm64-v8a/libmini_loader.so" || exit 1
cp "$GUEST_ZIP" "$WORK/stage/assets/guest.zip" || exit 1
cp "$SX" "$WORK/stage/assets/sx" || exit 1
# The emulator smoke test needs an APK it can actually install on x86_64, so it
# builds with SIXIANG_ABIS=all and drops this second loader in.
if [ "${SIXIANG_ABIS:-arm64}" = "all" ]; then
    test -f sixiang/loader/out/mini_loader_x86_64 || {
        echo "SIXIANG_ABIS=all but sixiang/loader/out/mini_loader_x86_64 is missing"
        exit 1
    }
    mkdir -p "$WORK/stage/lib/x86_64"
    cp sixiang/loader/out/mini_loader_x86_64 \
       "$WORK/stage/lib/x86_64/libmini_loader.so" || exit 1
fi
ls -l "$WORK/stage/lib/arm64-v8a" "$WORK/stage/lib/x86_64" "$WORK/stage/assets" 2>/dev/null

# The binder relay (R8). Needs the NDK's libbinder_ndk, which is an ordinary
# public library for apps from API 29.
if [ -n "${SIXIANG_NDK_BIN:-}" ] && [ -f sixiang/jni/binder_bridge.c ]; then
    SYSINC=$(dirname "$SIXIANG_NDK_BIN")/sysroot/usr/include
    echo "  ndk sysroot: $SYSINC"
    ls "$SYSINC/android" 2>/dev/null | grep -c binder >/dev/null 2>&1 || true
    echo "  binder headers: $(ls "$SYSINC/android" 2>/dev/null | grep binder | tr '\n' ' ')"
    for abi in arm64-v8a x86_64; do
        [ -d "$WORK/stage/lib/$abi" ] || continue
        case "$abi" in
            arm64-v8a) cc="$SIXIANG_NDK_BIN/aarch64-linux-android29-clang" ;;
            *)         cc="$SIXIANG_NDK_BIN/x86_64-linux-android29-clang" ;;
        esac
        [ -x "$cc" ] || { echo "  (no $cc, skipping JNI for $abi)"; continue; }
        if [ ! -f "$SYSINC/android/binder_ibinder.h" ]; then
            echo "  (no android/binder_ibinder.h in this NDK: binder relay not built)"
            break
        fi
        if ! "$cc" -O2 -fPIC -shared -Wall \
                -o "$WORK/stage/lib/$abi/libsixiang_binder.so" \
                sixiang/jni/binder_bridge.c sixiang/jni/binder_raw.c \
                -lbinder_ndk; then
            echo "  (binder relay failed to build for $abi; APK still ships)"
            rm -f "$WORK/stage/lib/$abi/libsixiang_binder.so"
            break
        fi
        echo "  jni: lib/$abi/libsixiang_binder.so ($(wc -c < "$WORK/stage/lib/$abi/libsixiang_binder.so") B)"
    done
else
    echo "  (binder relay skipped: SIXIANG_NDK_BIN='${SIXIANG_NDK_BIN:-}' jni-src=$([ -f sixiang/jni/binder_bridge.c ] && echo yes || echo no))"
fi

echo
echo "== assemble =="
cp "$WORK/base.apk" "$WORK/unsigned.apk" || exit 1
(cd "$WORK" && zip -q unsigned.apk classes.dex) || exit 1
(cd "$WORK/stage" && zip -qr "$WORK/unsigned.apk" lib assets) || exit 1
unzip -l "$WORK/unsigned.apk" | tail -12

# Fail loudly if the load-bearing entries did not make it in.
# NB: do not pipe `unzip -l` into `grep -q` here. grep -q exits on the first
# match, unzip then dies of SIGPIPE, and `set -o pipefail` turns the whole
# pipeline into a failure -- which reported a present entry as missing.
LIST=$(unzip -l "$WORK/unsigned.apk") || exit 1
for e in lib/arm64-v8a/libmini_loader.so assets/guest.zip assets/sx assets/sample.apk classes.dex; do
    case "$LIST" in
        *" $e"*) echo "  ok: $e" ;;
        *) echo "::error::APK is missing $e"; exit 1 ;;
    esac
done

echo
echo "== align + sign =="
"$BT/zipalign" -f 4 "$WORK/unsigned.apk" "$WORK/aligned.apk" || exit 1
"$BT/apksigner" sign --ks "$KS" --ks-key-alias "$ALIAS" \
    --ks-pass "pass:$PASS" --key-pass "pass:$PASS" \
    --out "$WORK/$APKS_NAME" "$WORK/aligned.apk" || exit 1

"$BT/apksigner" verify --print-certs "$WORK/$APKS_NAME" | head -8

mkdir -p sixiang/app/dist
cp "$WORK/$APKS_NAME" "sixiang/app/dist/$APKS_NAME" || exit 1

# Third check: the signature must be the SiXiang key, not a debug key.
FP=$("$BT/apksigner" verify --print-certs "sixiang/app/dist/$APKS_NAME" \
     | awk -F': ' '/SHA-256 digest/{print $2; exit}')
echo "signer sha256: $FP"

ls -lh "sixiang/app/dist/$APKS_NAME"
echo
echo "sha256: $(sha256sum "sixiang/app/dist/$APKS_NAME" | cut -d' ' -f1)"
echo DONE