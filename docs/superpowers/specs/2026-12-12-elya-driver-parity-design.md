# Driver parity: the dumps, and record and replay

Date: 2026-12-12. Part of retiring Rust: what only Rust's `elya` had, as the
maintainer listed on 2026-12-11 (after stderr, spec 2026-12-12-elya-stderr;
the board targets come with bare metal).

## P1. The passes' dumps

`elya parse|resolve|check|exhaust --dump|--dump-full <file>` and `elya
affine|core --dump <file>` in the driver in Elya, printing what Rust's do,
on stdout, with Rust's status (1 with an error, 2 for a file that cannot be
read). Each calls the pass in Elya that already reproduces Rust's dump
(the selfhost tests compare them): `parse.parse_dump_full`,
`resolve.resolve_dump_full`, `check.check_dump_full`,
`exhaust.diagnostics_full`, `affine.affine_dump`, `core.pretty` over the
program the resolver merged. `check --dump`, as Rust's: the front end's
errors outside inference (not E04xx) stop it and are all it prints; else
the inference dump, status 1 with any error (exhaustiveness's too).
`core --dump`: the front end's errors (not its warnings), in its order,
stop it.

Checked against Rust's binary on every golden program (1,835 programs, each
of the ten commands, stdout and status): all agree except the three stderr
programs (that binary predates `io.eprintln`) and six `core --dump`s whose
strings hold characters Rust's Debug escaping keeps (the pass in Elya
refuses them by name: `refused Unsupported("a character Debug escapes")`).

## P2. Record and replay

`elya run --record <trace> <file> [-- <args>...]` and `elya run --replay
<trace> <file>`, with Rust's usage errors (`--` after `--replay`). The
built program records or replays its host's answers itself (spec
2026-10-17-elya-native-record-replay, through `ELYA_RECORD` and
`ELYA_REPLAY`); the driver sets the variable for it with a new builtin:

- `io.set_env(name, value) -> Unit`, in `IO`: the variable for this
  process and the programs `io.run` starts. A name that is empty or holds
  `=` or a NUL, or a value with a NUL, fails by name (`elya: cannot set
  `X`: ...`). Recorded and replayed as `io.write_file` is. In both front
  ends, the evaluator (`std::env::set_var`), both of Rust's emitters, the
  back end in Elya and the runtime (`setenv`, `_putenv_s` and
  `SetEnvironmentVariableA` on Windows; a board has no environment: it fails
  by name). A golden program cannot use it (`host_bound`).

Checked: a run recorded natively writes the trace Rust's evaluator writes
(the clock aside: natively it starts at 0), each replays the other's, and a
replay answers from the trace (a file created after the recording is still
absent). The switch test records and replays with the unpacked stage 2.

The bootstrap: the driver uses `io.set_env`, so the first release must be
this commit or later (as with `io.eprintln`).
