#!/usr/bin/env bash
# SiXiang emulator smoke test.
#
# Runs on the GitHub runner with an Android x86_64 emulator already booted by
# reactivecircus/android-emulator-runner. Everything below is adb; nothing here
# touches the user's phone. Its job is to answer one question with evidence:
#
#   does SiXiang install, start, and actually run a guest binary, with the
#   output visible on screen?
#
# It builds its own x86_64 guest rootfs out of the emulator's own /system, so
# the bundle is genuinely "Android running under Android", just like the arm64
# bundle the phone uses.
#
# Outputs (committed by the workflow):
#   sixiang/app/dist/ui.png       screenshot of the running app
#   sixiang/app/dist/ui.txt       text scraped from the UI hierarchy
#   sixiang/app/dist/ui-log.txt   every command and its result
set -uo pipefail

OUT=sixiang/app/dist
LOG=$OUT/ui-log.txt
APP=io.sixiang
ACT=$APP/.MainActivity

mkdir -p "$OUT"
: > "$LOG"
log() { echo "$*" | tee -a "$LOG"; }
run() { log "\$ $*"; "$@" >>"$LOG" 2>&1; return $?; }

log "== device =="
adb wait-for-device
log "release : $(adb shell getprop ro.build.version.release | tr -d '\r')"
log "sdk     : $(adb shell getprop ro.build.version.sdk | tr -d '\r')"
log "abi     : $(adb shell getprop ro.product.cpu.abi | tr -d '\r')"
log "kernel  : $(adb shell uname -r | tr -d '\r')"

# ---------------------------------------------------------------- guest bundle
STAGE=$(mktemp -d)
mkdir -p "$STAGE/system/bin" "$STAGE/system/lib64"

log ""
log "== pull an x86_64 guest out of this emulator =="
log "\$ ls -l /system/bin/toybox*"
adb shell 'ls -l /system/bin/toybox* 2>&1' | tee -a "$LOG"

# `adb pull` refuses some /system paths ("failed to stat remote object:
# Permission denied") even though the shell can read them, so fall back to
# `cat` through the shell. A zero-length result is treated as a failure.
pull_file() {  # remote local
    rm -f "$2"
    if adb pull "$1" "$2" >/dev/null 2>&1 && [ -s "$2" ]; then
        log "  pulled $1 ($(wc -c < "$2") bytes)"
        return 0
    fi
    if adb exec-out "cat '$1'" > "$2" 2>/dev/null && [ -s "$2" ]; then
        log "  catted $1 ($(wc -c < "$2") bytes)"
        return 0
    fi
    log "  !! cannot read $1"
    rm -f "$2"
    return 1
}

# Any 64-bit Android binary will do; toybox is just the most convenient one.
for f in /system/bin/toybox /system/bin/toybox64 /system/bin/mksh /system/bin/sh; do
    if pull_file "$f" "$STAGE/system/bin/toybox"; then
        log "  guest program: $f"
        break
    fi
done
[ -s "$STAGE/system/bin/toybox" ] || { log "!! no guest program"; exit 1; }
# Android's toybox has no `sh` applet; sx sh executes this real mksh binary.
pull_file /system/bin/sh "$STAGE/system/bin/sh" || exit 1

pull_file /system/bin/linker64 "$STAGE/system/bin/linker64" || exit 1
# The exact library closure bionic needs for toybox, taken from the same
# release as the binaries above. Missing optional ones are not fatal.
for f in ld-android.so libc.so libm.so libdl.so liblog.so libz.so libc++.so \
         libcrypto.so libssl.so libselinux.so libpackagelistparser.so \
         libpcre2.so libbase.so libutils.so libcutils.so libbinder.so \
         libui.so libhardware.so libsync.so libprocessgroup.so libnetd_client.so; do
    adb pull "/system/lib64/$f" "$STAGE/system/lib64/$f" >>"$LOG" 2>&1 || true
done
cp sixiang/loader/out/mini_loader_x86_64 "$STAGE/mini_loader" || {
    log "!! no x86_64 loader"; exit 1; }
chmod 0755 "$STAGE/mini_loader"

log ""
log "guest files:"
ls -l "$STAGE/system/bin" "$STAGE/system/lib64" >>"$LOG" 2>&1

GUEST=/tmp/guest-x86_64.zip
rm -f "$GUEST"
( cd "$STAGE" && zip -qr "$GUEST" system mini_loader ) || exit 1
log "bundle: $(ls -l "$GUEST" | awk '{print $5}') bytes"

