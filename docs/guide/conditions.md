# Conditions

A type says what kind of value a function takes. A condition says which
ones, and the compiler makes sure of it before the program runs.

```elya
fn at(borrow xs: Array(a), i: Int) -> a where i >= 0, i < array.length(xs) {
  array.get(xs, i)
}
```

Every call of `at` must be one where both are known to hold:

```elya
fn second(borrow xs: Array(Int)) -> Int {
  if array.length(xs) > 1 { at(xs, 1) } else { 0 }
}
```

Without the `if`, this is an error (E0447) that shows the call and the
condition. What is known at a call comes from the `if`s and `match` arms
around it, from what values were made of, and from the conditions of the
function it is in.

## What a function gives

A condition that names `result` is a promise, checked at every way out of
the function and known after every call of it:

```elya
fn max(a: Int, b: Int) -> Int where result >= a, result >= b {
  if a > b { a } else { b }
}
```

## Constructors

```elya
type Range { Range(lo: Int, hi: Int) where lo <= hi }

fn width(r: Range) -> Int where result >= 0 {
  match r { Range(lo, hi) -> hi - lo }
}
```

No `Range` can be made the wrong way round, so whoever takes one apart
knows that it is not.

## When it is not known

The compiler reasons about whole numbers (`+`, `-`, comparisons, `*`, `/`
and `%` by a constant), truths, and the lengths of strings and arrays. When
it cannot see that a condition holds:

- test it with `if`, and say what happens otherwise;
- or put it in the calling function's own `where`, for its callers to know;
- or add a `result` condition to a function whose answer is used.

A guard may also leave: after `if n == 0 { io.exit(1) } else { Unit }`, `n`
is known not to be 0.

A function with a condition can only be called, not passed on as a value.
A method cannot have one, nor can `main`. What an `extern` function's
`result` is said to be is believed.
