#!/bin/bash
# Compare program stdout against tests/*-in.ss / *-out.ss pairs after stripping whitespace.
# Fixtures are grouped by module under tests/{ast,validity,cesk}.
set -u
cd "$(dirname "$0")" || exit 1
bin=../bin/L2

pass=0
fail=0
for input in ast/*-in.ss validity/*-in.ss cesk/*-in.ss; do
  expected="${input%-in.ss}-out.ss"
  want=$(tr -d ' \t\r\n' < "$expected")
  got=$("$bin" < "$input" 2>/dev/null | tr -d ' \t\r\n')
  if [ "$got" = "$want" ]; then
    pass=$((pass + 1))
  else
    fail=$((fail + 1))
    echo "DIFF: $input  expected [$want]  got [$got]"
  fi
done
echo "pass $pass, fail $fail"
[ "$fail" -eq 0 ]
