#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# Elya built from a seed, with no Rust (spec 2026-12-11-elya-the-seed S5):
# the seed's compiler (an unpacked release: <seed>/bin/elya) builds
# selfhost/elya.elya (stage 1), stage 1 builds it again (stage 2), and stage
# 2 once more (stage 3). Stages 2 and 3 must write the same IR, byte for
# byte, the compiler's fixed point; then stage 2 is laid out as a release in
# <out>/elya: bin/elya, lib/runtime (the runtime's C), lib/std.
#
#   sh scripts/bootstrap.sh <seed-dir> <out-dir>
#
# Needs clang and a shell. Each stage is built against this repository's
# runtime and standard library, not the seed's: the compiler being built is
# this repository's.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
if [ $# -ne 2 ]; then
    echo "usage: sh scripts/bootstrap.sh <seed-dir> <out-dir>" >&2
    exit 2
fi
seed=$1
out=$2
ext=""
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) ext=".exe" ;; esac
if [ ! -x "$seed/bin/elya$ext" ]; then
    echo "bootstrap: $seed/bin/elya$ext: no seed compiler there" >&2
    exit 1
fi
mkdir -p "$out"
out=$(CDPATH= cd -- "$out" && pwd)
seed=$(CDPATH= cd -- "$seed" && pwd)
# The release is laid out in <out>/elya, replacing what is there: a seed
# there would be deleted.
case "$seed/" in
    "$out/elya/"*)
        echo "bootstrap: the seed is in $out/elya, which this run replaces" >&2
        exit 1 ;;
esac

# `stage <compiler> <name>`: the compiler builds the driver as <out>/<name>.
stage() {
    # A compiler that writes nothing must not pass on an earlier run's files.
    rm -f "$out/$2$ext" "$out/$2$ext.ll" "$out/$2.log"
    if ! (cd "$root" && "$1" build selfhost/elya.elya -o "$out/$2$ext" \
            --runtime "$root/crates/codegen/src" --std "$root/src/std") \
            > "$out/$2.log" 2>&1 \
        || [ ! -x "$out/$2$ext" ]; then
        echo "bootstrap: $2 was not built:" >&2
        cat "$out/$2.log" >&2
        exit 1
    fi
    echo "bootstrap: built $2"
}
stage "$seed/bin/elya$ext" stage1
stage "$out/stage1$ext" stage2
stage "$out/stage2$ext" stage3
if ! cmp -s "$out/stage2$ext.ll" "$out/stage3$ext.ll"; then
    echo "bootstrap: stages 2 and 3 write different IR: no fixed point" >&2
    exit 1
fi

# Stage 2, laid out as a release (S1).
rm -rf "$out/elya"
mkdir -p "$out/elya/bin" "$out/elya/lib/runtime" "$out/elya/lib/std" "$out/elya/lib/boards"
cp "$out/stage2$ext" "$out/elya/bin/elya$ext"
cp "$root"/crates/codegen/src/*.c "$out/elya/lib/runtime/"
cp -R "$root"/src/std/. "$out/elya/lib/std/"
# The boards' files, for `build --target` (spec 2026-12-12-elya-board-targets).
cp -R "$root"/crates/codegen/boards/. "$out/elya/lib/boards/"
# The release runs a program with no flags: it finds its own lib/ (S6).
mkdir -p "$out/try"
printf 'pub fn main() / {IO} { io.println("bootstrapped") }\n' > "$out/try/try.elya"
if ! (cd "$out/try" && "$out/elya/bin/elya$ext" run try.elya) > "$out/try/said" 2>&1 \
    || ! grep -q '^bootstrapped$' "$out/try/said"; then
    echo "bootstrap: the laid-out release does not run a program:" >&2
    cat "$out/try/said" >&2
    exit 1
fi
echo "bootstrap: the fixed point holds; $out/elya is the compiler"
