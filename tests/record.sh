#!/bin/bash
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
name="$1"
work="$(mktemp -d)"
(cd "$work" && "$ROOT/raid_sim" < "$ROOT/tests/cli/$name.in" > "$ROOT/tests/cli/$name.expected" 2>&1)
rm -rf "$work"
cat "$ROOT/tests/cli/$name.expected"
