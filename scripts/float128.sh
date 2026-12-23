#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The runtime's Float128 against GCC's __float128 and libquadmath (spec
# 2026-12-19-elya-float128 F7). Linux x86_64 with gcc; no Elya compiler
# needed. N arithmetic cases (default 1,000,000) and T texts (default 10,000).
#
#   sh scripts/float128.sh [N] [T]
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
gcc -O2 -o "$work/oracle" "$root/tests/float128/oracle.c" -lquadmath
# A count that is not a number would test nothing and pass.
case "${1:-1}${2:-1}" in *[!0-9]*) echo "usage: sh scripts/float128.sh [N] [T]" >&2; exit 2 ;; esac
# Through a file: a pipe would lose the oracle's exit status.
status=0
"$work/oracle" "${1:-1000000}" "${2:-10000}" > "$work/out" || status=$?
sed 's/^/float128: /' "$work/out"
exit "$status"
