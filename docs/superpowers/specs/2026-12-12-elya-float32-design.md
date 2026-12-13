# Float32

Status: built, in the compiler in Elya only (Rust's compiler is frozen; spec
2026-12-12-elya-extern-functions X5). The long roadmap's language basics:
single precision for graphics, GPUs and large numeric arrays.

## F1. The type

`Float32` is a base type (the checker's `TB(6)`), written in annotations
like `Float`. A value is a word holding the 32 bits, zero-extended, as a
`Float` is a word holding its 64; data holding one stores the word and the
collector skips it. There is no literal: a Float32 is made from a Float or
from bits.

## F2. The operations (`float32.*`, pure)

- `of_float(Float) -> Float32`: rounded to nearest, ties to even (overflow
  to an infinity, underflow to a subnormal or zero);
- `to_float(Float32) -> Float`: exact;
- `of_bits(Int) -> Float32` (the low 32 bits), `to_bits(Float32) -> Int`
  (0 to 2^32 - 1);
- `add`, `sub`, `mul`, `div`: IEEE single, rounded to nearest;
- `sqrt`: correctly rounded, through the runtime's correctly rounded double
  square root and one rounding to single (a double holds more than twice a
  single's bits plus two, so the double rounding is harmless), so a board
  needs no `sqrtf`;
- `neg`: the sign bit flipped (so `neg(0)` is -0);
- `lt`, `le`, `eq`: IEEE comparisons (false with a NaN; 0 equals -0).

The back end makes the word a `float` for each operation and zero-extends
its result's bits; a board's soft floats come from libgcc (`__addsf3`,
`__truncdfsf2`, ...), already linked.

## F3. No `==`

`==` compares data structurally, and a Float32's bits are not its value
(NaN, -0): `==` and `!=` refuse a Float32, and data holding one (E0436,
"compare them with `float32.eq`").

## F4. With C

An extern function's parameter or result may be a Float32: C's `float`.

## F5. Text

`float32.to_string`: the shortest decimal that reads back as the same
single, the nearest such when several are as short, ties up (as Rust's and
`float.to_string`'s), written as `float.to_string` writes a Float (a point
always, plain notation, `nan`, `inf`, `-inf`). The runtime's Ryu-style
search (`float_fmt.c`) now takes the value's own neighbours: the double
path calls the same search unchanged (`fmt_shortest`), the single path
(`elya_fmt_f32`) gives it the single's grid. Checked in C against glibc's
`strtof` and `%.*e`: every subnormal, every power of two and its three
neighbours each side, and every third positive single (713 million): each
reads back, none is longer than needed, and each is the nearest of its
length but at exact ties (1.4 million, taken upward).

Not yet: arithmetic operators (`+.` on Float32) wait for a decision on
operator overloading (type classes, later on the roadmap); `parse`.

## Tests

- `tests/golden/elya-only/float32_ops.elya`: rounding (ties to even both
  ways, overflow, underflow to subnormal and zero), every operation, NaN,
  infinities, -0, the comparisons with NaN, the high bits `of_bits` drops;
  checked against Python's single-precision rounding.
- `tests/golden/elya-only/float32_no_equality.elya`: E0436 for a Float32
  and for data holding one.
- `tests/cli/extern_link.sh`: a C function on `float` (a golden program
  calling `sqrtf` and `fabsf` failed to link on Windows, where the C
  library makes them inline functions of its header, not symbols).
- `tests/golden/elya-only/float32_text.elya`: `to_string`, against the
  double's text: 0.1, 0.1 + 0.2 (`0.3` in single), 1/3, 2^24 and 2^24 + 1,
  1e20, the largest single, the smallest subnormal and normal, a tie, the
  infinities and NaN.
- `tests/boards/elya-only/float32.elya` and `float32_text.elya` on both boards' soft
  floats.
