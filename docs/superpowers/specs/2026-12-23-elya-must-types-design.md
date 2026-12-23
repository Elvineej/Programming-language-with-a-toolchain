# Types that must be used (design)

Date: 2026-12-23. Status: done (phase 5, linear types).

`linear type` is affine: at most once. `must type` is linear and at least
once.

- **M1, declaration.** `must type T { .. }`: a linear type, and the
  parser's `must$T` records it, as `size$` does a size. `must` is a word
  only before `type` at the top level.
- **M2, its own pass.** `must_check`, after inference and the affine pass
  found no error, and only when a program declares a must type: others pay
  nothing. It walks each function over the resolved types by span, with the
  bindings in scope and what each still holds.
- **M3, use.** A name read as a value uses it (the affine pass has already
  refused a second use). At the end of a scope nothing may be held (E0442).
  The paths of an `if`, a `match`, `&&` and `||` must use the same; a path
  that ends in `io.exit` need use nothing. A dropped statement, `_`, `==`
  and a temporary only borrowed drop a value.
- **M4, effects.** At a call whose row has an effect other than IO, or a row
  variable, everything held may be lost (E0443), unless a `handle` inside
  its scope handles that effect and the value is used after it. A closure
  may not run and a clause may run any number of times: neither may use a
  value from outside.
- **M5, generic functions.** The same walk on type variables notes which a
  function drops, and where, to a fixed point over the program; each use of
  a function is checked at its types. A loss at the function's own row
  variable counts only where that row has an effect, so `map(files, close)`
  is allowed. A class method takes its default's notes. An array's elements
  were already never linear (E0437).

Conservative: a handler that always resumes is not told from one that may
not, and `_` in an arm that only covers other constructors is refused.

## Checks

Golden programs `must_types` (also a board program), `must_types_lost` (22
ways), `must_types_effects`, `must_types_classes`, `must_types_twice`; the
command-line test `must_types` (another module's). The checker's own state
(`St`, `R`) declared `must` in a copy of the compiler: two findings in the
whole of it, both true (a state dropped as a pass ends), in 6.9 s against
4.0.
