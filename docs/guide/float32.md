# Smaller floats

`Float` is a 64-bit float. `Float32` is a 32-bit one, half the size, as
graphics, GPUs and large arrays of numbers often want.

A `Float32` is made from a `Float` (rounded to the nearest single) or from
its 32 bits, and turned back into a `Float` exactly:

```elya
pub fn main() {
  let a = float32.of_float(0.1)
  let b = float32.of_float(0.2)
  let c = float32.add(a, b)
  io.println(float32.to_string(c))
  io.println(float.to_string(float32.to_float(c)))
  io.println(int.to_string(float32.to_bits(c)))
}
```

```
0.3
0.30000001192092896
1050253722
```

`float32.to_string` writes the shortest decimal that reads back as the same
single, so `0.3` here: in single precision, 0.1 + 0.2 is the single nearest
0.3. Widened to a `Float` it is exactly 0.30000001192092896.

The operations are functions: `float32.add`, `sub`, `mul`, `div`, `sqrt`,
`neg`, `to_string`, and the comparisons `lt`, `le` and `eq`. A `Float32` cannot be
compared with `==` (its bits are not its value: a NaN is never equal to
itself, and 0 equals -0); use `float32.eq`.

An extern function may take or give a `Float32`, as C's `float`:

```elya
extern fn sqrtf(x: Float32) -> Float32
```

## Half and bfloat16

`Float16` (IEEE half precision) and `BFloat16` (a float's range at a third
of its precision, common in machine learning) work the same way, through
`float16.*` and `bfloat16.*`: `of_float`, `to_float`, `of_bits`,
`to_bits`, `add`, `sub`, `mul`, `div`, `sqrt`, `neg`, `lt`, `le`, `eq` and
`to_string`.

```elya
pub fn main() {
  let x = float16.of_float(65519.0)
  io.println(float16.to_string(x))
  io.println(float16.to_string(float16.of_float(65520.0)))
  io.println(bfloat16.to_string(bfloat16.of_float(1.0e10)))
}
```

```
65500.0
inf
10000000000.0
```

## Arrays

An `Array(Float32)` holds its elements packed, 4 bytes each, half an
`Array(Float)`'s memory; an `Array(Float16)` or `Array(BFloat16)` 2 bytes
each. They are used like any array (`array.push`, `get`, `set`, `length`),
and an `Array(Float32)` goes to C as a `float *` (see the
[C guide](c.md#6-arrays)).

## Operators

The float operators work on a Float32, a Float16 and a BFloat16 too:
`+.`, `-.`, `*.`, `/.`, unary `-.`, and the comparisons `<.`, `<=.`, `>.`,
`>=.`. They give the same results as the types' functions (`float32.add`
and the rest), correctly rounded to the type.

```elya
fn norm(x: Float32, y: Float32) -> Float32 { float32.sqrt(x *. x +. y *. y) }
```

The operator takes its type from its left operand, when that is already
known to be one of these: a parameter or a value with its type written
does. Otherwise, as before, the operator is a Float's. The two sides must
be the same type; `float32.of_float(1.0) +. 2.0` is a type error (write
`float32.of_float(2.0)`). `==` is still refused on these types (use
`float32.eq`).

## Float128

A `Float128` is IEEE binary128: 113 bits of precision (about 34 decimal
digits) and exponents up to ±16,383. It is computed in software by Elya's
runtime, the same bits on every platform, each operation correctly
rounded. It is slower than `Float`, and each value lives on the heap.

It has the operators (`+.`, `-.`, `*.`, `/.`, unary `-.`, `<.`, `<=.`, `>.`,
`>=.`) and `float128.add`, `sub`, `mul`, `div`, `sqrt`, `neg`, `lt`, `le`,
`eq`, `of_float`, `to_float`, `of_int` and `to_string` (the shortest digits
that read back). Its 128 bits do not fit an `Int`: `float128.high` and
`float128.low` give the two halves (the sign and exponent are in `high`),
and `float128.of_halves(high, low)` makes one from them.

```elya
fn third() -> Float128 { float128.div(float128.of_int(1), float128.of_int(3)) }

pub fn main() {
  io.println(float128.to_string(third()))
  io.println(float128.to_string(float128.sqrt(float128.of_int(2))))
}
```

```
0.3333333333333333333333333333333333
1.414213562373095048801688724209698
```

On the 32-bit boards (Cortex-M3, RISC-V) a program using it stops with
"Float128 is not available on this target".

