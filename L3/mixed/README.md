# Syntax and Semantics of Mixed

A mixed typed/untyped language with union types. Programs share one syntax: `Mixed` erases
types and runs on the Classy CESK machine, while `MixedSound` compiles types into runtime
proxies via sound linking. Unions are binary and both branches must be Shapes.

## Definition

```
MixedSystem  ::= ( MixedModule* MixedImport* Declaration* Statement* Expression )
MixedModule  ::= ( tmodule ModuleName MixedImport* Class Shape )
               | ( module ModuleName Import* Class )
MixedImport  ::= ( import ModuleName )
               | ( timport ModuleName Shape )
Type         ::= REAL | Shape | ( U Shape Shape )
Shape        ::= ( ( FieldType* ) ( MethodType* ) )
```

`module` imports untyped modules; `tmodule` declares a Shape. Typed code reaches untyped
modules only through `timport`, and one untyped module may not be timported with two Shapes.
Type equality ignores union branch order; `subsumes` holds for equal types or a union
containing the other type. Method returns, call arguments and assignment use subsumption;
field access and calls require a Shape receiver, while an `isa` test splits union-typed
objects by the class Shape.

## Build

```sh
cmake -S . -B build && cmake --build build -j
```

## Test

Run the unit test binaries under `build/mixed/` and both black-box scripts:

```sh
./build/mixed/test_mixed
./mixed/tests/run_tests.sh
./mixed/tests/run_sound_tests.sh
```

## Run

```sh
./apps/bin/Mixed < input.ss         # erasure semantics
./apps/bin/MixedSound < input.ss    # proxy semantics
```

Normal termination prints a number or `object`; errors print a verdict such as `bad import`
or `type error`, with details on stderr.
