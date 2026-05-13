# CSV Formula Evaluator

A command-line tool that reads a CSV file with arithmetic formulas, evaluates all cell expressions, and prints the resulting table to stdout.

## Problem Statement

The program accepts a CSV file where cells may contain either integer values or formulas of the form:

```
=ARG1 OP ARG2
```

where `ARG1` and `ARG2` are either integer literals or cell references in the format `ColumnNameRowNumber` (e.g. `A1`, `Cell30`), and `OP` is one of `+`, `-`, `*`, `/`.

Column names consist of Latin letters only. Row numbers are positive integers and do not have to be in ascending order.

### Example input

```
,A,B,Cell
1,1,0,1
2,2,=A1+Cell30,0
30,0,=B1+A1,5
```

### Example output

```
,A,B,Cell
1,1,0,1
2,2,6,0
30,0,1,5
```

## Building

```bash
make
```

This produces the `csvreader` executable in the project root.

To clean build artifacts:

```bash
make clean
```

## Usage

```bash
./csvreader <file.csv>
```

The evaluated table is printed to stdout. Error messages are printed to stderr. If a cell cannot be evaluated, it is printed as `ERR` and the rest of the table is still output.

## Error Handling

The program detects and reports the following error conditions:

- Invalid column name (not purely alphabetic)
- Invalid row number (not a positive integer)
- Duplicate column names or row ids
- Wrong number of fields in a data row
- Invalid integer value in a cell
- Invalid formula syntax
- Reference to a non-existent cell
- Circular references between cells
- Division by zero
- Integer overflow in arithmetic operations

Errors during parsing (invalid structure) cause the program to exit immediately with a non-zero exit code and no table output. Errors in individual cells (bad formula, division by zero, etc.) result in those cells being printed as `ERR` while the rest of the table is evaluated normally; the exit code is non-zero.

## Running Tests

```bash
make test
```

Tests are located in `tests/`. Each test consists of an input file in `tests/files/cases/` and the expected stdout in `tests/files/expected/`. The test script compares program output against the expected file and reports PASS/FAIL for each case.

To run the test script directly:

```bash
cd tests && bash run_tests.sh ../csvreader
```

## Implementation Notes

**Parser** reads the CSV header to extract column names, then reads data rows one by one. Column names and row ids are validated on load. Duplicate column names and duplicate row ids are detected and reported as errors.

**Evaluator** uses recursive descent with memoization via cell state (`SOURCE` → `COMPUTING` → `COMPUTED` / `ERROR`). Setting a cell to `COMPUTING` before recursing into its dependencies allows circular references to be detected without additional bookkeeping.

**Hash map** uses open addressing with linear probing and djb2 hashing. It rehashes at 75% load factor, doubling capacity each time. Keys are owned copies (heap-allocated strings); `SIZE_MAX` is used as a sentinel for "not found".

**Overflow** is checked before every arithmetic operation using portable comparisons against `INT64_MAX` and `INT64_MIN`. Division by zero and `INT64_MIN / -1` are also caught explicitly.
