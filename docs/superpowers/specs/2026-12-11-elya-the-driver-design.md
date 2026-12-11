# The driver: the commands a release needs

Date: 2026-12-11. Part of retiring Rust (spec 2026-11-28-elya-retiring-rust).

## Why

A release (spec 2026-12-11-elya-the-seed) ships the compiler written in Elya,
and on a machine with no Rust it is the only `elya` there is. Until now its
driver (`selfhost/elya.elya`) had `build` and `run` only. Rust's `elya` also
has `check`, `--version`, `help`, and the program's arguments after `--`;
someone who installs a release expects those.

## What

- **DR1 `elya check <file>`**: the front end only (resolve, inference,
  exhaustiveness, the affine pass, the grants), its diagnostics rendered as
  `build` renders them, then `ok` without an error; status 0, or 1 with one.
  Nothing is written. `--std` and `--dump` as for `build`.
- **DR2 `elya --version`**: `elya <version>`, the copyright line and the
  license line, Rust's text; status 0. `version()` in the driver must equal
  the workspace's `Cargo.toml` version, and a release tag `v<version>` must
  name it: the release workflow checks both. The version moves to 0.1.0 for
  the first release.
- **DR3 `elya help`, `elya --help`**: the driver's own usage, status 0; a
  wrong command prints it with status 2.
- **DR4 `elya run <file> [flags] -- <args>...`**: what follows `--` is the
  program's, passed to it as its arguments (`io.arg`); elya's own flags are
  read only before `--`. `build` and `check` with `--` are usage errors. An
  argument with a newline in it is refused with status 2: `io.run` takes the
  arguments one to a line, so it would be split (the review's finding).
- **DR5** `check` on a file that does not exist: `error: cannot read <file>`,
  status 2, as Rust's.

## Not here

- Rust prints diagnostics on stderr; the language has no stderr operation yet,
  so the driver prints them on stdout, as `build` and `run` already do.
- `run --record`, `--replay` and `--value` are the evaluator's; they go when
  it goes. `--target` (boards) and the `--dump` passes of Rust's driver stay
  with Rust for now.

## Checks

- `scripts/golden.sh` now runs each golden program's `check` as well as its
  `run`: a rejected program (status 1, no stdout, an error) must print the
  same diagnostics with status 1; any other must end `ok` with status 0,
  after exactly its diagnostics when its run ends with 0. All 1,832 agree;
  the compiler without `check` disagrees on all 1,832 (negative control).
- By hand: `--version` and `help` print with status 0, a wrong command and
  `build x -- a` give 2, `run args.elya -- "a b" c` passes two arguments with
  the space kept, and `-- --std x` passes `--std` to the program, not elya.
- The driver reaches the fixed point (stage 3's IR is stage 2's).
