# Making code while compiling

Some of what a program needs is known before it runs: the power in `x^5`, a table, a pattern to
look for, a formula in a file format. `code.of` and `code.splice` let you write a function that uses
what is known to make the code for the rest. That function runs while the program is compiled, and is
gone when the program runs.

```elya
fn power(n: Int, x: Code(Int)) -> Code(Int) {
  if n == 0 { code.of(1) } else { code.of(code.splice(x) * code.splice(power(n - 1, x))) }
}
fn fifth(y: Int) -> Int { code.splice(power(5, code.of(y))) }
```

`fifth` is compiled as `y * (y * (y * (y * (y * 1))))`: no loop, no `n`.

- `code.of(e)` is `e` as code. It is not run. Its type is `Code(Int)` when `e` is an `Int`.
- `code.splice(c)` puts the code `c` where it is written. Inside a `code.of` that builds larger code;
  anywhere else, `c` is worked out while compiling.

## A table

What a function works out while compiling can be put in the program as it is:

```elya
let ps = code.splice({ let ps = primes(1000, 2, Nil)  code.of(ps) })
```

The program has the list, and never looks for a prime. Numbers, `Bool`, text and your own types can go
from one stage to the next like this. A function can only by its name.

## An interpreter becomes a compiler

This is where it pays most. Given an interpreter for a small language, write `Code` where a value is
only known later:

```elya
type Ex { Num(Int), X, Add(Ex, Ex), Mul(Ex, Ex) }
fn compile(e: Ex, x: Code(Int)) -> Code(Int) {
  match e {
    Num(n) -> code.of(n)
    X -> x
    Add(a, b) -> code.of(code.splice(compile(a, x)) + code.splice(compile(b, x)))
    Mul(a, b) -> code.of(code.splice(compile(a, x)) * code.splice(compile(b, x)))
  }
}
fn poly(x: Int) -> Int { code.splice(compile(Add(Mul(Num(3), Mul(X, X)), Add(X, Num(7))), code.of(x))) }
```

`poly` is `3 * (x * x) + (x + 7)`. Fifty million of them take 37 ms; the plain interpreter takes 2,476.

## What to know

- What is in `code.splice` cannot use a value of the running program, only its code: `power(5, code.of(y))`,
  not `power(y, ..)` (E0449).
- The types are checked before any code is made, so code that is made always has the type it says. Names
  in it never clash with yours.
- Code put in two places is run in both. To run it once, name it in the code:
  `code.of({ let h = code.splice(half)  h * h })`.
- What runs while compiling must be pure, and may use numbers, text, your types and functions, but not
  arrays. If it overflows, divides by zero or takes more than 100 million steps, the build stops and
  says so.
- For a single value, a [constant](constants.md) is simpler.
