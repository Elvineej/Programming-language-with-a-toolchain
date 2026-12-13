#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The board programs (tests/boards/*.elya) built by the given compiler for
# each board (spec 2026-12-12-elya-board-targets) and run in QEMU must print
# what the same compiler's `run` prints on the host, stdout and stderr each,
# and end with its status. Then each again built with `--board-io uart`
# (spec 2026-12-12-elya-bare-metal B1), run with QEMU's serial port as its
# output and no semihosting: what it prints there must be what the host's run
# prints on stdout, then on stderr, then `elya: exit <status>`. Needs
# clang, qemu-system-arm, qemu-system-riscv32, arm-none-eabi-gcc and
# riscv64-unknown-elf-gcc.
#
#   sh scripts/boards.sh <elya>
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
elya=$1
case $elya in /*) ;; *) elya="$PWD/$elya" ;; esac
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
failed=0 agreed=0
for src in "$root"/tests/boards/*.elya "$root"/tests/boards/elya-only/*.elya; do
    name=$(basename "$src" .elya)
    work="$scratch/$name"
    mkdir "$work"
    cp "$src" "$work/p.elya"
    want=$(cd "$work" && "$elya" run p.elya 2> "$work/want.err"; echo "status $?")
    want="$want
$(cat "$work/want.err")"
    # One serial port carries both streams: the host's stdout then its stderr
    # (the board programs write stderr only as they end: a failure's words).
    (cd "$work" && "$elya" run p.elya > "$work/want.out" 2> "$work/want.e"; s=$?
        cat "$work/want.out" "$work/want.e" > "$work/want.uart"; echo "elya: exit $s" >> "$work/want.uart")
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
        # The UART build: the processor parks after its last line, so QEMU is
        # stopped once that line is there (or after 60 seconds).
        if ! (cd "$work" && "$elya" build p.elya --target $board --board-io uart -o p-$board-uart > "$work/build.log" 2>&1); then
            echo "boards: $name on $board (uart): not built"; sed 's/^/  /' "$work/build.log" | head -5
            failed=$((failed + 1)); continue
        fi
        # shellcheck disable=SC2086
        (cd "$work" && exec $qemu -display none -serial stdio -monitor none -kernel p-$board-uart \
            < /dev/null > "$work/got.uart" 2> /dev/null) &
        pid=$!
        n=0
        while [ $n -lt 600 ] && ! grep -q "^elya: exit " "$work/got.uart" 2> /dev/null; do
            sleep 0.1; n=$((n + 1))
        done
        sleep 0.2
        kill $pid 2> /dev/null; wait $pid 2> /dev/null
        if cmp -s "$work/got.uart" "$work/want.uart"; then agreed=$((agreed + 1)); else
            echo "boards: $name on $board (uart): got"; head -3 "$work/got.uart" | sed 's/^/  /'
            echo "  want"; head -3 "$work/want.uart" | sed 's/^/  /'
            failed=$((failed + 1))
        fi
    done
done
# The device-register programs (spec 2026-12-12-elya-bare-metal B2), one
# board's each (named for it): a host has no registers, so each is compared
# with its own .expect (stdout, `status N`, stderr).
for src in "$root"/tests/boards/mmio/*.elya; do
    name=$(basename "$src" .elya)
    case $name in cortex-m3-*) board=cortex-m3 ;; *) board=riscv32 ;; esac
    if [ $board = cortex-m3 ]; then qemu="qemu-system-arm -M mps2-an385"; else qemu="qemu-system-riscv32 -M virt -bios none"; fi
    work="$scratch/mmio-$name"
    mkdir "$work"
    cp "$src" "$work/p.elya"
    if ! (cd "$work" && "$elya" build p.elya --target $board -o p.elf > "$work/build.log" 2>&1); then
        echo "boards: $name: not built"; sed 's/^/  /' "$work/build.log" | head -5
        failed=$((failed + 1)); continue
    fi
    # shellcheck disable=SC2086
    got=$(cd "$work" && timeout 120 $qemu -display none -serial none -monitor none \
        -semihosting-config enable=on,target=native -kernel p.elf 2> "$work/got.err"; echo "status $?")
    got="$got
$(cat "$work/got.err")"
    got=$(printf '%s\n' "$got")
    want=$(cat "${src%.elya}.expect")
    if [ "$got" = "$want" ]; then agreed=$((agreed + 1)); else
        echo "boards: $name: got"; echo "$got" | head -4 | sed 's/^/  /'
        echo "  want"; echo "$want" | head -4 | sed 's/^/  /'
        failed=$((failed + 1))
    fi
done
echo "boards: $agreed agree, $failed differ"
[ "$failed" -eq 0 ]
