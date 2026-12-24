#!/bin/sh
# Install Elya on Linux from a GitHub release: no Rust needed.
#
#   curl -fsSL https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.sh | sh
#
# Options (environment variables):
#   ELYA_VERSION=v0.2.0   a given release (default: the latest published one)
#   ELYA_HOME=~/.elya     where to install (default: $HOME/.elya)
#   ELYA_ARCHIVE=path     install from a local archive instead (its .sha256
#                         must sit beside it); for testing and offline use
#   ELYA_NO_PATH=1        do not add it to your PATH, say how instead
#   ELYA_TOOLCHAIN=own    bring the C compiler even where clang works already;
#                         `none`: never bring it
#
# It downloads elya-<version>-linux-x86_64.tar.gz and its .sha256, checks the
# SHA-256, unpacks to $ELYA_HOME, and puts $ELYA_HOME/bin on your PATH (~/.profile,
# and ~/.bashrc and ~/.zshrc where they are).
# Elya makes programs through a C compiler. Where there is no working clang, it
# brings one: zig (MIT license, about 100 MB, from the Python package index), kept
# in $ELYA_HOME/toolchain. Nothing else is needed.
set -eu

REPO="Elvineej/Programming-language-with-a-toolchain"
HOME_DIR="${ELYA_HOME:-$HOME/.elya}"

say() { printf 'elya-install: %s\n' "$*"; }
die() { say "$*" >&2; exit 1; }

case "$(uname -s)-$(uname -m)" in
  Linux-x86_64|Linux-amd64) platform="linux-x86_64" ;;
  *) die "no release build for $(uname -s) $(uname -m) yet (Linux x86_64 and Windows x86_64 only)" ;;
esac

command -v sha256sum > /dev/null || die "sha256sum is needed to check the download"
command -v tar > /dev/null || die "tar is needed to unpack the download"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT INT TERM

if command -v curl > /dev/null; then
  get() { curl -fsSL "$1" -o "$2"; }
elif command -v wget > /dev/null; then
  get() { wget -q "$1" -O "$2"; }
else
  get() { die "curl or wget is needed to download Elya"; }
fi

if [ -n "${ELYA_ARCHIVE:-}" ]; then
  [ -f "$ELYA_ARCHIVE" ] || die "no such archive: $ELYA_ARCHIVE"
  [ -f "$ELYA_ARCHIVE.sha256" ] || die "no checksum beside it: $ELYA_ARCHIVE.sha256"
  archive="$(basename "$ELYA_ARCHIVE")"
  cp "$ELYA_ARCHIVE" "$ELYA_ARCHIVE.sha256" "$tmp/"
