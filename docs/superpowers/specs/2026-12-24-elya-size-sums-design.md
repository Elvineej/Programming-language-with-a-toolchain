# Sums of sizes (design)

Date: 2026-12-24. Status: done (size-dependent types, shape polymorphism).

```elya
type Vec(n: Int, a) { VNil -> Vec(0, a), VCons(a, Vec(n, a)) -> Vec(n + 1, a) }
fn append(x: Vec(n, a), y: Vec(m, a)) -> Vec(n + m, a) { .. }
fn head(v: Vec(n + 1, a)) -> a { match v { VCons(x, _) -> x } }
```

- **S1, syntax.** A size argument is a number, a name, or a sum of them.
  `n + n` is twice `n`. Elsewhere a sum is E0400.
- **S2, equality.** `$n(k, a, b, ..)`, kept as a constant and how often each
  variable is there, so order does not matter. Two are made equal by their
  difference: nothing left; or a variable that is there once and is a sum of
  the others, none taken away; or all 0. A size is never below 0, so
  `n + 1` is not `0`, nor a signature's own `m`. Where several answers are
  left (`a + b` for `3`), it is an error, not a guess.
- **S3, in an arm** (spec 2026-12-24-elya-gadts G4) the same difference tells
  a variable, or that the arm can never be; or nothing, which is no error.
- **S4, declarations.** Of a sum in the type a constructor makes, one name
  can be told: the others must stand elsewhere in it (E0446).
- **S5, exhaustiveness** and the monomorphizer solve the same way
  (`check.size_solve`). A copy of a function is made for each size it is used
  at, as before.

Not yet: subtraction and products, a constant's name as a size, one copy for
all sizes where none is read.

## Checks

Golden programs `size_sums` (results also worked out by hand; also a board
program), `size_sums_refused`, `size_sums_coverage`.
