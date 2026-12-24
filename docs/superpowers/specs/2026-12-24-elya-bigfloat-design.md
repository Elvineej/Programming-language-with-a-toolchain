# Decimals of any length (design)

Date: 2026-12-24. Status: done (phase 7).

- **B1, decimal.** `BigFloat` is a BigInt times a power of ten, no zero at the end:
  what is typed is what is kept, text in and out is cheap, and BigInt's base is a
  power of ten, so moving the point is too.
- **B2, exact where it can be.** `add`, `sub`, `mul`, `powi` round nothing. The rest
  take a number of digits. There is no precision set somewhere else.
- **B3, the nearest number**, halfway to even. `div` and `sqrt` know whether anything
  was left over. The others are worked out with ten digits more than asked, and again
  with half as many more while the error could change the last digit. That ends, as
  `exp`, `log`, `sin`, `cos` and `atan` of a decimal are never exact but at the points
  answered first (0, and 1 for `log`).
- **B4, how.** pi and log 10 by Machin-like sums; `exp` by halving and squaring back,
  `log` and `atan` by square roots until the series is short, `sin` and `cos` after
  taking quarter turns away.
- **B5, no negative zero, no infinity, no NaN**: as with BigInt, what has no answer
  stops the program.

`bigint.isqrt` starts from the root of the first half of the digits: 1,000 digits of
the root of 2 in 4 ms, 39 before.

Tried: 125,000 random operations against mpmath and Python's decimal, no difference;
with the second try of B3 left out, 249 in 15,000 are wrong. A thousand digits: pi 6 ms,
`exp` 22, `sin` 31, `log` 105, `atan` 141.
