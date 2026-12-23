# Vectors: square roots, absolute values, a choice (design)

Date: 2026-12-23. Status: done. Builds on 2026-12-23-elya-vectors.

- **J1** `vector.sqrt(v)`, `vector.abs(v)`.
- **J2** `vector.where_less(a, b, x, y)`: `x`'s element where `a`'s is less
  than `b`'s, else `y`'s; `vector.where_equal` the same for equal. A NaN is
  neither, so it takes `y`'s. This is all a mask is used for, without a type
  of masks: `where_less(v, zero, zero, v)`, a count as a sum of ones.
- **J3** The square root is the processor's instruction on a host and in
  WebAssembly, for `float.sqrt` and the smaller floats' too, which called the
  runtime's bit-by-bit one; boards still do, an element at a time.
- **J4** The bits are the runtime's everywhere: a negative number's root is
  the positive NaN, a NaN is itself, quiet, a zero keeps its sign. It is
  `sqrt(|x|)` with the sign put back, then the NaN for a negative `x`. The
  plain `x < 0 ? NaN : sqrt(x)` was wrong at `-O2`: LLVM takes one NaN for
  another and makes it `sqrt(x)`, whose NaN is negative on x86.

24 million square roots: 6.18 s to 0.06.

## Checks

Against the runtime's, which was the compiler's before: 16 million random
`Float`s and 8 million random `Float32`s, zeros, infinities, NaNs and
subnormals; 3 million through an array, where clang makes vectors of the
loop; the vector's against the scalar's, 8 million and 6 million elements.
All at `-O2` and with `--quick`: every bit the same. Golden and board program
`vector_more`, its answers checked with Python and NumPy.
