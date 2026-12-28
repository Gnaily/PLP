# Start up — A Simple Sexpr

A Sexpr is one of

- name — a non-empty sequence of at most 20 alphabetic letters
- number (`[+|-]` digits `[ . digits ]`, at most 7 characters)
- sequence of whitespace spaced Sexprs wrapped in `(` and `)`

### A Parser

`Parser` turns the input text into the AST above: `parse` → `parseDatum` → `parseSeq` / `parseAtom`.

### Name Count

`countNames` in `Counter` walks the AST and returns the number of names.

```
$ echo "(a (b 1) c)" | ./bin/Count
3
```

## C++ Features Used

- primitive types: `bool`, `char`, `int`, `double`, `std::size_t`
- compound types: `std::string`, `std::string_view`, `std::vector`
- user-defined types: `class` (inheritance, virtual interface), `enum`, `namespace`
- variables/resources: references, `std::unique_ptr` (RAII), move semantics
- control/traversal: loops, range-for, recursion, `switch`

## Build

Option 1: Make (intermediate files in `build-make/`, executable in `bin/`)

```
make -j
```

Option 2: CMake (intermediate files in `build/`, executable in `bin/`)

```
cmake -S . -B build && cmake --build build -j
```

## Run

```
echo "(a (b 1) c)" | ./bin/Count
```

### Run Tests

Option 1: Make

```
make test
```

Option 2: CMake

```
./build/test_count
./tests/run_fixtures.sh
```

See [../STYLE.md](../STYLE.md) for the coding conventions used in these exercises.
