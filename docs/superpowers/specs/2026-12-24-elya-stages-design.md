# Stages: code as a value (design)

Date: 2026-12-24. Status: done (phase 6, multi-stage programming).

- **S1, two builtins.** `code.of(e) : Code(t)`, `e` not run; `code.splice(c) : t`,
  the code put there. Both pure, as is `e`: a splice must not bring an effect the
  type around it does not say. The parser gives `e` as `fn() { e }`, so every
  pass sees a function that takes from around it, as it does.
- **S2, stages** (`selfhost/levels.elya`, with the names). `code.of` is one stage
  later than what is around it, `code.splice` one earlier. A name bound in an
  earlier stage may be used in a later one, not the other way (E0449). One of each
  at most, from a function's body.
- **S3, when** (`selfhost/stage.elya`). On Core after monomorphization, so the
  types are known and code needs no more checking. The `c` of a splice that is in
  no `code.of` is run by an evaluator, and the code it gives takes its place. The
  functions that take or give a `Code` are then dropped.
- **S4, names.** Every name bound in made code is a new one (`sg$7$x`), so it
  catches no name of the function the code goes in, nor of other code.
- **S5, values in code.** A number, a Bool, text, a constructor of those is written
  out as itself; a top-level function by its name.
- **S6, what can go wrong** is said when the program is built, not by `check`: an
  overflow, a division by zero, 100 million steps, code left where the program runs.

A polynomial's interpreter over 50 million numbers: 2,476 ms, and 37 as the code
it makes.

Not here: arrays while compiling; effects in code but in a function's body; code
made and compiled while the program runs.
