#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# Kernels (spec 2026-12-24-elya-kernels): the golden programs that have them,
# built once and run as plain loops, on one thread, on eight, and with
# `gpu.build` on any OpenCL device (one that is a processor too: pocl). Each
# must print what the plain loops do, with the same status.
#
#   sh scripts/kernels.sh <elya> [arguments for `build`...]
#
# Fails when no OpenCL device ran a kernel, unless ELYA_NO_OPENCL is set.
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
elya=$1
shift
case "$elya" in /*|?:*) ;; *) elya="$(pwd)/$elya" ;; esac
work=$(mktemp -d)
trap 'rm -r "$work"' EXIT
agree=0 differ=0 device=0
for t in array_build gpu_build kernel_that_stops loops_on_every_core kernel_own_values trace_photo record_arrays array_pieces tensor_singles; do
    "$elya" build "$root/tests/golden/elya-only/$t.elya" -o "$work/$t" "$@" > "$work/built" 2>&1 || { cat "$work/built"; differ=$((differ + 1)); continue; }
    ELYA_KERNELS=0 "$work/$t" > "$work/want" 2> "$work/want.err"; status=$?
    for how in ELYA_THREADS=1 ELYA_THREADS=8 ELYA_GPU=any; do
        env "$how" ELYA_KERNEL_STATS=1 "$work/$t" > "$work/got" 2> "$work/all.err"; got=$?
        grep "^elya: " "$work/all.err" > "$work/got.err"
        [ $how = ELYA_GPU=any ] && grep "^elya-kernel: " "$work/all.err" | grep -qv " threads\{0,1\}, " && device=1
        if [ $got = $status ] && cmp -s "$work/want" "$work/got" && cmp -s "$work/want.err" "$work/got.err"; then
            agree=$((agree + 1))
        else
            echo "kernels: $t: $how differs"; differ=$((differ + 1))
        fi
    done
done
echo "kernels: $agree agree, $differ differ"
if [ $device = 0 ]; then
    echo "kernels: no OpenCL device ran one"
    [ -n "${ELYA_NO_OPENCL:-}" ] || exit 1
fi
[ $differ = 0 ]
