# Vectors: `Vector(T, N)` on SIMD (design)

Date: 2026-12-23. Status: done (phase 5: `Vector(T, N)` and SIMD's first
slice). Builds on 2026-12-23-elya-const-generics.

- **V1, the type.** `Vector(a, n: Int)`, built in: `Float` or `Float32`
  elements, 1 to 64. Duplicable, not data (no `==`, no `with any`), like
  Float32. A wrong element or size is E0400 where it is written or used; in
  a generic function, where only the monomorphiser knows, the build refuses
  by name. A program can no longer declare a type named `Vector` (E0211).
- **V2, the representation.** A heap object, the string's tag (traced
  nowhere) then the elements packed. In LLVM an operation is on `<n x
  double>` or `<n x float>`; LLVM splits it into what the processor has, so
  every target works, the boards' without floating point too.
- **V3, no boxing inside an expression.** An operand that is itself a
  `vector.*` operation (which the operators become) gives its value in a
  register; only a vector that is bound, passed, returned or stored in
  another value is allocated. A register holds no pointer, so the collector
  has nothing to know about it.
- **V4, the sum.** An even count's halves are added, then the sum of that;
  an odd count's last element is added to the sum of the others. Fixed, so
  the same bits everywhere, and wide on SIMD. `min` and `max` are `a < b ?
  a : b` and `a > b ? a : b`.
- **V5, arrays.** `vector.load` and `vector.store` are one move, on the
  packed elements of `Array(Float)` and `Array(Float32)`; the bounds check
  is in line. `load` reads its array as `array.get` does (it is lent),
  `store` takes and gives it as `array.set` does.
- **V6, operators.** `+.`, `-.`, `*.`, `/.` and unary `-.` when the left
  operand is known to be a vector, as for the small floats
  (2026-12-15-elya-small-float-operators). No comparisons.

## Checks

Golden programs `vectors` (also a board program), `vectors_held`,
`vectors_refused`, `vectors_any`, `vectors_load_range`,
`vectors_index_range`; the build's refusal in the command-line test
`sizes`. `vectors` with a collection at every allocation
(`ELYA_GC_STRESS=1`) prints the same. A dot product of two arrays of 4,096
Floats, 50,000 times: 2,065 ms one at a time, 549 ms with `Vector(Float,
8)`; one pass of each gives the bits a separate Python computation of the
same orders gives.

## Not done

`Int` elements (their overflow must stop the program), masks, `sqrt` (the
language's is the runtime's), vectors to C. (Vectors passed between functions
without an allocation: 2026-12-23-elya-vector-registers.)