# --------------------------------------------------------------------- preflight
# Same loader, same bundle, but run as `shell` from /data/local/tmp. If this
# fails too, the problem is the loader or the guest; if only the in-app run
# fails, the problem is the app sandbox (seccomp/SELinux).
log ""
log "== pre-flight: loader + guest as shell, outside the app =="
adb push sixiang/loader/out/mini_loader_x86_64 /data/local/tmp/mini_loader >>"$LOG" 2>&1 || true
adb shell 'rm -rf /data/local/tmp/g; mkdir -p /data/local/tmp/g' >>"$LOG" 2>&1 || true
adb push "$GUEST" /data/local/tmp/guest.zip >>"$LOG" 2>&1 || true
adb shell 'cd /data/local/tmp/g && unzip -o /data/local/tmp/guest.zip >/dev/null 2>&1; chmod 755 /data/local/tmp/mini_loader; ls -l system/bin system/lib64 | head -20' >>"$LOG" 2>&1 || true
adb shell 'cd /data/local/tmp/g && LD_LIBRARY_PATH=system/lib64 /data/local/tmp/mini_loader --interp system/bin/linker64 system/bin/toybox uname -a; echo "PREFLIGHT_EXIT=$?"' 2>&1 | tee -a "$LOG"

# ------------------------------------------------------------------------ apk
log ""
log "== build an APK that can install here (arm64 + x86_64) =="
SIXIANG_ABIS=all SIXIANG_GUEST_ZIP="$GUEST" \
    SIXIANG_SX=sixiang/guest/dist/sx-x86_64 \
    bash sixiang/app/build.sh "$ANDROID_SDK" \
    sixiang/keys/sixiang.jks sixiang2026 sixiang >>"$LOG" 2>&1 || {
        log "!! build failed (tail)"; tail -20 "$LOG"; exit 1; }
APK=$OUT/SiXiang.apk
test -f "$APK" || { log "!! no apk"; exit 1; }
log "apk: $(ls -l "$APK" | awk '{print $5}') bytes"

# -------------------------------------------------------------------- install
log ""
log "== install =="
adb uninstall $APP >/dev/null 2>&1 || true
adb install -r "$APK" 2>&1 | tee -a "$LOG" | tail -2
if ! adb shell pm path $APP >/dev/null 2>&1; then
    log "!! install failed"
    exit 1
fi
log "installed: $(adb shell pm path $APP | tr -d '\r')"

# --------------------------------------------------------------------- start
log ""
log "== start the activity (this is the whole point) =="
adb shell am start -W -n "$ACT" 2>&1 | tee -a "$LOG"
sleep 12

# Taps are expressed in *guest* pixels. The app logs the view transform
# ("view: s=2.902 l=76 t=201"), so the test does not have to guess where the
# letterboxed 320x568 surface sits on this particular device -- which is how an
# earlier run tapped toybox tiles instead of the window apps on row 0.
log ""
log "== tap into the guest screen (guest coordinates) =="
# The API 33 emulator sometimes shows a launcher ANR dialog over the app while
# the container boots; it eats every tap. The launcher is not part of the test.
adb shell am force-stop com.google.android.apps.nexuslauncher 2>/dev/null || true
GEOM=$(adb logcat -d -s SiXiang:V 2>/dev/null | grep -o 'view: s=[0-9.]* l=[0-9]* t=[0-9]*' | tail -1)
S=$(echo "$GEOM" | tr ' ' '\n' | sed -n 's/^s=//p')
L=$(echo "$GEOM" | tr ' ' '\n' | sed -n 's/^l=//p')
T=$(echo "$GEOM" | tr ' ' '\n' | sed -n 's/^t=//p')
log "geometry: ${GEOM:-<none>}"
if [ -n "$S" ] && [ -n "$L" ] && [ -n "$T" ]; then
    tapg() {
        x=$(awk -v s="$S" -v o="$L" -v g="$1" 'BEGIN{printf "%d", o + g*s}')
        y=$(awk -v s="$S" -v o="$T" -v g="$2" 'BEGIN{printf "%d", o + g*s}')
        log "tap guest($1,$2) -> device($x,$y)"
        adb shell input tap "$x" "$y" >>"$LOG" 2>&1
    }
    swipeg() {
        x1=$(awk -v s="$S" -v o="$L" -v g="$1" 'BEGIN{printf "%d", o + g*s}')
        y1=$(awk -v s="$S" -v o="$T" -v g="$2" 'BEGIN{printf "%d", o + g*s}')
        x2=$(awk -v s="$S" -v o="$L" -v g="$3" 'BEGIN{printf "%d", o + g*s}')
        y2=$(awk -v s="$S" -v o="$T" -v g="$4" 'BEGIN{printf "%d", o + g*s}')
        log "swipe guest($1,$2)->($3,$4) device($x1,$y1)->($x2,$y2)"
        adb shell input swipe "$x1" "$y1" "$x2" "$y2" 500 >>"$LOG" 2>&1
    }
    tapg 44 72; sleep 3      # tile 0 -> a window app (its own guest process)
    tapg 100 100; sleep 2    # inside that window -> input reaches that process
    # Re-read the geometry: the shell around the guest surface can change size
    # after the first window (a task chip appears), and a stale transform makes
    # every later tap land somewhere else.
    GEOM=$(adb logcat -d -s SiXiang:V 2>/dev/null | grep -o 'view: s=[0-9.]* l=[0-9]* t=[0-9]*' | tail -1)
    S=$(echo "$GEOM" | tr ' ' '\n' | sed -n 's/^s=//p')
    L=$(echo "$GEOM" | tr ' ' '\n' | sed -n 's/^l=//p')
    T=$(echo "$GEOM" | tr ' ' '\n' | sed -n 's/^t=//p')
    log "geometry before drag: ${GEOM:-<none>}"
    swipeg 30 40 30 150; sleep 2   # drag the window by its title bar
    tapg 216 150; sleep 2    # the window's close box (it moved down)
    tapg 121 72; sleep 3     # tile 1 -> a second window
