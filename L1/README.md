# Syntax and Semantics of L1 Program

An L1 program is read from stdin as one S-expression, parsed to an AST, and run on a CSK abstract machine. Number literals carry at most one digit after the decimal point.

```
Program    ::= ( Statement* Expression )
Statement  ::= ( Variable = Expression )
             | ( if0 Expression Block Block )
             | ( while0 Expression Block )
Block      ::= Statement
             | ( block Statement+ )
Expression ::= Number
             | Variable
             | ( Variable + Variable )
             | ( Variable / Variable )
             | ( Variable == Variable )
```

- `Variable` is 1 to 10 alphanumeric characters starting with a letter, and is not `if0` or `while0`.
- The sexp layer (`sexp/`) reads generic S-expressions with numbers of at most 7 characters, no exponent notation, digits before `.`, and no leading zeros.
- The AST layer (`ast/`) translates S-expressions into L1 productions and rejects number literals with more than one decimal digit. Parse failures print `parser error`.
- The machine layer (`csk/`) keeps `C` (control), `S` (store), and `K` (pending statements plus the final expression). Equality is `|a - b| < 1e-9`, shared by `if0`, `while0`, and `==`; `==` yields `0.0` when equal and `1.0` otherwise. `if0` and `while0` treat a basically-zero condition as true. Unbound variables and division by a basically-zero number print `run-time error`.

Example:

```
$ printf '((x = 1.0) (y = 2.0) (z = (x + y)) z)\n' | ./bin/Csk
3
```

## Build

```
cmake -S . -B build && cmake --build build -j
```

Intermediate files go to `build/`; executables are written to `bin/`.

## Run

```
printf '((x = 1.0) (y = 2.0) (z = (x + y)) z)\n' | ./bin/Csk
```

## Run Tests

```
./bin/test_csk
./tests/run_fixtures.sh
```
