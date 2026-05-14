# CSV reader

A command-line tool that reads a CSV file containing integer values and arithmetic formulas, evaluates all expressions respecting cell dependencies, and prints the resulting table to standard output.

## Features

- Сolumn names (latin letters) and non-sequential row IDs (positive integers)
- Evaluates formulas in the format `=ARG1 OP ARG2` (e.g., `=A1+Cell30`)
- Supports references to any cell, chain dependencies, and cross-row lookups
- Detects circular references, division by zero, integer overflow, and syntax errors
- Outputs `ERR` for unresolvable cells while preserving valid results

## Quick Start

```bash
git clone https://github.com/DaryaNechaeva/CSV-reader.git
cd CSV-reader
make
```

The executable `csvreader` will be created in the project root. To evaluate a CSV file:

```bash
./csvreader <file.csv>
```

## Building

The project uses a Makefile for compilation.

```bash
# Standard build
make

# Build with AddressSanitizer and UndefinedBehaviorSanitizer
make san

# Clean build artifacts
make clean
```

## Usage

```bash
./csvreader <file.csv>
```

The evaluated table is printed to stdout. Diagnostic messages and errors are printed to stderr. The program returns `0` on success and `1` if any error occurred during parsing or evaluation.

## Testing

The project includes both unit tests and integration tests.

```bash
# Run all tests (unit + integration)
make test

# Run tests with sanitizers enabled
make test-san
```

Unit tests (`tests/test.c`) verify internal logic for the hash map, parser, and evaluator. Integration tests compare program output against expected results for various CSV inputs located in the `tests/files` directory.

## Error Handling

The program distinguishes between structural errors and evaluation errors:

**Structural/Parsing Errors** (the program terminates immediately, prints a diagnostic to stderr, and returns `1` with no table output):

- Invalid column name (not purely alphabetic)
- Invalid row number (not a positive integer)
- Duplicate column names or row ids
- Wrong number of fields in a data row
- File open or read errors
- Memory allocation failures

**Evaluation Errors** (the affected cell is marked as `ERR`, the program continues evaluating independent cells and outputs a partial table, exit code is `1`):

- Invalid formula syntax
- Invalid integer value in a cell
- Reference to a non-existent cell
- Circular references between cells
- Division by zero
- Integer overflow in arithmetic operations

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
