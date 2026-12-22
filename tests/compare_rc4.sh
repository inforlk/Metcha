#!/usr/bin/env bash
# Run with the extracted RC4 source directory (containing src/GeminaEngine.hpp).
# Optional CXX selects the same compiler for both versions.
set -euo pipefail
baseline="$(realpath "$1")"
current="$(cd "$(dirname "$0")/.." && pwd)"
test -f "$baseline/src/GeminaEngine.hpp"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for mode in standard unsafe; do
    flags=(-std=c++11 -O3 -pthread)
    if [[ "$mode" == unsafe ]]; then flags+=(-funsafe-math-optimizations); fi
    for v in rc4 rc5; do
        source="$baseline"; if [[ "$v" == rc5 ]]; then source="$current"; fi
        "${CXX:-g++}" "${flags[@]}" -I "$source/src" "$current/tests/compare_rc4.cpp" -o "$tmp/$v"
        "$tmp/$v" "$tmp/$v.tables" "$tmp/$v.audio"
    done
    cmp "$tmp/rc4.tables" "$tmp/rc5.tables"
    cmp "$tmp/rc4.tables.custom" "$tmp/rc5.tables.custom"
    cmp "$tmp/rc4.audio" "$tmp/rc5.audio"
    printf 'PASS: %s: 786 cases, all four outputs, factory + custom tables, byte-for-byte\n' "$mode"
done
