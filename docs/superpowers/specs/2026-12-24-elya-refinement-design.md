# Conditions on values: refinement (design)

Date: 2026-12-24. Status: done.

```elya
fn at(borrow xs: Array(a), i: Int) -> a where i >= 0, i < array.length(xs) { array.get(xs, i) }
fn abs(n: Int) -> Int where result >= 0 { if n < 0 { 0 - n } else { n } }
type Range { Range(lo: Int, hi: Int) where lo <= hi }
```

- **C1, syntax.** A `where` takes conditions beside classes (`Num(a)`): any
  `Bool` expression of the parameters. One that names `result` is about what
  the function gives (unless a parameter has that name). A constructor's
  fields may have names, for a `where` after it. The parser makes functions
  of them, `needs$f` and `gives$f`, so that names and types are checked as
  any code's; the back end does not see them.
- **C2, what is asked.** At a call, that each condition follows from what is
  known there; at each way to a function's end, that `result`'s does. Else
  E0447, at the call, with the condition. What a call gives, and what a
  constructor's fields are when it is taken apart, is then known.
- **C3, what is known** (`selfhost/refine.elya`): the function's own
  conditions; the tests of `if`, `&&`, `||` and arms passed on the way; what
  each `let` is; the lengths of strings, arrays and buffers through the
  builtins that make them; that `array.get`, `string.slice` and a division
  went on, so were in range. A way that leaves with `io.exit` tells the
  rest. A function that performs nothing gives the same for the same.
- **C4, refused.** A function or constructor with a condition as a value;
  one on `main`; one on a method (its caller does not know which runs).
- **C5, believed.** An extern function's `result`, and a recorded run's
  values when it is replayed. A condition itself runs nothing: a call in it
  tells nothing but that it is the same call.
- **P1, the proof** (`selfhost/prove.elya`): integers with `+`, `-` and
  `*` by a constant, `/` and `%` by a constant above 0, equality of strings,
  truths; each choice of an `or` tried, then Fourier and Motzkin with sums
  tightened to integers. Overflow stops an Elya program, so its `+` is the
  integers'. Numbers past 2^40 and long searches give up, which only refuses.

Not yet: conditions on type parameters' values (`List` of positive numbers:
use a type with a constructor's condition), floats' order, removing the
tests that a proof makes needless.

## Checks

The prover against every value of 20,000 random problems: no wrong proof,
4% missed. 10,000 random programs: the 1,390 accepted ran with their
conditions tested on 441 inputs each, none broken; the same with `<` proved
as `<=` finds 20 in 1,200. Golden programs `refinement`,
`refinement_refused`, `refinement_types`; command-line test `refinement`.
