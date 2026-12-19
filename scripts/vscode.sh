#!/bin/sh
# Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
# SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
#
# Packages the VS Code extension (editors/vscode) as elya-<version>.vsix:
#   sh scripts/vscode.sh [<out dir>]
# Needs node and npm (it fetches @vscode/vsce once, into a temporary folder).
# Install the result with:  code --install-extension elya-<version>.vsix
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
out=${1:-$PWD}
case $out in /*) ;; *) out="$PWD/$out" ;; esac
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp -R "$root/editors/vscode/." "$work/ext"
cp "$root/LICENSE.md" "$work/ext/LICENSE.md"
(cd "$work" && npm init -y > /dev/null && npm install -q @vscode/vsce > /dev/null 2>&1)
version=$(node -p "require('$work/ext/package.json').version")
(cd "$work/ext" && "$work/node_modules/.bin/vsce" package --allow-missing-repository -o "$out/elya-$version.vsix")
