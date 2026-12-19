#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# Builds `llc-xtensa` for `elya build --target esp8266` (spec
# 2026-12-19-elya-esp8266 X1): Espressif's LLVM at the tag below, with
# Elya's tail-call patch (runtime/boards/esp8266/llvm-xtensa-tail-calls.patch),
# only `llc` and only the Xtensa target. Needs git, cmake, ninja and a C++
# compiler; about 1.5 hours on two cores, 47 MB at the end.
#   sh scripts/esp8266-llc.sh <work dir> [<bin dir to put llc-xtensa in>]
set -eu
TAG=esp-19.1.2_20250312
here=$(cd "$(dirname "$0")/.." && pwd)
work=${1:?usage: sh scripts/esp8266-llc.sh <work dir> [<bin dir>]}
bin=${2:-$work/bin}
mkdir -p "$work" "$bin"
if [ ! -d "$work/llvm-project" ]; then
  git clone --depth 1 --branch "$TAG" https://github.com/espressif/llvm-project "$work/llvm-project"
  (cd "$work/llvm-project" && git apply "$here/runtime/boards/esp8266/llvm-xtensa-tail-calls.patch")
fi
cmake -S "$work/llvm-project/llvm" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_TARGETS_TO_BUILD= -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Xtensa \
  -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF \
  -DLLVM_PARALLEL_LINK_JOBS=1
ninja -C "$work/build" llc
cp "$work/build/bin/llc" "$bin/llc-xtensa"
echo "esp8266-llc: $bin/llc-xtensa"
