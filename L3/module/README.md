# Syntax and Semantics of Module

Modules extend Classy with one exported class per module and ordered imports. Imports
shadow earlier ones, the local class shadows all imports, and the system body resolves
against the system imports. Validity requires closed classes and imports of earlier modules.

## Definition

```
System ::= ( Module* Import* Declaration* Statement* Expression )
Module ::= ( module ModuleName Import* Class )
Import ::= ( import ModuleName )
```

`Class` is Classy's class definition. `Module*` and `Import*` are two ordered sections, not
interleaved, and the whole system is one S-expression.

## Build

```sh
cmake -S . -B build && cmake --build build -j
```

## Test

Run the unit test binaries under `build/module/` and the black-box cases:

```sh
./build/module/test_linker
./module/tests/run_tests.sh
```

## Run

```sh
./apps/bin/Module < module/tests/0-in.ss
```

Output: `1`. Normal termination prints a value or `object`; errors print a verdict such as
`duplicate module name` or `runtime error`, with details on stderr.
