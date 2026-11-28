#!/usr/bin/env bash
# symdiff.sh -- is the staged guest closure complete?
#
#   ./symdiff.sh <staged-root>
#
# <staged-root> is a directory holding system/bin/init and system/lib64/*.so
# (that is what rom/init-probe.sh builds, and what bionic-api37.zip + the
# device libs add up to).
#
# It prints every symbol `init` imports that *no* library in the staged set
# defines, and exits 0 only when that list is empty. This replaces the old
# one-symbol-per-run loop: a single number tells you whether the closure is
# whole, and the list tells you exactly what to add.
set -uo pipefail

ROOT=${1:?usage: symdiff.sh <staged-root>}
BIN=$ROOT/system/bin
LIB=$ROOT/system/lib64
OUT=${OUT:-$ROOT/symdiff}

[ -f "$BIN/init" ] || { echo "no $BIN/init" >&2; exit 2; }

# Undefined symbols of init. readelf's column 7 is the section index; "UND"
# means the symbol comes from elsewhere. Version suffixes (@@LIBC) are not part
# of the name the linker looks up.
readelf -sW --dyn-syms "$BIN/init" \
    | awk '$7 == "UND" && $8 != "" { print $8 }' \
    | sed 's/@.*//' | sort -u > "$OUT.undef"

# Everything the closure already defines.
: > "$OUT.def"
for f in "$LIB"/*.so* "$BIN"/*; do
    [ -f "$f" ] || continue
    nm -D --defined-only "$f" 2>/dev/null | awk 'NF > 1 { print $NF }' | sed 's/@.*//'
done | sort -u > "$OUT.def"

comm -23 "$OUT.undef" "$OUT.def" > "$OUT.missing"

printf 'staged=%s undef=%s defined=%s missing=%s\n' \
    "$ROOT" "$(wc -l < "$OUT.undef")" "$(wc -l < "$OUT.def")" \
    "$(wc -l < "$OUT.missing")"

if [ -s "$OUT.missing" ]; then
    echo '--- missing ---'
    cat "$OUT.missing"
    exit 1
fi
echo 'closure complete: every symbol init imports is defined'
