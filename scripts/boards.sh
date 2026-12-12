#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The board programs (tests/boards/*.elya) built by the given compiler for
# each board (spec 2026-12-12-elya-board-targets) and run in QEMU must print
# what the same compiler's `run` prints on the host, stdout and stderr each,
# and end with its status. Needs clang, qemu-system-arm,
# qemu-system-riscv32, arm-none-eabi-gcc and riscv64-unknown-elf-gcc.
#
#   sh scripts/boards.sh <elya>
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
elya=$1
case $elya in /*) ;; *) elya="$PWD/$elya" ;; esac
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
failed=0 agreed=0
for src in "$root"/tests/boards/*.elya; do
    name=$(basename "$src" .elya)
    work="$scratch/$name"
    mkdir "$work"
    cp "$src" "$work/p.elya"
    want=$(cd "$work" && "$elya" run p.elya 2> "$work/want.err"; echo "status $?")
    want="$want
$(cat "$work/want.err")"
    for board in cortex-m3 riscv32; do
        if [ $board = cortex-m3 ]; then qemu="qemu-system-arm -M mps2-an385"; else qemu="qemu-system-riscv32 -M virt -bios none"; fi
        if ! (cd "$work" && "$elya" build p.elya --target $board -o p-$board > "$work/build.log" 2>&1); then
            echo "boards: $name on $board: not built"; sed 's/^/  /' "$work/build.log" | head -5
            failed=$((failed + 1)); continue
        fi
        # shellcheck disable=SC2086
        got=$(cd "$work" && timeout 120 $qemu -display none -serial none -monitor none \
            -semihosting-config enable=on,target=native -kernel p-$board 2> "$work/got.err"; echo "status $?")
        got="$got
$(cat "$work/got.err")"
        if [ "$got" = "$want" ]; then agreed=$((agreed + 1)); else
            echo "boards: $name on $board: got"; echo "$got" | head -3 | sed 's/^/  /'
            echo "  want"; echo "$want" | head -3 | sed 's/^/  /'
            failed=$((failed + 1))
        fi
    done
done
echo "boards: $agreed agree, $failed differ"
[ "$failed" -eq 0 ]
