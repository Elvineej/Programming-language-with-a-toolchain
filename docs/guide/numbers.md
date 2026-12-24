# More kinds of numbers

`Int` holds whole numbers up to about 9 quintillion, and `Float` about 16 digits. Six modules, written
in Elya, are for when that is not what you need. Import the ones you use:

| Module | For |
|---|---|
| `elya/bigint` | whole numbers of any size |
| `elya/rational` | fractions, exactly |
| `elya/bigfloat` | decimals with as many digits as you ask for |
| `elya/complex` | complex numbers |
| `elya/interval` | a range the exact answer is surely in |
| `elya/dual` | a value together with its rate of change |

Their functions are pure and are called by the module's name.

## Whole numbers of any size

```elya
import elya/bigint

fn fact(n: Int) -> BigInt {
  if n == 0 { bigint.one() } else { bigint.mul(bigint.of_int(n), fact(n - 1)) }
}
pub fn main() { io.println(bigint.to_string(fact(40))) }
// 815915283247897734345611269596115894272000000000
```

- Making one: `of_int`, `parse("123…")`, `of_float`. `is_number(s)` says whether `parse` can read a text.
- Counting: `add`, `sub`, `mul`, `div`, `rem`, `div_rem`, `pow`, `pow_mod`, `gcd`, `isqrt`, `neg`, `abs`.
  `div` and `rem` round as `/` and `%` do.
- Comparing: `compare` gives -1, 0 or 1; `equal`, `min`, `max`, `sign`, `is_zero`.
- By powers of ten: `shift10(a, k)`, `digit_count`, `zeros_at_end`.
- Going back: `to_string`, `to_float`, and `to_int`, which stops the program if the number does not fit
  (`fits_int` asks first).

## Fractions

```elya
import elya/rational

let a = rational.add(rational.of_ints(1, 10), rational.of_ints(2, 10))
io.println(rational.to_string(a))                    // 3/10, exactly
io.println(float.to_string(rational.to_float(a)))    // 0.3
```

They are kept in lowest terms. `of_float(0.1)` shows what a `Float` really is:
`3602879701896397/36028797018963968`.

## Decimals with many digits

```elya
import elya/bigfloat

io.println(bigfloat.to_string(bigfloat.pi(50)))
// 3.1415926535897932384626433832795028841971693993751
let a = bigfloat.add(bigfloat.parse("0.1"), bigfloat.parse("0.2"))    // 0.3, exactly
let b = bigfloat.sqrt(bigfloat.of_int(2), 40)                          // 40 digits
```

- Exact: `add`, `sub`, `mul`, `powi`, `parse`, `of_float`.
- To as many digits as you say, the last one rounded right: `div`, `sqrt`, `exp`, `log`, `sin`, `cos`,
  `atan`, `pi`, `round`.
- As sums and products are exact, they grow. In a long calculation, `round` now and then. Adding a very
  large number to a very small one keeps every digit between them.

## Complex numbers

```elya
import elya/complex

let z = complex.of(3.0, 4.0)
io.println(float.to_string(complex.abs(z)))          // 5.0
io.println(complex.to_string(complex.mul(z, complex.i())))   // -4.0+3.0i
```

There are also `div`, `powi`, `pow`, `exp`, `log`, `sqrt`, `sin`, `cos`, `tan`, `conj`, `arg` and `polar`.

## Intervals

Every operation rounds the low end down and the high end up, so rounding can never push the exact answer
outside.

```elya
import elya/interval

let x = interval.around(0.1)
let sum = interval.add(x, interval.add(x, x))
interval.contains(sum, 0.3)      // True
interval.width(sum)              // how far off it can be
```

## Dual numbers

`dual.slope(f, x)` is the derivative of `f` at `x`. For an ordinary function of `Float`,
[`float.derivative`](derivatives.md) is simpler; dual numbers are for when you want the value and its
rate in your own data.

## What to know

- A big number is a list of digits, nine at a time. 20,000 factorial, 77,338 digits, takes about a
  quarter of a second; a million digits takes seconds.
- The operators `+` and `*` are for `Int`; these types use the functions.
- Each module's type (`BigInt`, `BigFloat`, `Rational`, `Complex`, `Interval`, `Dual`) takes that name in a program
  that imports it.