else
  version="${ELYA_VERSION:-}"
  if [ -z "$version" ]; then
    get "https://api.github.com/repos/$REPO/releases/latest" "$tmp/latest.json" \
      || die "no published release found at github.com/$REPO/releases"
    version="$(sed -n 's/.*"tag_name": *"\([^"]*\)".*/\1/p' "$tmp/latest.json" | head -1)"
    [ -n "$version" ] || die "could not read the latest release's version"
  fi
  archive="elya-$version-$platform.tar.gz"
  base="https://github.com/$REPO/releases/download/$version"
  say "downloading $archive"
  get "$base/$archive" "$tmp/$archive" || die "could not download $base/$archive"
  get "$base/$archive.sha256" "$tmp/$archive.sha256" || die "could not download its .sha256"
fi

(cd "$tmp" && sha256sum -c "$archive.sha256" > /dev/null) \
  || die "SHA-256 check failed for $archive: not installing"
say "SHA-256 checked"

mkdir "$tmp/unpack"
tar -xzf "$tmp/$archive" -C "$tmp/unpack"
[ -x "$tmp/unpack/elya/bin/elya" ] || die "the archive has no elya/bin/elya"

# Replace an earlier install only once the new one is unpacked and checked.
mkdir -p "$(dirname "$HOME_DIR")"
rm -rf "$HOME_DIR.old"
[ -e "$HOME_DIR" ] && mv "$HOME_DIR" "$HOME_DIR.old"
mv "$tmp/unpack/elya" "$HOME_DIR"
# The C compiler it brought before is still good.
[ -d "$HOME_DIR.old/toolchain" ] && mv "$HOME_DIR.old/toolchain" "$HOME_DIR/toolchain"
rm -rf "$HOME_DIR.old"
say "installed to $HOME_DIR"

# The C compiler Elya brings (spec 2026-12-24-elya-toolchain).
ZIG=0.17.1
ZIG_URL=https://files.pythonhosted.org/packages/59/e3/2a34676370a11c36b7cd04ffb2439c1089c0530cf4b01408c77cf7f8d9c3/ziglang-0.17.1-py3-none-manylinux_2_12_x86_64.manylinux2010_x86_64.musllinux_1_1_x86_64.whl
ZIG_SHA=ea6cc5d87b033cf0aedfbc8f9549a908cae6c50ac31f1698188fa48a74524b54
tool="$HOME_DIR/toolchain"
toolchain() {
  [ "$(cat "$tool/version.txt" 2> /dev/null)" = "$ZIG" ] && return 0
  if command -v unzip > /dev/null; then
    unpack() { unzip -q "$1" 'ziglang/*' -d "$2"; }
  elif command -v python3 > /dev/null; then
    unpack() { (cd "$2" && python3 -I -m zipfile -e "$1" .); }
  elif command -v bsdtar > /dev/null; then
    unpack() { bsdtar -xf "$1" -C "$2"; }
  else
    say "NOT READY: there is no clang here, and unzip or python3 is needed to unpack the C compiler Elya brings"
    say "install one of them (e.g. apt install unzip), then run this script again"
    exit 1
  fi
  say "downloading the C compiler that Elya uses (about 100 MB, once)"
  get "$ZIG_URL" "$tmp/zig.zip" || die "could not download $ZIG_URL"
  printf '%s  %s\n' "$ZIG_SHA" "$tmp/zig.zip" | sha256sum -c > /dev/null 2>&1 || die "SHA-256 check failed for the C compiler: not installing it"
  say "unpacking it"
  mkdir "$tmp/zig"
  unpack "$tmp/zig.zip" "$tmp/zig"
  lib="$tmp/zig/ziglang/lib"
  # What is for other systems goes.
  rm -rf "$lib/libcxx" "$lib/libcxxabi" "$lib/libtsan" "$lib/docs" "$lib/libc/mingw" "$lib/libc/wasi" \
    "$lib/libc/darwin" "$lib/libc/netbsd" "$lib/libc/freebsd" "$lib/libc/openbsd"
  for d in "$lib"/libc/include/*; do
    case "${d##*/}" in any-linux-any|x86-linux-any|x86-linux-gnu|generic-glibc) ;; *) rm -rf "$d" ;; esac
  done
  chmod +x "$tmp/zig/ziglang/zig"
  rm -rf "$tool"
  mv "$tmp/zig/ziglang" "$tool"
  echo "$ZIG" > "$tool/version.txt"
}
clang_works() {
  command -v clang > /dev/null || return 1
  printf '#include <stdio.h>\nint main(void) { return puts("ok") < 0; }\n' > "$tmp/t.c"
  clang "$tmp/t.c" -o "$tmp/t" > /dev/null 2>&1 && [ -x "$tmp/t" ]
}
case "${ELYA_TOOLCHAIN:-}" in
  own) toolchain ;;
  none) ;;
  *) if [ -d "$tool" ] || ! clang_works; then toolchain; fi ;;
esac

# A program made and run with what is here now: what `elya run` will do.
say "making a first program (the first time takes a while)"
printf 'pub fn main() { io.println("it works") }\n' > "$tmp/hello.elya"
try() { said="$("$HOME_DIR/bin/elya" run "$tmp/hello.elya" 2>&1)" || true; }
try
if [ "$said" != "it works" ] && [ "${ELYA_TOOLCHAIN:-}" != none ] && [ ! -d "$tool" ]; then
  # The clang here is not good enough after all.
  toolchain
  try
fi
if [ "$said" != "it works" ]; then
  say "NOT READY: Elya could not make a program here. It said:"
  printf '%s\n' "$said"
  [ "${ELYA_TOOLCHAIN:-}" != none ] || say "Without ELYA_TOOLCHAIN=none this script brings a C compiler of its own."
  exit 1
fi

# An editor that waits for it looks for this.
"$HOME_DIR/bin/elya" --version | head -1 > "$HOME_DIR/ready.txt"
case ":$PATH:" in
  *":$HOME_DIR/bin:"*) say "ready: run 'elya run hello.elya'" ;;
  *) line="export PATH=\"$HOME_DIR/bin:\$PATH\""
     if [ -n "${ELYA_NO_PATH:-}" ]; then
       say "add Elya to your PATH:"
       printf '\n  %s\n\n' "$line"
     else
       # ~/.profile is for a new login, the others for a new terminal.
       for f in "$HOME/.profile" "$HOME/.bashrc" "$HOME/.zshrc"; do
         [ -f "$f" ] || [ "$f" = "$HOME/.profile" ] || continue
         grep -qsF "$HOME_DIR/bin" "$f" || printf '\n# Elya\n%s\n' "$line" >> "$f"
       done
       say "added $HOME_DIR/bin to your PATH (open a new terminal to use it)"
     fi
     say "ready: run 'elya run hello.elya'" ;;
esac
