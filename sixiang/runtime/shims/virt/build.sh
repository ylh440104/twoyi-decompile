#!/bin/sh
# Build the android.system.virtualmachine shim jar (framework-virtualization.jar).
set -e
OUT=${1:-/system/framework/framework-virtualization.jar}
R8_JAR=${R8_JAR:-/storage/emulated/0/twoyi/r8.jar}
DIR=$(cd "$(dirname "$0")" && pwd)
BUILD=${BUILD_DIR:-/tmp/virtstub-build}
rm -rf "$BUILD"
mkdir -p "$BUILD/classes" "$BUILD/dex"
javac -source 8 -target 8 -nowarn -d "$BUILD/classes" $(find "$DIR/src" -name '*.java')
( cd "$BUILD/classes" && jar cf "$BUILD/stub.jar" android/system/virtualmachine )
java -cp "$R8_JAR" com.android.tools.r8.D8 --min-api 30 --output "$BUILD/dex" "$BUILD/stub.jar"
( cd "$BUILD/dex" && jar cf "$OUT" classes.dex )
echo "built $OUT"
