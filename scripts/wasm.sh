#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The golden programs on WebAssembly (spec 2026-12-13-elya-webassembly W4):
# each program in tests/golden/ (and elya-only/) that the host runs to an end
# with nothing on stderr, and that asks nothing of a host WebAssembly lacks
# (files, arguments, standard input, processes, the environment, the clock,
# device registers, interrupts, C functions), built by the given compiler
# with `--target wasm32` and run by node with the board's run.mjs, must print
# its expected stdout and end with its expected status. Those in
# tests/golden/NOT_WASM are known to differ, and must still differ. Needs
# clang, wasm-ld and node.
#
#   sh scripts/wasm.sh <elya>
set -u
root=$(cd "$(dirname "$0")/.." && pwd)

if [ "${1:-}" = "--one" ]; then
    scratch=$2 elya=$3 name=$4
    expect="$root/tests/golden/${name%.elya}.expect"
    work="$scratch/${name%.elya}"
    mkdir -p "$work"
    cp "$root/tests/golden/$name" "$work/p.elya"
    status=$(head -n 1 "$expect" | cut -d ' ' -f 2)
    out=$(head -n 1 "$expect" | cut -d ' ' -f 4)
    tail -n +2 "$expect" | head -c "$out" > "$work/want"
    known=no
    if grep -qxF "$name" "$root/tests/golden/NOT_WASM"; then known=yes; fi
    if ! (cd "$root" && "$elya" build "$work/p.elya" --target wasm32 -o "$work/p.wasm" > "$work/build.log" 2>&1); then
        if [ $known = yes ]; then echo "known $name"; else echo "wasm: $name: not built: $(grep -v '^built' "$work/build.log" | head -c 200)"; fi
        rm -rf "$work"; exit 0
    fi
    limit=""
    for t in timeout gtimeout; do
        if command -v $t > /dev/null 2>&1; then limit="$t ${ELYA_WASM_SECONDS:-120}"; break; fi
    done
    (cd "$work" && $limit node "$root/runtime/boards/wasm32/run.mjs" p.wasm < /dev/null > said 2> err) 2> /dev/null
    got=$?
    if [ "$got" = "$status" ] && cmp -s "$work/said" "$work/want"; then
        if [ $known = yes ]; then echo "wasm: $name: agrees: take it off tests/golden/NOT_WASM"; else echo "agree $name"; fi
    elif [ $known = yes ]; then
        echo "known $name"
    else
        echo "wasm: $name: status $got (want $status)$(cmp -s "$work/said" "$work/want" || echo ', stdout differs') $(head -c 160 "$work/err")"
    fi
    rm -rf "$work"
    exit 0
fi

if [ $# -lt 1 ]; then
    echo "usage: sh scripts/wasm.sh <elya>" >&2
    exit 2
fi
elya=$1
case $elya in /*) ;; *) elya="$PWD/$elya" ;; esac
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
host='io\.read_file\|io\.write_file\|io\.file_exists\|io\.read_stdin\|io\.arg\|io\.run\|io\.os\|io\.exe_path\|io\.set_env\|io\.remove_file\|time\.\|mmio\.\|irq\.\|extern \|elya/disk\|elya/bytes\|elya/window'
(cd "$root/tests/golden" && for f in ./*.elya ./elya-only/*.elya; do
    [ -e "$f" ] || continue
    e="${f%.elya}.expect"
    [ -e "$e" ] || continue
    case "$(head -n 1 "$e")" in *" diagnostics 0") ;; *) continue ;; esac
    grep -q "$host" "$f" && continue
    echo "${f#./}"
done) > "$scratch/names"
total=$(wc -l < "$scratch/names" | tr -d ' ')
# Not what the tools say: it can break an answer (see golden.sh).
xargs -I {} -P "${ELYA_WASM_JOBS:-4}" sh "$0" --one "$scratch" "$elya" {} < "$scratch/names" > "$scratch/report" 2> "$scratch/said"
passed=$(grep -c "^agree " "$scratch/report")
known=$(grep -c "^known " "$scratch/report")
failed=$(grep -c "^wasm: " "$scratch/report")
grep "^wasm: " "$scratch/report" | sort
missing=$((total - passed - known - failed))
[ "$missing" -ne 0 ] && echo "wasm: $missing of $total programs gave no answer"
echo "wasm: $passed agree, $failed differ, $known listed in NOT_WASM"
[ "$failed" -eq 0 ] && [ "$missing" -eq 0 ]
