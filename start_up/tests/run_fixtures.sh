#!/bin/bash
# Validate Count with fixture cases from Gnaily/PLP.
# Usage: tests/run_fixtures.sh [path-to-Count]
set -u
COUNT=${1:-./bin/Count}
DIR=$(dirname "$0")

pass=0
fail=0
for f in "$DIR"/*-in.ss; do
    i=$(basename "$f" -in.ss)
    want=$(tr -d '[:space:]' < "$DIR/$i-out.ss")
    got=$("$COUNT" < "$f" 2>&1 | tr -d '[:space:]')

    if [ "$got" = "$want" ]; then
        pass=$((pass + 1))
        printf 'test %s  expected %-2s got %-2s OK\n' "$i" "$want" "$got"
    else
        fail=$((fail + 1))
        printf 'test %s  expected %-2s got %-2s DIFF\n' "$i" "$want" "$got"
    fi
done
echo "passed $pass, diff $fail"
