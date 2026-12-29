#!/bin/bash
# Compare Csk stdout against tests/*-out.ss after stripping whitespace.
# Usage: tests/run_fixtures.sh [path-to-Csk]
set -u
CSK=${1:-./bin/Csk}
DIR=$(dirname "$0")

pass=0
fail=0
for f in "$DIR"/*-in.ss; do
    i=$(basename "$f" -in.ss)
    want=$(tr -d '[:space:]' < "$DIR/$i-out.ss")
    got=$("$CSK" < "$f" 2>/dev/null | tr -d '[:space:]')

    if [ "$got" = "$want" ]; then
        pass=$((pass + 1))
        printf 'test %s  expected %-14s got %-14s OK\n' "$i" "$want" "$got"
    else
        fail=$((fail + 1))
        printf 'test %s  expected %-14s got %-14s DIFF\n' "$i" "$want" "$got"
    fi
done
echo "通过 $pass，不符 $fail"
[ "$fail" -eq 0 ]
