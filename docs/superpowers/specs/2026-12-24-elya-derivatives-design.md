# Derivatives made by the compiler (design)

Date: 2026-12-23. Status: done, forward mode (compiler-level differentiation).

`float.derivative(f, x)`, `f` a pure `fn(Float) -> Float`.

- **D1, by copies.** After monomorphization (`selfhost/derive.elya`, before
  rows), `f` gets a copy in which a Float is `Dual$(value, slope)`; so does
  every function it reaches (`g$d`) and every type with a Float in it (`T$d`).
  A program without a derivative pays one look at its Core.
- **D2, rules.** `+. -. *. /.`, `float.sqrt` and the functions of `elya/math`
  have theirs, on the value the function itself gives, so the value part is
  the plain function's, bit for bit. Comparisons read the values. Any other
  function has no rule but its body. A maths function that gives a Float and
  has no rule is refused, never followed into its bit tricks.
- **D3, what `f` uses from outside** does not move: it is lifted once, outside
  (`$lift.`). Not an array nor a function with a Float in its type.
- **D4, nested.** The inmost derivative is made first; the copies are Core like
  any other and are copied themselves. Slopes of different variables are
  different fields, so they cannot be mixed up.
- **D5, refused by name** when it is built: a function value, bits, small
  floats, vectors, C, `==` on values with Floats.

Reverse mode is `float.gradient` (spec 2026-12-24-elya-gradients). Not yet: refusals from
`elya check`, small floats and vectors.

## Checks

Golden `derivatives` (also a board program; worked out by hand),
`derivatives_named`, `derivatives_math` (97 slopes against a central
difference), CLI `derivative_refused`.
