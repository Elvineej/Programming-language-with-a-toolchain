# Vectors in registers between functions (design)

Date: 2026-12-23. Status: done. Builds on 2026-12-23-elya-vectors, whose V3
made an object of every vector bound or passed, and on
2026-12-23-elya-argument-area.

- **H1** A parameter of at most 64 bytes is passed as its value when every
  use of it in the function is an operand of a `vector.*` operation, an
  argument for such a parameter, or the function's result
  (`selfhost/vecregs.elya`). All are taken to be so at first, and those with
  another use are dropped until none is, so a loop's accumulator, passed only
  to itself, is one.
- **H2** A `let` of a vector operation is held as its value under the same
  condition, without the last case.
- **H3** A vector with any other use (stored, captured, given to a closure)
  stays one object, shared, as before: no program makes more objects for its
  stored vectors.
- **H4** A value goes through the argument area, whatever its place: a vector
  can take more registers than win64 has for a guaranteed tail call.
- **H5** A function used as a value takes objects; its wrapper loads them.
- **H6** Results are objects still. An effectful function's parameters too.

A loop of `v *. w +. c` on `Vector(Float, 4)`: 15.7 ns a step to 2.5. A dot
product of two arrays of 4,096 Floats with a `Vector(Float, 8)` accumulator,
50,000 times: 0.67 s to 0.06.

## Checks

Golden program `vector_registers`, recorded by the compiler before, also with
a collection at every allocation; `vectors` on the boards.
