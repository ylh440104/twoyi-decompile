#!/bin/sh
# Run an Android 17 guest binary with the classpaths that init would export.
#
# Prepare once (inside the guest rootfs):
#   exec 3< <rootfs>/dev/__properties__
#   ANDROID_ROOT=/system ANDROID_DATA=/data \
#   ANDROID_ART_ROOT=/apex/com.android.art ANDROID_I18N_ROOT=/apex/com.android.i18n \
#   ANDROID_TZDATA_ROOT=/apex/com.android.tzdata \
#   /system/bin/linker64 /apex/com.android.sdkext/bin/derive_classpath
#
# Then: run_a17.sh /system/bin/app_process64 -Xzygote /system/bin --zygote
CP=${CLASSPATH_FILE:-/data/system/environ/classpath}
if [ -f "$CP" ]; then
    while read -r line; do
        case "$line" in
            export\ *)
                rest=${line#export }
                var=${rest%% *}
                val=${rest#* }
                export "$var=$val"
                ;;
        esac
    done < "$CP"
fi
export ANDROID_ROOT=/system ANDROID_DATA=/data
[ -n "$ANDROID_ART_ROOT" ] || export ANDROID_ART_ROOT=/apex/com.android.art
[ -n "$ANDROID_I18N_ROOT" ] || export ANDROID_I18N_ROOT=/apex/com.android.i18n
[ -n "$ANDROID_TZDATA_ROOT" ] || export ANDROID_TZDATA_ROOT=/apex/com.android.tzdata
# The property area is reached through libc's patched PROP_AREA_DIR
# (/tmp/a17/propsarea), not through fd 3.
export VB17_START_DRIVER=1
export VB17_DIR=/tmp/vbinder
exec ${ZSOCKEXEC:-/tmp/zsockexec} "$@"
