# Stiff equations (design)

Date: 2026-12-24. Status: done (`std/stiff.elya`).

`ode.solve`'s steps cannot be longer than the fastest part allows, even once it has settled: a reaction with a part a million times as
fast as the rest took a million times the steps.

- **S1.** `stiff.solve` and `stiff.path` take what `ode`'s take, and give what they give. The method is Radau's of order 5 (three places in a step,
  the last its end), solved by Newton's way with one factoring a step, and its usual error estimate for the length of the next.
- **S2, numbers of a state.** Newton's way needs the state as numbers, so it has a class `Parts` (`many`, `part`, `made`), with instances for what `ode` has them for
  and `Row`, a state of any size. How the rates change with the state is found by moving each number a little.

Not here: large systems with few numbers in their matrix (it is kept whole: three times the state's size, squared); `until`.

## Checks

Golden `stiff`: Robertson's reaction and Van der Pol's equation with 1,000, both as SciPy's `Radau` at 1e-10 gives them; a rod of 40 pieces,
and equations with a known answer, against it.
