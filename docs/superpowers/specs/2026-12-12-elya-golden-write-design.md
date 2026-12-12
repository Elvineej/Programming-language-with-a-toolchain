# Golden expectations without Rust

Status: built. Part of retiring Rust (spec 2026-11-28-elya-retiring-rust).

## Why

Every `.expect` in `tests/golden/` was recorded by Rust's evaluator
(`ELYA_WRITE_GOLDEN=1 cargo test --test golden`). Once Rust is gone, a new
golden program still needs its expectation, recorded by the compiler in
Elya.

## W1. `scripts/golden.sh --write <elya> [arguments]`

Before the usual comparison, each program in `tests/golden/` with no
`.expect` gets one from the given compiler:

- the header's status and stdout are its `run`'s;
- its diagnostics are, for a program `check` rejects (status 1), `check`'s
  errors; otherwise its `run`'s stderr (what the program writes there, then
  the warnings), less the last line when the run failed and that line is a
  run-time failure's (`elya: ...`), since the comparison expects the
  failure's message after the diagnostics, not in them;
- a run that ends by a time limit or a signal (status 124 or more) is not
  recorded.

An existing `.expect` is never changed: re-recording one means deleting it
first, and the commit says so (the project's rule 8). The compiler being
tested writes what it is then tested against, so the new expectation is
read before it is committed; a program whose answer matters goes into the
golden set together with what a person checked it against.

## W2. Checked

Every `.elya` in `tests/golden/` copied with no `.expect` and recorded by
`--write` with the compiler in Elya: every expectation equal byte for byte
to Rust's, but the six programs in `NOT_SELFHOSTED` (the known
differences).