else
    log "!! no view geometry in logcat; falling back to fixed device taps"
    adb shell input tap 540 900 >>"$LOG" 2>&1; sleep 3
fi

# ------------------------------------------------------------------ evidence
log ""
log "== screenshot =="
adb exec-out screencap -p > "$OUT/ui.png"
log "ui.png: $(ls -l "$OUT/ui.png" | awk '{print $5}') bytes"

log ""
log "== what is actually on screen =="
adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1
adb pull /sdcard/ui.xml /tmp/ui.xml >>"$LOG" 2>&1 || true
if [ -f /tmp/ui.xml ]; then
    # Attributes live in one long line; split them so the text is readable.
    tr '>' '\n' < /tmp/ui.xml | grep -o 'text="[^"]*"' | sed 's/^text="//;s/"$//' \
        | grep -v '^$' > "$OUT/ui.txt"
    log "--- ui.txt ---"
    cat "$OUT/ui.txt" | tee -a "$LOG"
fi

log ""
echo "== guest APK: load and host a real Activity in-process =="
adb shell am start -W -n "$APP/.MainActivity" --es sixiang.apk sample 2>&1 | tee -a "$LOG"
sleep 4
adb exec-out screencap -p > "$OUT/ui-guest.png" 2>/dev/null || true
log "ui-guest.png: $(ls -l "$OUT/ui-guest.png" 2>/dev/null | awk '{print $5}') bytes"
log ""
log "== guest APK crash dump =="
adb logcat -d -b crash -v threadtime 2>/dev/null | tail -60 | tee -a "$LOG"
adb logcat -d -s AndroidRuntime:E ActivityTaskManager:I SiXiang:V 2>/dev/null | tail -80 | tee -a "$LOG"
log "$ adb shell dumpsys activity activities | grep -A3 io.sixiang"
adb shell dumpsys activity activities 2>/dev/null | grep -A3 'io.sixiang' | head -20 | tee -a "$LOG"

log ""
log "== guest APK manager =="
adb shell am start -W -n "$APP/.AppsActivity" 2>&1 | tee -a "$LOG"
sleep 2
adb exec-out screencap -p > "$OUT/ui-apps.png" 2>/dev/null || true
log "ui-apps.png: $(ls -l "$OUT/ui-apps.png" 2>/dev/null | awk '{print $5}') bytes"

log ""
log "== install an APK from a file path =="
unzip -p sixiang/app/dist/SiXiang.apk assets/sample.apk > /tmp/sample-install.apk 2>/dev/null || true
adb push /tmp/sample-install.apk /sdcard/Android/data/io.sixiang/files/install.apk 2>&1 | tee -a "$LOG"
adb shell am start -W -n "$APP/.AppsActivity" \
    --es sixiang.install /sdcard/Android/data/io.sixiang/files/install.apk 2>&1 | tee -a "$LOG"
sleep 2

