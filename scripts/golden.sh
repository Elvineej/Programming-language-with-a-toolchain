#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The golden programs' runner without Rust (spec
# 2026-12-08-elya-the-golden-programs O4): every program in tests/golden/
# run by the given compiler's `run`, from a scratch copy, with no input;
# what it prints must be the `.expect`'s stdout then its diagnostics (the
# bytes after the header line) and its status the header's.
#
#   sh scripts/golden.sh <elya> [arguments for `run`...]
#   e.g. sh scripts/golden.sh ./elya-stage2 --runtime crates/codegen/src --std src/std
#
# Paths in the arguments are taken from the repository's root.
set -u
if [ $# -lt 1 ]; then
    echo "usage: sh scripts/golden.sh <elya> [arguments for run...]" >&2
    exit 2
fi
root=$(cd "$(dirname "$0")/.." && pwd)
elya=$1
shift
case $elya in /*) ;; *) elya="$PWD/$elya" ;; esac
# Arguments naming a file or directory under the root, made absolute.
args=""
for a in "$@"; do
    if [ -e "$root/$a" ]; then a="$root/$a"; fi
    args="$args $a"
done
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
passed=0
failed=0
for program in "$root"/tests/golden/*.elya; do
    name=$(basename "$program")
    # The programs the back ends cannot build yet (tests/golden/NOT_NATIVE).
    if grep -qx "$name" "$root/tests/golden/NOT_NATIVE"; then continue; fi
    expect="${program%.elya}.expect"
    status=$(head -n 1 "$expect" | cut -d ' ' -f 2)
    cp "$program" "$scratch/$name"
    # shellcheck disable=SC2086
    (cd "$scratch" && "$elya" run "$name" $args < /dev/null > "$scratch/said" 2> /dev/null)
    got=$?
    tail -n +2 "$expect" > "$scratch/want"
    if [ "$got" = "$status" ] && cmp -s "$scratch/said" "$scratch/want"; then
        passed=$((passed + 1))
    else
        failed=$((failed + 1))
        echo "golden: $name: status $got (want $status)$(cmp -s "$scratch/said" "$scratch/want" || echo ', output differs')"
    fi
    rm -f "$scratch/$name" "$scratch/said" "$scratch/want"
done
echo "golden: $passed agree, $failed differ"
[ "$failed" -eq 0 ]
