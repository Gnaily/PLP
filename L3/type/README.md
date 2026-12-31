# Syntax and Semantics of Types

A typed layer over Module: each `tmodule` carries a `Shape`, variable declarations are
untyped and inferred by the checker, and erasure removes shapes before linking and execution.

## Definition

```
TypedSystem ::= ( TypedModule* Import* Declaration* Statement* Expression )
TypedModule ::= ( tmodule ModuleName Import* Class Shape )
Type        ::= REAL | Shape
Shape       ::= ( ( FieldType* ) ( MethodType* ) )
FieldType   ::= ( FieldName Type )
MethodType  ::= ( MethodName ( Type* ) Type )
```

Shape validity requires distinct field and method names. Type checking binds `this` to the
class `Shape`, checks method returns, calls and assignments, and requires each class to
match its `Shape` in field order. `eraseTypes` drops shapes and rewrites `tmodule` to
`module`.

## Build

```sh
cmake -S . -B build && cmake --build build -j
```

## Test

```sh
./type/tests/run_tests.sh
```

## Run

```sh
./apps/bin/Types < type/tests/0-in.ss
```

Output: `2`. Normal termination prints a value or `object`; errors print a verdict such as
`type error` or `runtime error`.
