# Parameters that are generic functions (design)

Date: 2026-12-23. Status: done (rank-N types' first slice: rank 2, by copies).

```elya
fn both(f: forall a. fn(List(a)) -> Int, xs: List(Int), ys: List(String)) -> Int { f(xs) + f(ys) }
```

- **R1, syntax.** `forall a b. fn(..) -> ..`, the type of a top-level
  function's parameter. `forall` is not reserved: it is one before a
  lowercase name in a type. Anywhere else such a type is E0445, as is one
  that is not a function's.
- **R2, in the body** the parameter is a scheme over its names, so each use
  is at its own types. Other type and effect variables of its type are the
  function's own, one for each call of the function.
- **R3, an argument** is a top-level function's name, another such
  parameter, or a `fn` that uses no local name; else E0445. It is checked at
  types of which nothing is known (`$s.<n>.a`, shown as `a`), so one that
  works only at `Int`, or needs a class of `a`, is an error there. If such a
  type gets into a type outside the `forall`, that is E0445 too.
- **R4** A function with such a parameter can only be called: its name as a
  value is E0445.
- **R5, the back end.** `selfhost/rank.elya`, before monomorphization:
  a copy of the function for each function given, the parameter replaced by
  its name; a `fn` given becomes a top-level function, one for each place it
  is written and each function its own such parameters are there. What is
  left is ordinary generic functions, so a call through the parameter is a
  direct one.
- **R6, effects.** In a copy the effect variable of the parameter's type is
  the effects given at the call. A pure function given where they are not
  none is bound to a name first, and so adapted as any value is.
- **R7** More than 1,000 copies: the build refuses, naming the function. One
  that calls itself with a new `fn` made of its parameter asks for ever more.

Not yet: such types in data (`T(forall a. ..)`), results and `fn` parameters;
arguments that capture; `where` in a `forall`.

## Checks

Golden programs `rank_n`, `rank_n_effects` (their results also worked out by
hand) and `rank_n_refused` (each error); command-line test `rank_n` (across
files, and R7).
