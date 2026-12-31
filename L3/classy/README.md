# Syntax and Semantics of Classy

Classy is a small object-oriented language with fixed fields and methods, public members,
`new`, field access/mutation, method calls and `isa`, without inheritance. Object
operations take Variables (except `new` and call arguments); `this` is an implicit variable
in method scope, and `if0`/`while0` treat basically-zero values as true.

## Definition

```
Program     ::= ( Class* Declaration* Statement* Expression )
Class       ::= ( class ClassName ( FieldName* ) Method* )
Method      ::= ( method MethodName ( Parameter* )
                          Declaration* Statement* Expression )
Declaration ::= ( def Variable Expression )
Statement   ::= ( Variable = Expression )
              | ( if0 Expression Block Block )
              | ( while0 Expression Block )
              | ( Variable --> FieldName = Expression )
Block       ::= Statement
              | ( block Declaration* Statement+ )
Expression  ::= GoodNumber | Variable
              | ( Variable + Variable ) | ( Variable / Variable ) | ( Variable == Variable )
              | ( new ClassName ( Variable* ) )
              | ( Variable --> FieldName )
              | ( Variable --> MethodName ( Variable* ) )
              | ( Variable isa ClassName )
```

GoodNumber is a double in `[-1000.0, 1000.0]`. Declarations must precede statements, and
blocks have no trailing expression. Validity checks require class names to be unique and
each class's fields, methods and parameters to be pairwise distinct, and every class name
and variable reference to resolve; field/method existence and arity fail at runtime.

## Build

```sh
cmake -S . -B build && cmake --build build -j
```

## Test

```sh
./build/classy/test_classy
./classy/tests/run_tests.sh
```

## Run

```sh
./apps/bin/Classy < classy/tests/0-in.ss
```

Output: `1`. Normal termination prints a number or `object`; errors print a verdict such
as `syntax error` or `runtime error`, with details on stderr.
