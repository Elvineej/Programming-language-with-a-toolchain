# Standard error: `io.eprintln`

Date: 2026-12-12. Part of retiring Rust: the first of
the driver parity items the maintainer decided on 2026-12-11.

## Why

Rust's `elya` writes diagnostics, warnings and its own errors on stderr. The
driver in Elya cannot: the language has no stderr operation, so it prints
them on stdout, and anything that pipes `elya`'s output (or the golden
runner, which today compares stdout with "stdout then diagnostics") cannot
tell the two apart.

## What

- **E1** `io.eprintln(s: String) -> Unit`, in `IO` as `io.println` is: `s`
  and a newline on stderr. Checked, resolved and typed as `io.println` in
  both front ends (Rust's `types.rs`, `resolve.rs`; Elya's `check.elya`,
  `resolve.elya`).
- **E2** The evaluator writes it to the run's error stream: `RunOutcome`
  gains `errors: String`, what the program wrote on stderr, in order; `elya
  run` prints it on stderr as it prints `output` on stdout. A record/replay
  trace is unchanged (output is not an answer).
- **E3** Native: `elya_eprintln` in runtime.c (`fputs` to stderr, a
  newline, flushed, as `elya_println` is to stdout) and the builtin in both
  of Rust's emitters and in the back end in Elya. On a board target it goes
  where `io.println` goes (there is one output there).
- **E4** The driver in Elya prints its diagnostics, warnings and errors with
  `io.eprintln`, as Rust's does; `ok`, `built <out>`, `--version` and `help`
  stay on stdout; a usage error's text goes on stderr.
- **E5** The golden expectations already split stdout from "diagnostics",
  which is everything Rust's `elya run` writes on stderr; a program's
  `io.eprintln` lines land there, before the warnings, as Rust prints them.
  `scripts/golden.sh` captures stdout and stderr apart and compares each
  with its own part, rather than the two run together: stderr must be the
  diagnostics exactly, or after a run-time failure (status 1, not rejected)
  the diagnostics then the failure's own message. `check` prints `ok` on
  stdout and its diagnostics on stderr: a rejected program's must be the
  expected diagnostics; an accepted program's (with a run that ends with 0)
  must end them (they begin with what the program writes). The Rust-built
  program (native_golden) on a normal end writes what begins them, after a
  failure the diagnostics then its message; the switch test's loop on
  Windows compares as golden.sh does.

## The bootstrap

The driver uses `io.eprintln`, so the compiler that builds it must know it.
Rust's does (E1–E3 land with E4), and the release workflow seeds from Rust
until a release is published; the first release must therefore be this
commit or later, or the driver's use of `io.eprintln` would wait for a
release that knows it.

## Checks

- Golden programs that write on both streams: interleaved
  (`stderr_interleaved`), before `io.exit(3)` (`stderr_exit`), before a
  run-time failure (`stderr_failure`), in the evaluator, Rust's native build
  and the back end in Elya.
- Every existing golden program still agrees, now stream by stream.
- Negative controls: `elya_eprintln` writing to stdout; the driver's
  diagnostics back on stdout; each must fail golden.sh.
