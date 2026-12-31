#!/bin/bash
# Run Mixed (erased semantics) black-box pairs, excluding sound-* pairs.
# Usage: tests/run_tests.sh [path-to-Mixed]
set -u
DIR=$(dirname "$0")
BINARY=${1:-"$DIR/../../apps/bin/Mixed"}

pass=0
fail=0
for f in "$DIR"/*-in.ss; do
    i=$(basename "$f" -in.ss)
    case "$i" in
        sound-*) continue ;;
    esac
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
