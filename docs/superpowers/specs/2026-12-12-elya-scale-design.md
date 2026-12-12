# The compiler in Elya in proportion to the program (2026-12-12)

The Rust tests that keep the compiler's cost in proportion to the program
(`tests/infer_complexity.rs`, `tests/eval_complexity.rs`, the long-block
tests; spec 2026-10-31-elya-scalability) count Rust's own inference steps and
allocations, so they measure Rust's compiler and go with it. Nothing measured
the compiler written in Elya, which is the one that stays.

## S0. The measure: `scripts/scale.sh`

The same program shapes, generated at n and 2n and given to any `elya`
(`check`, and `build` for the long block), timed (best of three). Doubling a
program may at most triple the time; a shape whose types grow with it
(`chain`: link i has i arrows) may cost as its types do (six times, four and
room for noise). The release workflow runs it on Linux.

First run (2026-12-12, the compiler in Elya at c062947): the long block,
`lets_under_a_parameter` linear; **`many_functions` 3.9x, closures calling a
value 3.9x, `chain` 4.8x**.

## S1. Closing a group's phantoms (built)

Profiled with callgrind: 54% of checking 300 functions was
`close_phantoms`, which after each recursive group visited every row
variable made so far, so n groups cost n^2. Rust closes the phantom set
(`HashSet<RowVar>`). Now `Rows` keeps the variables marked phantom since the
last close (newest first; a variable is marked as it is made, or just after,
so the list descends), and a close visits those, oldest first, each once.
800 functions: 957 ms to 265 ms; `many_functions` 2.6x.

## S2. Flushing inclusions (known, open)

Closures calling a value are still n^2: after each lambda the checker in Elya
flushes every pending inclusion (and asks a list of dead ones for each),
where Rust's flushes only the inclusions whose rows changed (2026-10-31 D4,
the inclusions waiting on a row variable become pending when it is bound).
`scripts/scale.sh` lists `closures` in KNOWN: measured and reported, never
failed (first it had to keep failing; dc737b0's release run measured it at
3.4 times, under the bound by noise, and failed the run for it).
