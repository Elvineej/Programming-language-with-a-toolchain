# Stopping with a message (design)

Date: 2026-12-24. Status: done.

- **F1, no effect.** `fail.stop(message)` is to the program's own rules what a division
  by zero is to Int's: pure, never caught, status 1, `elya: ` and the message on
  standard error. For what may well happen, a type or an effect says so.
- **F2, one pure builtin**, `string.fail : fn(String) -> Int`, that does not come back.
  An `extern` function is always `IO`, so one could not do it. `std/fail.elya` gives it
  any type by calling itself after it.
- **F3, known after.** `stop` promises `0 == 1` and `unless(ok, ..)` promises `ok`
  (`where gives`), so a check while running is as good as an `if` to a condition.
- **F4, while compiling** (spec 2026-12-24-elya-stages) the message stops the build.
- **F5**: `elya/bigint`, `rational`, `bigfloat` and `matrix` say what was wrong.
