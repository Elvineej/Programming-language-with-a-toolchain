# Number types in the library (design)

Date: 2026-12-24. Status: done (phase 7: BigInt, Rational, Complex, Interval, Dual).

- **N1, modules, not builtins.** Five files in `std/`, pure Elya. A program that
  imports none has nothing of them.
- **N2, BigInt**: a sign and a list of digits in base 10^9, lowest first, no zero at
  the high end, no minus on zero. A list, as an array can be used once only and a
  number many times. Karatsuba over 48 digits; division by Knuth's algorithm D.
  Base 10^9 as text in and out is then in proportion to the length.
- **N3, Rational**: lowest terms, the lower number above zero, so equal ones are
  written the same. `to_float` rounds once, to even, subnormals too.
- **N4, Interval**: each end one Float further out than the rounded result, two for
  `exp` and `log`, whose errors are under one.
- **N5, what has no answer** stops the program as the same does for Int: a division
  by zero, an overflow in `to_int`.
- **N6, Complex**: Smith's division; `log` by `log1p` near distance 1.

Tried: 108,000 random operations against Python's integers, fractions, 60-digit
decimals and `cmath`: one fault found (`complex.log` near distance 1), mended. Broken
on purpose in three places, the comparison finds each.

BigFloat: spec 2026-12-24-elya-bigfloat.

Not here: operators for these types; division faster than the square of
the length. Digits in an array would be several times as fast.
