# Syntax and Semantics of L2 Program

An interpreter that parses S-expressions into an AST, checks variable scope, and runs programs on a CESK abstract machine. Blocks may introduce local declarations that shadow outer variables.

## Definition

```
Program     ::= ( Declaration* Statement* Expression )
Declaration ::= ( def Variable Expression )
Statement   ::= ( Variable = Expression )
              | ( if0 Expression Block Block )
              | ( while0 Expression Block )
Block       ::= Statement
              | ( block Declaration* Statement+ )
Expression  ::= GoodNumber
              | Variable
              | ( Variable + Variable )
              | ( Variable / Variable )
              | ( Variable == Variable )
```

`def`, `if0`, `while0`, `block`, `=`, `+`, `/`, `==` are keywords. A Variable is any Name that is not a keyword. GoodNumber is a double in `[-1000.0, 1000.0]`.

## Layout

```
include/
  sexpr/      S-expression data and parser
  ast/        AST nodes and AST parser
  validity/   scope/undeclared-variable check
  cesk/       CESK machine and numeric helpers
src/
  sexpr/ ast/ validity/ cesk/   implementations (same split as include/)
  Main.cpp
tests/
  ast/ validity/ cesk/          in/out fixtures grouped by module
  run_tests.sh
  test.cpp
```

## Build

```sh
cmake -S . -B build
cmake --build build -j
```

## Test

```sh
./build/test
./tests/run_tests.sh
```

## Run

```sh
printf '((def a 1.0) (def b 2.0) (def c (a + b)) (c + c))\n' | ./bin/L2
```

Output: `syntax error` for parse failure; quoted undeclared names (one per line) for scope errors; `runtime error` for machine failure; otherwise the numeric result.
