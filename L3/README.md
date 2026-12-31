# Syntax and Semantics of L3 Program

An interpreter for a mixed typed/untyped language with classes, modules, and union types.
It supports type checking, if-splitting on `isa` tests, type erasure, and sound linking
that turns types into runtime proxies. Two execution modes share the same syntax:
`Mixed` drops types and runs on the Classy CESK machine, while `MixedSound` preserves
typed/untyped boundaries with runtime checks.

## Build

```sh
cmake -S . -B build && cmake --build build -j
```

Executables are written to `apps/bin/`; test binaries go to `build/<layer>/`.

## Test

Each layer has `tests/run_tests.sh` for in/out cases; `mixed/tests/run_sound_tests.sh`
covers proxy semantics. Test binaries under `build/<layer>/test_*` return nonzero on
failure. For example:

```sh
./build/mixed/test_mixed
./mixed/tests/run_tests.sh
```

## Run

The binaries are `./apps/bin/{Classy,Module,Types,Mixed,MixedSound}` and read one program
from stdin. For example:

```sh
./apps/bin/Mixed < mixed/tests/1-in.ss    # 100
```
