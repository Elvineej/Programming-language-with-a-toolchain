#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# The CLI tests' runner without Rust (spec 2026-12-12-elya-cli-tests): each
# tests/cli/<name>.sh is run by sh in an empty directory of its own, with
# ELYA naming the compiler under test and X the executables' suffix (".exe"
# on Windows, else empty), no input, and a limit of ELYA_CLI_SECONDS (120).
# What it prints on stdout and on stderr, and its status, must be what
# tests/cli/<name>.expect holds: a header `status N stdout B stderr B`, then
# B bytes of stdout, then B bytes of stderr. The scripts print only what
# every compiler and platform must agree on (paths relative, a platform's
# name tested, not printed).
#
#   sh scripts/cli.sh <elya> [--write]
#
# --write records what the given compiler does as the expectations.
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
elya=$1
case "$elya" in /*|?:*) ;; *) elya="$(pwd)/$elya" ;; esac
write=no
[ "${2:-}" = --write ] && write=yes
X=""
case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) X=.exe ;; esac
limit=""
for t in timeout gtimeout; do
    if command -v $t > /dev/null 2>&1; then limit="$t ${ELYA_CLI_SECONDS:-120}"; break; fi
done
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
n=0 bad=0
for t in "$root"/tests/cli/*.sh; do
    name=$(basename "$t" .sh)
    n=$((n + 1))
    mkdir "$scratch/$name" "$scratch/$name/in"
    (cd "$scratch/$name/in" && ELYA="$elya" X="$X" $limit sh "$t" < /dev/null \
        > "$scratch/$name/out" 2> "$scratch/$name/err") 2> /dev/null
    got=$?
    o=$(($(wc -c < "$scratch/$name/out")))
    e=$(($(wc -c < "$scratch/$name/err")))
    { echo "status $got stdout $o stderr $e"; cat "$scratch/$name/out" "$scratch/$name/err"; } > "$scratch/$name/got"
    if [ $write = yes ]; then
        cp "$scratch/$name/got" "$root/tests/cli/$name.expect"
    elif ! cmp -s "$scratch/$name/got" "$root/tests/cli/$name.expect"; then
        bad=$((bad + 1))
        echo "cli: $name differs:"
        diff "$root/tests/cli/$name.expect" "$scratch/$name/got" | head -20
    fi
    rm -rf "$scratch/$name"
done
if [ $write = yes ]; then echo "cli: $n expectations written"; exit 0; fi
echo "cli: $((n - bad)) agree, $bad differ"
[ $bad = 0 ]
