#!/bin/sh
# Bring up the pieces system_server needs but init would normally start.
#
# 1. /system/bin/servicemanager is linked against the APEX bootstrap linker
#    (/system/bin/bootstrap/linker64), which the extracted image lacks.
# 2. the 8.1 userspace binder driver runs in its own bionic process so that
#    system_server stays a pure client (see start_vbinder.sh).
# 3. servicemanager then becomes the binder context manager on that driver.
set -e

mkdir -p /system/bin/bootstrap
[ -e /system/bin/bootstrap/linker64 ] || \
    ln -sfn /system/bin/linker64 /system/bin/bootstrap/linker64

sh "$(dirname "$0")/start_vbinder.sh"

rm -f /tmp/servicemanager.log
LD_PRELOAD=libvb17p.so VB17_DIR=${VB17_DIR:-/tmp/vbinder} \
    nohup /system/bin/servicemanager > /tmp/servicemanager.log 2>&1 &
sleep 2
if grep -q 'BINDER_VERSION' /tmp/servicemanager.log 2>/dev/null; then
    echo 'servicemanager up'
else
    echo 'servicemanager failed (see /tmp/servicemanager.log)'
fi
