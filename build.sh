#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
compiler="${CC:-clang}"
output="${1:-"$root_dir/tsp"}"

mapfile -t source_files < <(
    find "$root_dir/src" -type f -name '*.c' -print | sort
)

"$compiler" \
    -std=c11 \
    -O3 \
    -Wall \
    -Wextra \
    -Wpedantic \
    -pthread \
    -I"$root_dir/include" \
    "$root_dir/main.c" \
    "${source_files[@]}" \
    -lm \
    -o "$output"

printf 'Built %s with %s\n' "$output" "$compiler"
