# Elya: no Rust

Date: 2026-12-19. The maintainer: "i dont want use it in rust i want it self
host it like a normal laugage like python and rust"; yes to deleting all the
Rust code once a release exists and CI tests with Elya alone. Finishes spec
2026-11-28-elya-retiring-rust.

## N1 The seed is a release

v0.1.0 (0b5e8cc, tagged by the maintainer 2026-12-15) was built by the
release workflow from a Rust-built seed for the last time. Every build since
starts from a release: `scripts/bootstrap.sh <release> <out>` (three stages,
the fixed point), and CI's seed is the latest published release that is not
the run's own tag, or before any is published, the newest draft (the
workflow's token sees drafts). The Rust fallback is gone; no release is an
error.

## N2 The layout

- `selfhost/`: the compiler in Elya (unchanged).
- `runtime/`: its C runtime (was `crates/codegen/src/*.c`), and
  `runtime/boards/` (was `crates/codegen/boards/`).
- `std/`: the standard library (was `src/std/`).

The driver's defaults outside a release (`default_runtime`, `default_std`,
`default_boards`) and the scripts name the new folders; a release's
`lib/runtime`, `lib/std`, `lib/boards` are as before.

## N3 One gate

`.github/workflows/release.yml` is CI: on Linux and Windows, the seed, the
bootstrap, the version check (`elya --version` against `selfhost/elya.elya`'s
`version()`, and a tag's name), the golden programs, the CLI tests, the
install script, and on Linux the scale check, the boards on QEMU and
WebAssembly. It installs clang (and lld) only: no LLVM development
libraries, no libxml2. `linux-gate.yml` and `windows-gate.yml` (cargo's
gates) are removed.

## N4 Deleted

The Rust compiler and its evaluator (`src/*.rs`, `crates/`), the Cargo files
(`Cargo.toml`, `Cargo.lock`, `rust-toolchain.toml`), the Rust tests
(`tests/*.rs` and their fixtures: `tests/ui`, `tests/arch`, `tests/programs`,
`tests/support`, `tests/snapshots`, `tests/row_parameters`; their programs
are in the golden set since the capture of 2026-12), the benchmark suite
(`benches/`, `scripts/bench.sh`: it timed the evaluator against native
code), the differential sweep (`scripts/sweep.py`), and the Rust gate scripts
and hooks (`scripts/check.sh`, `check.ps1`, `check-bg.ps1`, `githooks/`,
`setup-hooks.*`). All are in git history before this change.

## Checks

Bootstrapped here from the v0.1.0 Linux release (downloaded from the draft):
the fixed point holds; with the result, golden, cli, boards, wasm and scale.

## Later

A benchmark suite for the compiler in Elya; the browser check in CI.
