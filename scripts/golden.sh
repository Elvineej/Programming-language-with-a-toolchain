#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The golden programs' runner without Rust (spec
# 2026-12-08-elya-the-golden-programs O4): every program in tests/golden/
# run by the given compiler's `run`, from a scratch copy of its own, with no
# input; what it prints on stdout must be the `.expect`'s stdout, what it
# prints on stderr its diagnostics (spec 2026-12-12-elya-stderr E5; for a
# run-time failure the expected diagnostics then the failure's own message),
# and its status the header's. A program
# that runs longer than ELYA_GOLDEN_SECONDS (60) has failed. ELYA_GOLDEN_JOBS
# (4) programs run at once. Every program runs, those the Rust back end
# cannot build (NOT_NATIVE) too; the programs in tests/golden/NOT_SELFHOSTED
# are the ones the back end in Elya still gets wrong: each must still differ.
# The programs in tests/golden/elya-only/ use what only the compiler in Elya
# has (Rust's compiler is frozen; spec 2026-12-12-elya-extern-functions X5):
# this runner runs them with the others; Rust's tests read the top level only.
# Each program's `check` is compared too (spec 2026-12-11-elya-the-driver):
# a rejected program's (status 1, no stdout, an error) must print the same
# diagnostics on stderr, nothing on stdout, with status 1; any other must
# print `ok` with status 0, and when its run ends with 0, warnings that end
# its expected diagnostics (which begin with what the program itself writes
# on stderr). (So a golden program that fails at run time with no stdout and
# "Error" in its text, or one that ends with io.exit(0) after warnings,
# would need a rule of its own: none does.)
#
#   sh scripts/golden.sh <elya> [arguments for `run`...]
#   e.g. sh scripts/golden.sh ./elya-stage2 --runtime runtime --std std
#
# `--write` first records an `.expect` for each program that has none, from
# the given compiler, so a new golden program needs no Rust (spec
# 2026-12-12-elya-golden-write): its `run`'s status and stdout; for its
# diagnostics, a rejected program's `check` errors, or its `run`'s stderr,
# less a run-time failure's last line (`elya: ...`) when the run failed.
# An existing `.expect` is never changed. Read what it recorded before
# committing it: the compiler is the one being tested.
#
#   sh scripts/golden.sh --write <elya> [arguments for `run`...]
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
    mkdir -p "$work"
    cp "$root/tests/golden/$name" "$work/"
    base=${name##*/}
    limit=""
    for t in timeout gtimeout; do
        if command -v $t > /dev/null 2>&1; then limit="$t ${ELYA_GOLDEN_SECONDS:-60}"; break; fi
    done
    # The shell's own word on a program killed by a signal goes to the
    # subshell's stderr, not into the report.
    (cd "$work" && $limit "$elya" run "$base" "$@" < /dev/null > "$work/said" 2> "$work/err") 2> /dev/null
    got=$?
    (cd "$work" && $limit "$elya" check "$base" "$@" < /dev/null > "$work/checked" 2> "$work/checkerr") 2> /dev/null
    checked=$?
    out=$(head -n 1 "$expect" | cut -d ' ' -f 4)
    tail -n +2 "$expect" | head -c "$out" > "$work/want"
    tail -n +2 "$expect" | tail -c +$((out + 1)) > "$work/diags"
    rejected=no
    if [ "$status" = 1 ] && [ "$out" = 0 ] && grep -q "Error" "$work/diags"; then rejected=yes; fi
    if [ $rejected = yes ]; then
        { [ $checked = 1 ] && [ ! -s "$work/checked" ] && cmp -s "$work/checkerr" "$work/diags"; } \
            || checkwhy="check: status $checked or diagnostics differ"
    elif [ $checked != 0 ] || [ "$(cat "$work/checked")" != ok ]; then
        checkwhy="check: status $checked (want 0 and ok)"
    elif [ "$status" = 0 ] && ! tail -c "$(($(wc -c < "$work/checkerr")))" "$work/diags" | cmp -s - "$work/checkerr"; then
        checkwhy="check: warnings differ"
    fi
    if [ -n "${checkwhy:-}" ]; then
        echo "golden: $name: $checkwhy"
        rm -rf "$work"
        exit 0
    fi
    # stderr: the diagnostics exactly, or after a run-time failure (status 1,
    # not rejected) the diagnostics then the failure's message.
    errok=no
    if cmp -s "$work/err" "$work/diags"; then
        errok=yes
    elif [ "$status" = 1 ] && [ $rejected = no ] && head -c "$(($(wc -c < "$work/diags")))" "$work/err" | cmp -s - "$work/diags"; then
        errok=yes
    fi
    known=no
    if grep -qxF "$name" "$root/tests/golden/NOT_SELFHOSTED"; then known=yes; fi
    if [ "$got" = "$status" ] && cmp -s "$work/said" "$work/want" && [ $errok = yes ]; then
        if [ $known = yes ]; then
            echo "golden: $name: agrees: take it off tests/golden/NOT_SELFHOSTED"
        else
            echo "agree $name"
        fi
    elif [ $known = yes ]; then
        echo "known $name"
    else
        why="status $got (want $status)"
        cmp -s "$work/said" "$work/want" || why="$why, stdout differs"
        [ $errok = yes ] || why="$why, stderr differs"
        echo "golden: $name: $why"
    fi
    rm -rf "$work"
    exit 0
fi

# Record one program's expectation: `golden.sh --record <scratch> <elya> <name> [arguments...]`.
if [ "${1:-}" = "--record" ]; then
    scratch=$2 elya=$3 name=$4
    shift 4
    expect="$root/tests/golden/${name%.elya}.expect"
    work="$scratch/${name%.elya}"
    mkdir -p "$work"
    cp "$root/tests/golden/$name" "$work/"
    base=${name##*/}
    limit=""
    for t in timeout gtimeout; do
        if command -v $t > /dev/null 2>&1; then limit="$t ${ELYA_GOLDEN_SECONDS:-60}"; break; fi
    done
    (cd "$work" && $limit "$elya" run "$base" "$@" < /dev/null > "$work/said" 2> "$work/err") 2> /dev/null
    got=$?
    (cd "$work" && $limit "$elya" check "$base" "$@" < /dev/null > "$work/checked" 2> "$work/checkerr") 2> /dev/null
    checked=$?
    if [ $got -ge 124 ]; then
        echo "golden: $name: run ended with $got (a time limit or a signal): not recorded"
        rm -rf "$work"
        exit 0
    fi
    if [ $checked = 1 ]; then
        cp "$work/checkerr" "$work/diags"
    elif [ $got != 0 ] && [ "$(tail -n 1 "$work/err" | cut -c1-6)" = "elya: " ]; then
        lines=$(wc -l < "$work/err")
        head -n $((lines - 1)) "$work/err" > "$work/diags"
    else
        cp "$work/err" "$work/diags"
    fi
    {
        echo "status $got stdout $(wc -c < "$work/said" | tr -d ' ') diagnostics $(wc -c < "$work/diags" | tr -d ' ')"
        cat "$work/said" "$work/diags"
    } > "$expect"
    echo "recorded $name: status $got"
    rm -rf "$work"
    exit 0
fi

write=no
if [ "${1:-}" = "--write" ]; then
    write=yes
    shift
fi
if [ $# -lt 1 ]; then
    echo "usage: sh scripts/golden.sh [--write] <elya> [arguments for run...]" >&2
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
if [ $write = yes ]; then
    (cd "$root/tests/golden" && for f in ./*.elya ./elya-only/*.elya; do
        [ -e "$f" ] || continue
        [ -e "${f%.elya}.expect" ] || echo "${f#./}"
    done) > "$scratch/new"
    # shellcheck disable=SC2086
    xargs -I {} -P "${ELYA_GOLDEN_JOBS:-4}" sh "$0" --record "$scratch" "$elya" {} $args \
        < "$scratch/new" 2>&1 | sort
    echo "golden: $(wc -l < "$scratch/new" | tr -d ' ') programs had no expectation"
fi
(cd "$root/tests/golden" && ls ./*.elya ./elya-only/*.elya 2> /dev/null | sed 's|^\./||') > "$scratch/names"
total=$(wc -l < "$scratch/names" | tr -d ' ')
# What the workers' tools say goes elsewhere: `tail` writes "tail: write error"
# in pieces where a broken pipe's signal is ignored (GitHub's runners), and an
# answer written between two of them was not at a line's start (ef8adde's CI
# lost one).
# shellcheck disable=SC2086
xargs -I {} -P "${ELYA_GOLDEN_JOBS:-4}" sh "$0" --one "$scratch" "$elya" {} $args \
    < "$scratch/names" > "$scratch/report" 2> "$scratch/said"
# Only the workers' own lines count, and every program must have one.
passed=$(grep -c "^agree " "$scratch/report")
known=$(grep -c "^known " "$scratch/report")
failed=$(grep -c "^golden: " "$scratch/report")
grep "^golden: " "$scratch/report" | sort
missing=$((total - passed - known - failed))
if [ "$missing" -ne 0 ]; then
    echo "golden: $missing of $total programs gave no answer:"
    # Each answer names its program: those with none, and what else the
    # workers said (a shell's word on one that died).
    sed -n 's/^agree //p; s/^known //p; s/^golden: \([^:]*\): .*/\1/p' "$scratch/report" | sort > "$scratch/answered"
    sort "$scratch/names" | comm -23 - "$scratch/answered" | sed 's/^/  /'
    { grep -v "^agree \|^known \|^golden: " "$scratch/report"; grep -v "^tail: " "$scratch/said"; } | head -10 | sed 's/^/  /'
fi
echo "golden: $passed agree, $failed differ, $known listed in NOT_SELFHOSTED"
[ "$failed" -eq 0 ] && [ "$missing" -eq 0 ]
