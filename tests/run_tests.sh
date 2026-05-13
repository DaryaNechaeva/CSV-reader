#!/bin/sh
BINARY=$1
CASES_DIR="files/cases"
EXPECTED_DIR="files/expected"

if [ -z "$BINARY" ]; then
    echo "usage: $0 <binary>" >&2
    exit 1
fi

passed=0
failed=0

for input in "$CASES_DIR"/*.csv; do
    name=$(basename "$input" .csv)
    expected="$EXPECTED_DIR/$name.csv"

    if [ ! -f "$expected" ]; then
        echo "SKIP  $name  (no expected file)"
        continue
    fi

    actual=$("$BINARY" "$input" 2>/dev/null)

    if [ "$actual" = "$(cat "$expected")" ]; then
        echo "PASS  $name"
        passed=$((passed + 1))
    else
        echo "FAIL  $name"
        echo "$actual" > /tmp/csvreader_actual
        diff /tmp/csvreader_actual "$expected" | sed 's/^/    /'
        failed=$((failed + 1))
    fi
done

echo ""
echo "results: $passed passed, $failed failed"
[ "$failed" -eq 0 ]
