#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT

mapfile -d '' test_files < <(
    find "$root_dir/tests" -type f -name '*.c' -print0 | sort -z
)

if ((${#test_files[@]} == 0)); then
    echo "No C test files found under tests/." >&2
    exit 1
fi

mapfile -t source_files < <(
    find "$root_dir/src" -type f -name '*.c' -print | sort
)

compiler="${CC:-clang}"

for index in "${!test_files[@]}"; do
    test_file="${test_files[$index]}"
    executable="$build_dir/test-$((index + 1))"
    test_name="${test_file#"$root_dir"/}"

    printf 'Building %s\n' "$test_name"
    "$compiler" -std=c11 -O3 -Wall -Wextra -Wpedantic -UNDEBUG -pthread \
        -I"$root_dir/include" \
        "$test_file" "${source_files[@]}" -lm -o "$executable"

    printf 'Running %s\n' "$test_name"
    "$executable"
done
