#!/bin/sh
# Start the 8.1 userspace binder driver in its own (bionic) process.
#
# Starting it inside system_server makes ART abort with
#   "Failed to reach single-threaded state"
# because the driver spawns threads that proot cannot suspend.  Running it in a
# throw-away bionic process (toybox sleep) keeps system_server a pure client.
set -e
DIR=${VB17_DIR:-/tmp/vbinder}
export VB17_DIR="$DIR"
export VB17_START_DRIVER=1
rm -f /tmp/vbdrv.log
LD_PRELOAD=libvb17p.so nohup /system/bin/toybox sleep 100000 > /tmp/vbdrv.log 2>&1 &
sleep 2
grep -q 'VB17 driver r=0' /tmp/vbdrv.log && echo 'vbinder driver up' || echo 'vbinder driver failed'
