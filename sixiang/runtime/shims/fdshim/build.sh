#!/bin/sh
# Build the /proc/<pid>/fd filter + FileDescriptorTable::Create wrapper.
set -e
DIR=$(cd "$(dirname "$0")" && pwd)
OUT=${1:-/system/lib64/libfdshim.so}
gcc -shared -fPIC -nostdlib -fno-stack-protector \
    -Wl,--version-script="$DIR/fdshim.map" \
    -o "$OUT" "$DIR/fdshim.c" "$DIR/fdcreate.S"
echo "built $OUT"
