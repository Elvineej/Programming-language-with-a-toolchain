# Elya: the seed, a release's compiler builds the next

Status: decided by the maintainer 2026-12-11 (option 2 of three put to
them: a released binary, rather than committed IR or Rust kept as the
bootstrap). Follows spec 2026-11-14-elya-self-hosting R1 and
2026-11-28-elya-retiring-rust.

## 0. Measured first (2026-12-11)

- The compiler in Elya (`selfhost/*.elya`, 16,110 lines) built by stage 2:
  73 s on the session's machine, a 4.7 MB binary, 20.2 MB of IR (1.43 MB
  gzipped at -9).
- Stages 2 and 3 already write the same IR, byte for byte
  (crates/codegen/tests/selfhost_switch.rs): the fixed point holds.
- Stage 2 agrees with every golden program's `.expect` but six it refuses
  by name (1,826 of 1,832; tests/golden/NOT_SELFHOSTED).
- What a built compiler needs at its own run time: `clang` on the PATH, the
  runtime's C sources (`--runtime <dir>`, crates/codegen/src) and the
  standard library (`--std <dir>`, src/std). Neither is found by itself yet.
- The repository has no release and no tag.

## 1. Decisions

**S1. The seed is a release.** A release `vX.Y.Z` carries, per platform
(Linux x86-64, Windows x86-64: the two CI gates' machines), an archive
`elya-vX.Y.Z-<platform>.tar.gz` (`.zip` on Windows) holding `bin/elya`
(`elya.exe`), `lib/runtime/` (the runtime's C) and `lib/std/` (the standard
library), and the archive's SHA-256 beside it.

**S2. The first seed is the last thing Rust builds.** `v0.1.0`'s stage 1 is
built by the Rust compiler from `selfhost/elya.elya`; every later release's
stage 1 is built by the previous release's `bin/elya`. So from `v0.1.0` on,
building Elya needs a release, `clang` and a shell, not Rust.

**S3. A release is only cut from a fixed point.** The release workflow
builds stage 1 with the seed, stage 2 with stage 1, stage 3 with stage 2;
stages 2 and 3 must write the same IR, and `scripts/golden.sh` with stage 2
must pass. Stage 2 is what is shipped.

**S4. The compiler's source keeps to what the previous release accepts.** A
change that needs a new language feature in `selfhost/` lands in two
releases: the feature first, its use after. `scripts/bootstrap.sh` with the
latest release's seed is in the gate, so a commit that breaks this is red.

**S5. `scripts/bootstrap.sh <seed-dir> <out-dir>`** does S3's three builds
from a seed archive's directory and checks the fixed point, with no Rust.
The Linux gate runs it with the latest release once one exists (before
`v0.1.0`, with stage 1 from Rust, as the switch test does today).

**S6. A built compiler finds its own runtime and library.** Without
`--runtime`/`--std`, `elya` looks in `../lib/runtime` and `../lib/std`
beside its own executable (a builtin answering the executable's path,
`io.exe_path`, both back ends, as `io.os` was added), so an unpacked
release works as `bin/elya run hello.elya`. The flags still win.

**S7. Publishing is the maintainer's.** The workflow builds the archives
on a pushed tag `v*` and attaches them to a draft release; Claude pushes a
tag or publishes a release only when the maintainer says so, each time.

## 2. Order

1. S6 (`io.exe_path` and the lookup), the usual way: spec, red tests,
   mutants, review, gate, CI, `main`.
2. S5 (`scripts/bootstrap.sh`), run in the Linux gate with stage 1 from
   Rust.
3. The release workflow (S1, S3, S7), tried on a tag in a fork-free way:
   `workflow_dispatch` building the archives as artifacts, no release.
4. The maintainer tags `v0.1.0`; the gate then bootstraps from it (S4).
5. Rust's retirement proper: the Rust tests whose programs are golden ones
   drop out one file at a time (golden spec O3), then the evaluator, then
   the Rust compiler itself.

## 3. S6's design: `io.exe_path`

**E1. `io.exe_path() -> String`, performing `IO`:** the absolute path of the
running program's executable, as the platform names it, or `""` where it
cannot be told (a board, another Unix, a failure). Under the evaluator it is
the `elya` running the program (`std::env::current_exe`).

**E2. Recorded and replayed** as `io.os` is (`io.exe_path() = "..."`).

**E3. Natively** a platform hook, `elya_platform_exe_path()`: Linux reads the
link `/proc/self/exe`, macOS asks `_NSGetExecutablePath` then `realpath`,
Windows `GetModuleFileNameW` (as UTF-8); another Unix and a board answer
`""`. `elya_io_exe_path` in the runtime records and replays it.

**E4. The driver's defaults:** with no `--runtime`, the driver in Elya uses
`<exe's dir>/../lib/runtime` when `runtime.c` is there, else
`crates/codegen/src` as today; with no `--std`, `<exe's dir>/../lib/std`
when that has `host.elya`, else `src/std`. The directory is the path up to
its last `/` or `\`. So the repository's tests, which pass both flags or run
from the root, are unchanged.