log ""
log "== second guest Activity via startActivity (fresh process) =="
adb shell am force-stop io.sixiang 2>/dev/null || true
sleep 1
adb shell am start -W -n "$APP/.MainActivity" \
    --es sixiang.apk sample --ez sixiang.second true 2>&1 | tee -a "$LOG"
for i in $(seq 1 40); do
    if adb logcat -d -s SiXiang:V 2>/dev/null | grep -q 'GuestSample SECOND OK'; then
        log "second Activity appeared after $((i * 5 / 10))s"
        break
    fi
    sleep 0.5
done
sleep 2
adb exec-out screencap -p > "$OUT/ui-second.png" 2>/dev/null || true
adb shell uiautomator dump /sdcard/ui-second.xml >/dev/null 2>&1
adb pull /sdcard/ui-second.xml /tmp/ui-second.xml >>"$LOG" 2>&1 || true
if [ -f /tmp/ui-second.xml ]; then
    tr '>' '\n' < /tmp/ui-second.xml | grep -o 'text="[^"]*"' | sed 's/^text="//;s/"$//' \
        | grep -v '^$' > "$OUT/ui-second.txt"
    log "--- ui-second.txt ---"
    cat "$OUT/ui-second.txt" | tee -a "$LOG"
fi
adb shell input keyevent 4
sleep 2
adb shell uiautomator dump /sdcard/ui-back.xml >/dev/null 2>&1
adb pull /sdcard/ui-back.xml /tmp/ui-back.xml >>"$LOG" 2>&1 || true
if [ -f /tmp/ui-back.xml ]; then
    tr '>' '\n' < /tmp/ui-back.xml | grep -o 'text="[^"]*"' | sed 's/^text="//;s/"$//' \
        | grep -v '^$' > "$OUT/ui-back.txt"
    log "--- ui-back.txt ---"
    cat "$OUT/ui-back.txt" | tee -a "$LOG"
fi

log ""
log "== logcat (SiXiang) =="
# Keep the whole log: a tapped 'ls /system/lib64' prints hundreds of lines, and a
# tail of it pushes the app's own verdict lines out of the window (that is how a
# passing run got reported as failing). Grep the full file in the verdict.
# The verdicts below read this dump, so wait until the guest has actually
# produced its first frame and the panel data. Without this the run could decide
# "no guest frames arrived" and then, a line later, pass "a tap inside a window
# reached its guest process" -- two contradictory answers about the same log.
for i in $(seq 1 40); do
    if adb logcat -d -s SiXiang:V 2>/dev/null | grep -q '已连接 guest 画面' &&
       adb logcat -d -s SiXiang:V 2>/dev/null | grep -q '系统: '; then
        log "waited $((i * 5 / 10))s for guest frames + panel data"
        break
    fi
    sleep 0.5
done
adb logcat -d -s SiXiang:V > "$OUT/logcat.txt" 2>/dev/null || true
grep -E '\[[1-5]|pump|PASS|FAIL|已连接|图标|^== ' "$OUT/logcat.txt" | tail -50 | tee -a "$LOG"

log ""
log "== why did the child die? =="
log "\$ dmesg | grep -iE 'seccomp|avc|denied|sig'"
adb shell 'dmesg 2>/dev/null | grep -iE "seccomp|avc: |denied|sig" | tail -40' 2>&1 | tee -a "$LOG"
log "\$ logcat -d -b all | grep -iE 'avc:|seccomp'"
adb logcat -d -b all 2>/dev/null | grep -iE 'avc:|seccomp|SIGSYS' | tail -40 | tee -a "$LOG"

log ""
log "== verdict =="
# Two things must hold: the guest painter feeds frames into the app's screen
# view, and a guest binary runs. "已连接 guest 画面" is printed only after a
# frame actually arrived through the mapping.
ok=0
if grep -q '已连接 guest 画面' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: guest frames reached the screen view"
    ok=$((ok + 1))
else
    log "FAIL: no guest frames arrived"
fi
if grep -q 'guest 程序已在本 app 内运行' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: the guest ran inside the app"
    ok=$((ok + 1))
else
    log "FAIL: no successful guest run (see logcat above)"
fi
# Input path: a tap must reach the guest and launch the tile's applet.
if grep -q '图标' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: a tap landed on a tile and launched its guest applet"
    ok=$((ok + 1))
elif grep -q 'tap (' "$LOG" 2>/dev/null; then
    log "PARTIAL: touch reached the guest but no tile was hit"
else
    log "FAIL: the tap never reached the guest"
fi
# Init path: the guest boots a service table (our init -> wms).
if grep -q 'init: boot complete' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: the guest init booted its service table"
    ok=$((ok + 1))
