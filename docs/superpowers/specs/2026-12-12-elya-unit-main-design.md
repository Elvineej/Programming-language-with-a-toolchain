# A `Unit` main prints nothing (2026-12-12)

Amends spec 2026-10-30-elya-main-values D1, where a native program printed
main's value after its output and a `Unit` main printed `0`. The first
program a person runs, `examples/01_hello.elya`, printed

    Hello, Elya!
    0

and Rust's `elya run` (the evaluator) printed no `0`, so the two ways to run
a program disagreed on the first thing anyone sees.

## U1. The rule

A `main` whose type is `Unit` prints nothing after the program's output. An
`Int` main still prints its digits, a `Bool` its name, a `Float` its text,
and any other data its literal, as D1 says. The exit status is unchanged
(0 unless `io.exit` or a failure says otherwise).

## U2. Where

- The evaluator's outcome: `RunOutcome::line` is empty for `Unit`;
  `elya::with_line(output, line)` is what a run prints (the output, then the
  line and a newline unless it is empty). `elya run --value` prints that.
- The Rust back end: the shim calls `elya_main_int` for an `Int` main only.
- The back end in Elya: the same, by main's type (`main_kind`).

## U3. The expectations

The golden programs were rewritten from the evaluator (`ELYA_WRITE_GOLDEN=1`
with every expectation removed): 198 files change, each losing exactly one
trailing `0` line and its byte count; nothing else changes. The CLI tests'
expectations lose their `0` lines the same way. Rust tests that asserted a
trailing `0` for a `Unit` main are changed to the new rule (rule 8: a
maintainer-delegated language decision, called out in the commit).
