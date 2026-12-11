#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The golden programs' runner without Rust (spec
# 2026-12-08-elya-the-golden-programs O4): every program in tests/golden/
# run by the given compiler's `run`, from a scratch copy of its own, with no
# input; what it prints must be the `.expect`'s stdout then its diagnostics
# (the bytes after the header line) and its status the header's. A program
# that runs longer than ELYA_GOLDEN_SECONDS (60) has failed. ELYA_GOLDEN_JOBS
# (4) programs run at once. Every program runs, those the Rust back end
# cannot build (NOT_NATIVE) too; the programs in tests/golden/NOT_SELFHOSTED
# are the ones the back end in Elya still gets wrong: each must still differ.
# Each program's `check` is compared too (spec 2026-12-11-elya-the-driver):
# a rejected program's (status 1, no stdout, an error) must print the same
# diagnostics with status 1; any other must end `ok` with status 0, after
# exactly its diagnostics when its run ends with 0. (So a golden program that
# fails at run time with no stdout and "Error" in its text, or one that ends
# with io.exit(0) after warnings, would need a rule of its own: none does.)
#
#   sh scripts/golden.sh <elya> [arguments for `run`...]
#   e.g. sh scripts/golden.sh ./elya-stage2 --runtime crates/codegen/src --std src/std
#
# Paths in the arguments are taken from the repository's root.
set -u
root=$(cd "$(dirname "$0")/.." && pwd)

# One program: `golden.sh --one <scratch> <elya> <name> [arguments...]`.
if [ "${1:-}" = "--one" ]; then
    scratch=$2 elya=$3 name=$4
    shift 4
    expect="$root/tests/golden/${name%.elya}.expect"
    status=$(head -n 1 "$expect" | cut -d ' ' -f 2)
    work="$scratch/${name%.elya}"
    mkdir "$work"
    cp "$root/tests/golden/$name" "$work/$name"
    limit=""
    for t in timeout gtimeout; do
        if command -v $t > /dev/null 2>&1; then limit="$t ${ELYA_GOLDEN_SECONDS:-60}"; break; fi
    done
    # The shell's own word on a program killed by a signal goes with the
    # program's stderr, not into the report.
    (cd "$work" && $limit "$elya" run "$name" "$@" < /dev/null > "$work/said") 2> /dev/null
    got=$?
    tail -n +2 "$expect" > "$work/want"
    (cd "$work" && $limit "$elya" check "$name" "$@" < /dev/null > "$work/checked") 2> /dev/null
    checked=$?
    out=$(head -n 1 "$expect" | cut -d ' ' -f 4)
    tail -c +$((out + 1)) "$work/want" > "$work/diags"
    if [ "$status" = 1 ] && [ "$out" = 0 ] && grep -q "Error" "$work/diags"; then
        { [ $checked = 1 ] && cmp -s "$work/checked" "$work/want"; } || checkwhy="check: status $checked or diagnostics differ"
    else
        printf 'ok\n' >> "$work/diags"
        if [ $checked != 0 ] || [ "$(tail -n 1 "$work/checked")" != ok ]; then
            checkwhy="check: status $checked (want 0, ending ok)"
        elif [ "$status" = 0 ] && ! cmp -s "$work/checked" "$work/diags"; then
            checkwhy="check: warnings differ"
        fi
    fi
    if [ -n "${checkwhy:-}" ]; then
        echo "golden: $name: $checkwhy"
        rm -rf "$work"
        exit 0
    fi
    known=no
    if grep -qxF "$name" "$root/tests/golden/NOT_SELFHOSTED"; then known=yes; fi
    if [ "$got" = "$status" ] && cmp -s "$work/said" "$work/want"; then
        if [ $known = yes ]; then
            echo "golden: $name: agrees: take it off tests/golden/NOT_SELFHOSTED"
        else
            echo "agree"
        fi
    elif [ $known = yes ]; then
        echo "known"
    else
        why="status $got (want $status)"
        cmp -s "$work/said" "$work/want" || why="$why, output differs"
        echo "golden: $name: $why"
    fi
    rm -rf "$work"
    exit 0
fi

if [ $# -lt 1 ]; then
    echo "usage: sh scripts/golden.sh <elya> [arguments for run...]" >&2
    exit 2
fi
elya=$1
shift
case $elya in /*) ;; *) elya="$PWD/$elya" ;; esac
# Arguments naming a file or directory under the root, made absolute.
args=""
for a in "$@"; do
    if [ -e "$root/$a" ]; then a="$root/$a"; fi
    args="$args $a"
done
if ! command -v timeout > /dev/null 2>&1 && ! command -v gtimeout > /dev/null 2>&1; then
    echo "golden: no timeout or gtimeout here: no program has a time limit" >&2
fi
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
(cd "$root/tests/golden" && ls ./*.elya | sed 's|^\./||') > "$scratch/names"
total=$(wc -l < "$scratch/names" | tr -d ' ')
# shellcheck disable=SC2086
xargs -I {} -P "${ELYA_GOLDEN_JOBS:-4}" sh "$0" --one "$scratch" "$elya" {} $args \
    < "$scratch/names" > "$scratch/report" 2>&1
# Only the workers' own lines count, and every program must have one.
passed=$(grep -cx agree "$scratch/report")
known=$(grep -cx known "$scratch/report")
failed=$(grep -c "^golden: " "$scratch/report")
grep "^golden: " "$scratch/report" | sort
missing=$((total - passed - known - failed))
if [ "$missing" -ne 0 ]; then
    echo "golden: $missing of $total programs gave no answer"
fi
echo "golden: $passed agree, $failed differ, $known listed in NOT_SELFHOSTED"
[ "$failed" -eq 0 ] && [ "$missing" -eq 0 ]
