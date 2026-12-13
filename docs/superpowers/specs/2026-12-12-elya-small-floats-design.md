# Float16 and BFloat16

Status: built, in the compiler in Elya only. The long roadmap's "other
float sizes" (Float128 waits: it needs arithmetic of its own, not a
double's).

## S1. The types

`Float16` (IEEE half: 5 exponent bits, 10 fraction bits) and `BFloat16`
(8 and 7: a float's range at a third of its precision, for neural
networks) are base types (`TB(7)`, `TB(8)`), each a word holding its 16
bits. No literals, no `==` (E0436, as Float32: "compare them with
`float16.eq`"), no extern functions yet (C's `_Float16` is not on every
system's ABI).

## S2. The operations

`float16.*` and `bfloat16.*`, pure, the same set as `float32.*`:
`of_float` (to nearest, ties to even; overflow to an infinity, underflow
to a subnormal or zero), `to_float` (exact), `of_bits` (the low 16 bits),
`to_bits`, `add`, `sub`, `mul`, `div`, `sqrt` (each the double's, rounded
once: correctly rounded, since a double holds more than twice their bits
plus two), `neg` (the sign bit), `lt`, `le`, `eq`, `to_string`.

The conversions are the runtime's, in integers alone (`small_of_f64`,
`f64_of_small`), not the C compiler's half support, so a host, a board and
every C library agree bit for bit.

## S3. Text

`to_string`: the shortest decimal that reads back as the same value, by
the runtime's Ryu-style search given the format's grid (`elya_fmt_small`
in `float_fmt.c`), written as `float.to_string` writes a Float.

## Checked

In C against Python: every one of the 65,536 halves and 65,536 bfloat16s
widened exactly and its text read back to itself; 275,231 doubles rounded
to both (random bits, ranges around each format's limits and subnormals,
every half and every midpoint between neighbouring halves) equal to
Python's `struct` half rounding and an exact rational rounding to
bfloat16.

## Tests

`tests/golden/elya-only/small_floats.elya` (rounding at both formats'
edges, ties, overflow, underflow, -0, infinities, NaN, every operation,
the high bits `of_bits` drops) and the same on both boards
(`tests/boards/elya-only/small_floats.elya`).
