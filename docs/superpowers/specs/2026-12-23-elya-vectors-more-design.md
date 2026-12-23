# Vectors of Int, vectors and C, --native (design)

Date: 2026-12-23. Status: done (SIMD). After spec 2026-12-23-elya-vectors.

- **I1.** `Vector(Int, n)` with `+ - * / %`, `-v` and the `vector.*` functions
  but `sqrt`. `+` on a vector of Floats and `+.` on one of Ints are type errors.
- **I2, checked as Int is.** `+` and `-` add at once and stop when the sign of
  `(x ^ r) & (y ^ r)`, or `(x ^ y) & (x ^ r)`, is set in any element. `*`, `/`,
  `%` go by the scalar code, element by element. `sum` checks each addition.
- **I3, C.** A parameter is a pointer to the elements, not the vector by value:
  how C passes one by value depends on the processor's features it is compiled
  for. A result is written through a last pointer. What C reads is a root
  while the result's object is made.
- **I4, `--native`.** `-march=native`. The checks of I2 cost what two elements
  a register save, so on the plain x86-64 build a sum of Ints gains little;
  with four or eight a register it takes a third of the time of one by one
  (155 ms against 415 to 504).

## Checks

Golden `int_vectors` (also a board program), `int_vectors_overflow`,
`int_vectors_refused`; CLI `extern_vectors`, collected at every allocation too
(it caught I3's roots), and `native`. 858 pairs of values at the edges of Int,
a vector's element against `Int`'s own operator: none differ.
