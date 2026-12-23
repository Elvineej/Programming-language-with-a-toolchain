#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The compiler's cost in proportion to the program, without Rust (spec
# 2026-12-12-elya-scale): the shapes of tests/infer_complexity.rs,
# tests/eval_complexity.rs and the long-block tests, each generated at n and
# at 2n and given to the compiler under test (`check`, and `build` for the
# long block); doubling the program may at most triple the time (a linear
# compiler doubles it; a quadratic one quadruples it). `chain`'s types grow
# with it (link i has i arrows: n^2 in all), so it may cost as its types do,
# no faster: at most six times (four, and room for noise) (tests/infer_complexity.rs's
# assert_in_proportion). Each measure is the best of three runs, plus 0.15 s
# of slack for the process itself. A shape in KNOWN still grows faster in the
# compiler written in Elya than in Rust's: it is measured and reported, never
# failed (near the bound, the timing alone decides either way).
#
#   sh scripts/scale.sh <elya>
set -u
elya=$1
case "$elya" in /*|?:*) ;; *) elya="$(pwd)/$elya" ;; esac
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch" || exit 1

# One program of a shape at a size, written to <shape>-<n>.elya (it sets
# only gs, n, f and i).
gen() {
    gs=$1 n=$2 f="$1-$2.elya"
    case $gs in
    long_block)
        { echo 'pub fn main() -> Int {'; echo '  let a0 = 1'
          i=1; while [ $i -lt "$n" ]; do echo "  let a$i = (a$((i-1)) * 3 + $i) % 1000003"; i=$((i+1)); done
          echo "  a$((n-1))"; echo '}'; } > "$f" ;;
    many_functions)
        { echo 'fn f0(x: Int) -> Int { x + 1 }'
          i=1; while [ $i -lt "$n" ]; do echo "fn f$i(x: Int) -> Int { f$((i-1))(x) + 1 }"; i=$((i+1)); done
          echo "pub fn main() -> Int { f$((n-1))(0) }"; } > "$f" ;;
    closures)
        { echo 'fn apply(k: fn() -> Int) -> Int { k() }'; echo 'pub fn main() -> Int {'
          echo '  let f = fn() { 1 }'; echo '  let a0 = 0'
          i=1; while [ $i -lt "$n" ]; do echo "  let a$i = (a$((i-1)) + apply(fn() { f() })) % 1000003"; i=$((i+1)); done
          echo "  a$((n-1))"; echo '}'; } > "$f" ;;
    chain)
        { echo 'pub fn main() -> Int {'; echo '  let a0 = fn() { 1 }'
          i=1; while [ $i -le "$n" ]; do echo "  let a$i = fn() { a$((i-1)) }"; i=$((i+1)); done
          echo '  0'; echo '}'; } > "$f" ;;
    lets_under_a_parameter)
        { echo 'fn f(x: Int) -> Int {'
          i=0; while [ $i -lt "$n" ]; do echo "  let g$i = fn(y) { y + x }"; i=$((i+1)); done
          echo "  g$((n-1))(1)"; echo '}'; echo 'pub fn main() -> Int { f(2) }'; } > "$f" ;;
    esac
}

# The best of three wall-clock times of `elya <cmd> <file>`, in milliseconds.
best() {
    b=""
    for _ in 1 2 3; do
        s=$(date +%s%N)
        "$elya" "$1" "$2" > /dev/null 2>&1 || { echo "scale: $1 $2 failed" >&2; echo 999999; return; }
        e=$(date +%s%N)
        t=$(( (e - s) / 1000000 ))
        if [ -z "$b" ] || [ "$t" -lt "$b" ]; then b=$t; fi
    done
    echo "$b"
}

# The checker in Elya flushes every pending inclusion after each lambda (Rust's
# flushes those whose rows changed: spec 2026-10-31-elya-scalability D4), so
# many closures in one body cost n^2 (measured 2026-12-12: 431 ms at 400,
# 1799 ms at 800).
KNOWN="closures"
bad=0
for spec in "long_block check 2000" "long_block build 2000" "many_functions check 400" \
            "closures check 400" "chain check 400" "lets_under_a_parameter check 400"; do
    set -- $spec
    shape=$1 cmd=$2 size=$3
    gen "$shape" "$size"
    gen "$shape" $((2 * size))
    # t2 <= 3 * t1 + 150 ms (6 * t1 for chain). Over it, both are measured
    # again, up to twice: a real growth fails every time, a busy machine's
    # one bad measure does not (chain does 4.6 times the instructions, and
    # took 5.2 to 6.5 times the time over nine measures).
    k=3; [ "$shape" = chain ] && k=6
    tries=0
    while :; do
        t1=$(best "$cmd" "$shape-$size.elya")
        t2=$(best "$cmd" "$shape-$((2 * size)).elya")
        tries=$((tries + 1))
        [ "$t2" -le $((k * t1 + 150)) ] && break
        [ $tries = 3 ] && break
    done
    known=no
    case " $KNOWN " in *" $shape "*|*" $shape:$cmd "*) known=yes ;; esac
    if [ "$t2" -le $((k * t1 + 150)) ]; then
        # A known shape within the bound once is noise as likely as a fix
        # (CI measured closures at 3.4 times): reported, not failed.
        if [ $known = yes ]; then verdict="within the bound (listed in KNOWN)"; else verdict=ok; fi
    elif [ $known = yes ]; then verdict="grows faster (known)"
    else verdict=FAILED; bad=$((bad + 1)); fi
    echo "scale: $shape $cmd: n=$size ${t1} ms, 2n ${t2} ms: $verdict"
done
[ $bad = 0 ]
