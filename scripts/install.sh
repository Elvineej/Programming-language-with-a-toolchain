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
#
# It downloads elya-<version>-linux-x86_64.tar.gz and its .sha256, checks the
# SHA-256, unpacks to $ELYA_HOME, and prints the line to put on your PATH.
# Elya compiles to native code through clang, which must be installed too.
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

if [ -n "${ELYA_ARCHIVE:-}" ]; then
  [ -f "$ELYA_ARCHIVE" ] || die "no such archive: $ELYA_ARCHIVE"
  [ -f "$ELYA_ARCHIVE.sha256" ] || die "no checksum beside it: $ELYA_ARCHIVE.sha256"
  archive="$(basename "$ELYA_ARCHIVE")"
  cp "$ELYA_ARCHIVE" "$ELYA_ARCHIVE.sha256" "$tmp/"
else
  if command -v curl > /dev/null; then
    get() { curl -fsSL "$1" -o "$2"; }
  elif command -v wget > /dev/null; then
    get() { wget -q "$1" -O "$2"; }
  else
    die "curl or wget is needed to download Elya"
  fi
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
rm -rf "$HOME_DIR.old"
say "installed to $HOME_DIR"

# clang needs the C library's headers and a linker too: build a program and see.
works=no
if command -v clang > /dev/null; then
  check="$(mktemp -d)"
  printf '#include <stdio.h>\nint main(void) { return puts("ok") < 0; }\n' > "$check/t.c"
  if clang "$check/t.c" -o "$check/t" > /dev/null 2>&1; then works=yes; fi
  rm -rf "$check"
  [ "$works" = yes ] || say "NOT READY: clang cannot build a C program here; install the C library's headers and a linker (e.g. apt install clang lld libc6-dev)"
else
  say "NOT READY: clang is missing; install it (e.g. apt install clang lld)"
fi

case ":$PATH:" in
  *":$HOME_DIR/bin:"*) [ "$works" = no ] || say "ready: run 'elya run hello.elya'" ;;
  *) say "add Elya to your PATH, e.g. in ~/.profile:"
     printf '\n  export PATH="%s/bin:$PATH"\n\n' "$HOME_DIR"
     [ "$works" = no ] || say "then it is ready: run 'elya run hello.elya'" ;;
esac
