# Elya: Float128

Date: 2026-12-19. Roadmap: group 1's last float, "Float128: extended-precision
computation".

## F1 The type

`Float128`, base type 9, is IEEE 754 binary128: a sign, 15 exponent bits,
112 fraction bits (113 of precision, about 34 decimal digits). Like the other
small floats it is not data: `==` is refused (E0436), `float128.eq` compares.

## F2 A heap value

128 bits do not fit Elya's word, so a value is a pointer to a heap object of
three words, `[tag][low][high]`; the tag is the string's, so the collector
traces nothing in it (it sizes objects by their slot). Every operation makes
a fresh object; an array of them is an array of pointers, traced.

## F3 In software

`runtime/float128.c` does every operation with `unsigned __int128`, no
library: add and subtract (aligned with a sticky bit), multiply (113 by 113
bits into 256), divide (bit by bit), square root (digit by digit on a 250-bit
radicand), conversions from Float (exact) and Int, to Float (rounded through
the double's subnormals), comparisons (NaN unordered). Each rounds once, to
nearest, ties to even, subnormals included, so a Windows build (whose C
library has no binary128) gives Linux's bits. Without `unsigned __int128`
(the 32-bit boards) each operation stops by name.

## F4 Builtins

`float128.add`, `sub`, `mul`, `div`, `sqrt`, `neg`, `lt`, `le`, `eq`,
`of_float`, `to_float`, `of_int`, `to_string`; `high` and `low` (the two
64-bit halves, the sign and exponent in `high`) and `of_halves(high, low)`
in place of `of_bits` and `to_bits`. The float operators work on it as on
the other small floats (spec 2026-12-15-elya-small-float-operators).

## F5 Text

`to_string` writes the shortest digits that read back as the value, by the
search `float_fmt.c` uses for a double, on exact big integers (the value's
neighbours' midpoints, scaled by a power of 5 or of 2), and lays them out as
`float.to_string` does (a point, no exponent, `.0` when whole; `nan`,
`inf`). Its work space is static: no allocator below the runtime's heap.

## F6 Checks

- `scripts/float128.sh` (in CI on Linux): `tests/float128/oracle.c` compiles
  the runtime's file with GCC and compares, over random values of every kind
  (subnormals, the extremes, infinities, zeros, near one), every operation's
  bits with `__float128`'s (libgcc's soft-fp, correctly rounded), and reads
  each text back with libquadmath's `strtoflt128`, checking one digit fewer
  does not read back. Two million cases and twenty thousand texts agreed.
  Negative control: rounding ties up instead of to even makes additions
  differ.
- `tests/golden/elya-only/float128.elya`: 1/3, the square root of 2 and the
  harmonic number H(100000) to 34 digits, the operators, comparisons,
  halves, the largest finite value; `float128_no_equality.elya`: `==`
  refused.
