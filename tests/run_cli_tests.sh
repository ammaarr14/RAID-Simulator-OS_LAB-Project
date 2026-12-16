#!/bin/bash
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SIM="$ROOT/raid_sim"
DIR="$ROOT/tests/cli"
pass=0
fail=0

if [ ! -x "$SIM" ]; then
    echo "raid_sim not built, run 'make' first"
    exit 1
fi

for input in "$DIR"/*.in; do
    name="$(basename "$input" .in)"
    work="$(mktemp -d)"                      
    (cd "$work" && "$SIM" < "$input" > actual.txt 2>&1)
    if diff -q "$work/actual.txt" "$DIR/$name.expected" > /dev/null; then
        echo "[PASS] $name"
        pass=$((pass + 1))
    else
        echo "[FAIL] $name"
        diff "$work/actual.txt" "$DIR/$name.expected" | head -10
        fail=$((fail + 1))
    fi
    rm -rf "$work"
done

echo
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