else
    log "FAIL: no guest init boot"
fi
# System panel path: the app asks the container about itself at boot, so the
# guest's service table and property list must come back.
if grep -q '系统: ' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: the container reported its service table and properties"
    ok=$((ok + 1))
else
    log "FAIL: the system panel never got data"
fi
# Shell path: the second supervised service is a real `toybox sh`, and the app
# reached it over the abstract socket "<wm>-sh". A sleeper could not answer.
if grep -q '容器 shell: 已接入' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: the container shell service is live and attached"
    ok=$((ok + 1))
else
    log "FAIL: the container shell never attached"
fi
# Window path: a window app owns its own surface and the server composites it.
if grep -q 'wms: window' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: the guest window server created a window"
    ok=$((ok + 1))
else
    log "FAIL: no guest window was created"
fi
# Window input path: a tap inside a window must reach that window's process.
if grep -q ' touch ' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: a tap inside a window reached its guest process"
    ok=$((ok + 1))
else
    log "FAIL: no input reached a window process"
fi
# R8: the guest's raw parcel went through the host's binder connection and the
# real servicemanager answered it. A bogus transaction code is the clean probe:
# -74 (UNKNOWN_TRANSACTION) can only come from a node that actually saw it.
if grep -q 'UNKNOWN_TRANSACTION' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: a raw guest parcel reached the real servicemanager (UNKNOWN_TRANSACTION for a bogus code)"
    ok=$((ok + 1))
else
    log "FAIL: the raw binder transport showed no reply from a real node"
fi
grep -o 'binder prepare:.*' "$OUT/logcat.txt" 2>/dev/null | tail -1 | tee -a "$LOG"
if grep -q 'BAD_TYPE' "$OUT/logcat.txt" 2>/dev/null; then
    log "NOTE: real IServiceManager methods still answer BAD_TYPE -- the AIDL envelope is the open item"
fi
# Window manager: dragging a title bar must actually move the window.
if grep -q 'moved to' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: dragging a window's title bar moved it in the guest"
    ok=$((ok + 1))
else
    log "FAIL: the window did not move (no drag)"
fi
# Keyboard path: the app's text must reach the guest's renderer.
if grep -q ': text=' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: typed text reached the guest"
    ok=$((ok + 1))
else
    log "FAIL: typed text never reached the guest"
fi
# Guest APK path: DexClassLoader loads a real APK and its Activity is hosted
# in GuestAppActivity. This is the first non-toybox program in the container.
if grep -q 'guest started: io.sixiang.sample' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: a real APK Activity ran inside the app"
    ok=$((ok + 1))
else
    log "FAIL: the guest APK Activity did not start"
fi
# Manager path: scan finds the preloaded sample APK and its label/package.
if grep -q '应用列表: [1-9]' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: the guest APK manager found an installed app"
    ok=$((ok + 1))
else
    log "FAIL: the guest APK manager saw no apps"
fi
# PackageManager path: the guest sees its own package/label/launch intent.
if grep -q 'GuestSample PM OK' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: the guest PackageManager sees its own package"
    ok=$((ok + 1))
else
    log "FAIL: the guest PackageManager did not see its package"
fi
# Install path: copy an APK from a filesystem path into files/guestapps.
if grep -q '已安装容器应用' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: an APK was installed into the container"
    ok=$((ok + 1))
else
    log "FAIL: APK installation did not complete"
fi
# Multi-activity: the guest's startActivity must replace the content inside
# the same container (a second host GuestAppActivity must not be launched).
if grep -q 'GuestSample SECOND OK' "$OUT/logcat.txt" 2>/dev/null &&
   grep -q 'SECOND ACTIVITY' "$OUT/ui-second.txt" 2>/dev/null &&
   ! grep -q 'GuestAppActivity onCreate' "$OUT/logcat.txt" 2>/dev/null; then
    log "PASS: a second guest Activity started in the same container"
    ok=$((ok + 1))
else
    log "FAIL: the second guest Activity did not start in the container"
fi
# The guest's back stack must return to the first Activity, not close the app.
if grep -q 'GUEST APP OK' "$OUT/ui-back.txt" 2>/dev/null; then
    log "PASS: back returned to the previous guest Activity"
    ok=$((ok + 1))
else
    log "FAIL: back did not return to the previous guest Activity"
fi
# The number below is the number of checks above: every PASS adds one, so a
# single FAIL makes the count disagree and the step go red.
[ "$ok" = "18" ] && exit 0
exit 1