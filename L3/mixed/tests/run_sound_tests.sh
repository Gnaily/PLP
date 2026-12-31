#!/bin/bash
# Run MixedSound (proxy semantics) black-box pairs sound-*-in.ss.
# Usage: tests/run_sound_tests.sh [path-to-MixedSound]
set -u
DIR=$(dirname "$0")
BINARY=${1:-"$DIR/../../apps/bin/MixedSound"}

pass=0
fail=0
for f in "$DIR"/sound-*-in.ss; do
    i=$(basename "$f" -in.ss)
    want=$(tr -d '[:space:]' < "$DIR/$i-out.ss")
    got=$("$BINARY" < "$f" 2>/dev/null | tr -d '[:space:]')
    if [ "$got" = "$want" ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        echo "不符: $i 期望 [$want] 实际 [$got]"
    fi
done
echo "通过 $pass，不符 $fail"
[ "$fail" -eq 0 ]
