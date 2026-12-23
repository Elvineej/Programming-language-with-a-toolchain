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

## Proofs

A condition may call your own functions. The compiler knows what such a
function gives from its body, so it can prove things about lists, trees and
other data of any size:

```elya
type List(a) { Nil, Cons(a, List(a)) }
fn len(xs: List(a)) -> Int { match xs { Nil -> 0  Cons(_, r) -> 1 + len(r) } }

fn append(xs: List(a), ys: List(a)) -> List(a) where len(result) == len(xs) + len(ys) {
  match xs { Nil -> ys  Cons(x, r) -> Cons(x, append(r, ys)) }
}
```

Leave out the `Cons(x, ..)` by mistake and this no longer compiles.

`gives` starts what a function promises when `result` is not in it. A
function that gives `Unit` can be there only for its promise, a proof. Here
is one by induction: the call of itself on the rest of the list says that
the rest is so.

```elya
fn append_nil(xs: List(a)) -> Unit where gives append(xs, Nil) == xs, ends {
  match xs { Nil -> Unit  Cons(_, r) -> append_nil(r) }
}
```

Call it where you need what it says. `ends` has the compiler check that the
function finishes, without which a proof may prove nothing by calling itself
for ever. Such a call is left out of the program that is built, so a proof
costs nothing when it runs.

In a condition, `==` on data means that the two are the same value.

The functions a condition can see into are those that perform nothing, have
no conditions of their own, and call themselves only on a part of what they
were given, or on a number less by one that a test keeps from going down for
ever. Of any other, only its promises are known.

## Functions that finish

`ends` may be said of any function. It is enough that each call of itself is
on a part of what it was given. Otherwise say what gets less, a whole number
that is never below 0 at such a call:

```elya
fn gcd(a: Int, b: Int) -> Int where a >= 0, b >= 0, ends(b) {
  if b == 0 { a } else { gcd(b, a % b) }
}
fn up(i: Int, n: Int) / {IO} -> Unit where ends(n - i) {
  if i < n { io.println(int.to_string(i))  up(i + 1, n) } else { Unit }
}
```

What it calls must say `ends` too, or be seen to finish. It cannot call a
`fn` it was given, handle effects or perform those of an `effect`. A function
that `ends` can still stop the program, by dividing by 0 say.

## When it is not known

The compiler reasons about whole numbers (`+`, `-`, comparisons, `*`, `/`
and `%` by a constant), truths, and the lengths of strings and arrays. When
it cannot see that a condition holds:

- test it with `if`, and say what happens otherwise;
- or put it in the calling function's own `where`, for its callers to know;
- or add a `result` condition to a function whose answer is used;
- or prove what is missing in a function of its own, and call it first.

A guard may also leave: after `if n == 0 { io.exit(1) } else { Unit }`, `n`
is known not to be 0.

A function with a condition can only be called, not passed on as a value.
A method cannot have one, nor can `main`. What an `extern` function's
`result` is said to be is believed.
