# Blocks without a value

**Status:** done (2026-12-25). Replaces D1 of 2026-10-24-elya-block-tails-and-exponents. The first
tester, on v0.3.0 in VS Code, took the `io.println` out of the guide's first program; `main` then
ended at `let name = input.line("What is your name?")` and E0103 underlined it. The maintainer:
"Why cant I just declare a variable and allocate a value to it using input".

## Why the rule went

D1 refused every block that ends at a `let`. That caught a forgotten result, but also every
program being written: the line after the `let` is not there yet, and the editor underlines it.
A forgotten result matters only where a
result was promised.

## Decisions

- **V1.** A block that ends at a `let`, or is empty, has the value `Unit`, written by the parser
  at the block's `}` (`block_value`). All later passes see a `Unit` that was typed there, so the
  checker and the back end cannot disagree (the fault D1 was made for).
- **V2.** A function that declares a result other than `Unit` still gets E0103, at the `let` or
  the empty block, in every branch it ends with (`if`, `match`, `{ }`): `owes_value`. The helps no
  longer offer `Unit`, which would be wrong there. (Its words: spec 2026-12-25-elya-input.)
- **V3.** Elsewhere a missing value is an ordinary E0400 (a handler's clause, a lambda whose type
  says otherwise).
- **V4.** The debugger stops at the `}`, where the last `let`'s value can be seen.
- *Rejected:* a warning for a `let` never read. It would come back at every half-written line.

## Evidence

`tests/golden/elya-only/blocks_without_value.elya` and `blocks_owing_value.elya`. Eight captured
programs held D1: five now run or check, two keep E0103 with the new help, one is E0400.
