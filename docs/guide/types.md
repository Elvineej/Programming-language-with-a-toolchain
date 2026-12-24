# Types and data

Elya is statically typed: every expression has a type, and the checker
makes sure that values are used according to their types before the
program runs. Types are often inferred, so not every binding needs
an annotation.

There are primitive values, types built by the programmer, functions
that are themselves values, and linear collections that can be
updated without making copies.

Every program below is a complete file in [`types/`](types/). Run one
from the repository root with

```sh
elya run docs/guide/types/01_primitives.elya
```

or `elya run docs/guide/types/01_primitives.elya` with the `elya` binary.

The output shown is what the program prints. `elya run --value` also
prints the value returned by `main`.

## 1. Primitive types and builtin modules

`Int` is a signed 64-bit integer, `Float` is an IEEE-754 double,
`Bool` has the values `True` and `False`, and `String` holds UTF-8
text. `Unit` has one value, also written `Unit`, and is used where
there is no interesting answer.

An annotation such as `let n: Int = 42` gives a binding's type.
Without the annotation the checker infers it from the expression.

[`01_primitives.elya`](types/01_primitives.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn main() {
  let n: Int = 6 * 7
  let f: Float = float.parse("2.5") +. float.of_int(1)
  let ready: Bool = n == 42 && f >. 3.0
  let s: String = "héllo"

  io.println(int.to_string(n))
  io.println(float.to_string(f))
  io.println(if ready { "ready" } else { "not ready" })
  io.println(int.to_string(string.length(s)))
  io.println(int.to_string(string.byte_at(s, 1)))
  io.println(string.slice(s, 1, 3))
  io.println(float.to_string(float.of_bits(float.to_bits(1.5))))
  io.println(int.to_string(float.round(f)))
}
```

Output:

```text
42
3.5
ready
6
195
é
1.5
4
```

Integer arithmetic uses `+`, `-`, `*`, `/` and `%`. Overflow and
division by zero stop the program. Float arithmetic uses `+.`,
`-.`, `*.` and `/.`; its ordered comparisons are `<.`, `<=.`,
`>.` and `>=.`. There is no implicit conversion between `Int`
and `Float`.

`&&`, `||` and `!` work on booleans. `&&` and `||` short-circuit.
An `if` has an `else` and produces a value.

Strings concatenate with `<>`. String indices and lengths count
bytes, not characters: the `é` above occupies two UTF-8 bytes.

The primitive data builtins are already in scope, without imports:

| Builtin | Meaning |
|---------|---------|
| `int.to_string(n)` | An integer's decimal text. |
| `int.wrapping_add(a, b)` | Addition modulo 2 to the power 64. |
| `int.wrapping_sub(a, b)` | Subtraction with wrapping. |
| `int.wrapping_mul(a, b)` | Multiplication with wrapping. |
| `int.and(a, b)` | Bitwise AND. |
| `int.or(a, b)` | Bitwise OR. |
| `int.xor(a, b)` | Bitwise exclusive OR. |
| `int.shl(a, b)` | Left shift. |
| `int.shr(a, b)` | Arithmetic right shift. |
| `int.ushr(a, b)` | Logical right shift. |
| `float.to_string(x)` | A float's text. |
| `float.of_int(n)` | The nearest representable float to an integer. |
| `float.truncate(x)` | An integer, rounded towards zero. |
| `float.round(x)` | The nearest integer, halves away from zero. |
| `float.parse(s)` | Decimal text to a float. |
| `float.to_bits(x)` | The float's bits as a signed `Int`. |
| `float.of_bits(n)` | The float with those exact bits. |
| `string.length(s)` | The number of bytes. |
| `string.byte_at(s, i)` | The byte at index `i`, as an `Int`. |
| `string.slice(s, from, to)` | The bytes from `from` up to, but not including, `to`. |

A shift amount must be between 0 and 63. A string index must be
in range, and a slice must not split a UTF-8 character.
`float.truncate` and `float.round` fail on NaN or a result outside
`Int`'s range. `float.parse` fails on invalid numeric text.
These failures are not effects.

`elya/fail` does the same for rules of your own:

```elya
import elya/fail

fn half(n: Int) -> Int {
  fail.unless(n % 2 == 0, "half: " <> int.to_string(n) <> " is odd")
  n / 2
}
```

`half(7)` ends the program with `elya: half: 7 is odd`. `fail.stop("…")` always
stops, and can stand where a value of any type is wanted, such as in a `match`
arm that should never be reached. After `fail.unless(k > 0, …)`, `k > 0` is known, so a function
that needs it can be called ([conditions](conditions.md)). Nothing catches these stops: for
what may well go wrong, use a type or an [effect](effects.md).

There is no `bool` builtin module: use `True`, `False`, the boolean
operators and `if` or `match`.

All the builtins in the table are pure. Printing their results
with `io.println` performs `IO`.

## 2. Declaring types and constructors

A `type` declares the ways a value of that type can be built.
Each alternative is a *constructor*, with zero or more fields.
Together they form an algebraic data type.

A type can also take parameters. `Tagged(a)` describes a value
with a string tag and a field of any one type `a`.

[`02_constructors.elya`](types/02_constructors.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

type Shape {
  Circle(Float),
  Rect(Float, Float)
}

type Tagged(a) {
  Tagged(String, a)
}

fn width(s: Shape) -> Float {
  match s {
    Circle(r) -> 2.0 *. r
    Rect(w, _) -> w
  }
}

fn contents(t: Tagged(a)) -> a {
  match t {
    Tagged(_, x) -> x
  }
}

pub fn main() {
  io.println(float.to_string(width(Circle(3.0))))
  io.println(float.to_string(width(Rect(4.0, 5.0))))
  io.println(int.to_string(contents(Tagged("number", 42))))
  io.println(contents(Tagged("message", "hello")))
}
```

Output:

```text
6.0
4.0
42
hello
```

`Circle(3.0)` and `Rect(4.0, 5.0)` have the same type, `Shape`,
but carry different fields. A `match` discovers which constructor
built the value and binds its fields.

`Tagged(Int)` and `Tagged(String)` are different applications
of one type declaration. The function `contents` works at both
types: its result has the type of the field it extracts.

A constructor with no fields is written without parentheses.
A constructor with fields takes all its arguments in one call;
constructors are not curried.

## 3. Lists, optional values and nested patterns

A list is either empty or a head followed by another list.
An optional value is either absent or contains a value.

These are ordinary data types. Declare them with `type`:
`List(a)` and `Maybe(a)` are not implicitly supplied by the
toolchain.

[`03_lists_and_maybe.elya`](types/03_lists_and_maybe.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

type List(a) {
  Nil,
  Cons(a, List(a))
}

type Maybe(a) {
  No,
  Yes(a)
}

fn describe(xs: List(Maybe(Int))) -> String {
  match xs {
    Nil -> "empty"
    Cons(Yes(n), _) -> "first: " <> int.to_string(n)
    Cons(No, _) -> "no first value"
  }
}

pub fn main() {
  io.println(describe(Cons(Yes(42), Cons(No, Nil))))
  io.println(describe(Cons(No, Nil)))
  io.println(describe(Nil))
}
```

Output:

```text
first: 42
no first value
empty
```

`Cons(Yes(42), Cons(No, Nil))` is a two-element list, whose
first element holds `42` and whose second holds nothing.

Patterns can nest: `Cons(Yes(n), _)` tests both the list's outer
constructor and the first element's constructor, binding `n`
only when both match. The wildcard `_` matches anything without
binding a name.

The arms are tried in order. The first matching arm supplies
the value of the `match`.

A list's elements have one type, but that type can itself be
an application of another type, as in `List(Maybe(Int))`.

## 4. Exhaustiveness

A `match` must cover every possible value of its scrutinee.
It is not enough to cover only the values the programmer
expects to encounter.

The checker can find a missing pattern inside a constructor,
not just a missing outer constructor.

[`04_non_exhaustive.elya`](types/04_non_exhaustive.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

type List(a) {
  Nil,
  Cons(a, List(a))
}

fn classify(xs: List(Int)) -> Int {
  match xs {
    Nil -> 0
    Cons(_, Nil) -> 1
  }
}

pub fn main() {
  io.println(int.to_string(classify(Cons(10, Nil))))
}
```

`elya check docs/guide/types/04_non_exhaustive.elya` rejects it:

```text
[E0430] Error: non-exhaustive match: `Cons(_, Cons(_, _))` is not covered
```

The first arm covers an empty list; the second covers a list
of exactly one element. A list of two or more elements matches
neither arm, even though both `Nil` and `Cons` appear in the
patterns.

Add `Cons(_, Cons(_, _)) -> 2` to cover the missing case,
or use a final `_ -> 2` catch-all.

A match on `Bool` can cover just `True` and `False`. A match
on `Int` that tests a literal, such as `0`, needs a pattern
covering the other integers too.

An arm that cannot match anything not already covered by an
earlier arm is reported as the warning E0431,
`unreachable match arm`.

### Constructors that say their type

A constructor can say which type it makes, after `->`:

```elya
type Expr(a) {
  Num(Int) -> Expr(Int),
  IsZero(Expr(Int)) -> Expr(Bool),
  If(Expr(Bool), Expr(a), Expr(a))
}

fn eval(e: Expr(a)) -> a {
  match e {
    Num(n) -> n
    IsZero(x) -> eval(x) == 0
    If(c, x, y) -> if eval(c) { eval(x) } else { eval(y) }
  }
}
```

`IsZero(IsZero(Num(1)))` is now a type error, and `eval` needs no case for
it. In the arm of `Num`, `a` is `Int`; in that of `IsZero`, it is `Bool`. A
match on an `Expr(Int)` leaves `IsZero` out, since it can never be there.

Write the types of all the parameters and the result of a function that
takes such a value apart. Every name in the constructor's fields must be in
the type it makes (E0446).

## 5. Recursion over lists

A recursive type gives a computation a natural structure.
A function over a list handles `Nil` and `Cons` separately,
recurring on the smaller list in the `Cons` case.

[`05_list_recursion.elya`](types/05_list_recursion.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

type List(a) {
  Nil,
  Cons(a, List(a))
}

fn sum(xs: List(Int), acc: Int) -> Int {
  match xs {
    Nil -> acc
    Cons(h, t) -> sum(t, acc + h)
  }
}

pub fn main() {
  let xs = Cons(10, Cons(20, Cons(12, Nil)))
  io.println(int.to_string(sum(xs, 0)))
  io.println(int.to_string(sum(Nil, 0)))
}
```

Output:

```text
42
0
```

The accumulator `acc` carries the sum so far. It starts at
zero, then becomes `10`, `30`, and `42`. When the list is empty,
the function answers the accumulator.

The recursive call is in tail position: there is no work left
to do after it returns. Elya eliminates tail calls, so this
traversal does not grow the stack with the length of the list.

The original list is ordinary immutable data. Traversing it
does not consume it, and it can be used again.

## 6. Closures and higher-order functions

A function can be passed to another function, returned as a
result, or bound to a name with `let`.

A lambda `fn(x) { ... }` makes a function value. It can refer
to bindings from its enclosing scope: the function and the
values it captures form a *closure*.

[`06_closures.elya`](types/06_closures.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

fn twice(f: fn(Int) / {} -> Int, n: Int) / {} -> Int {
  f(f(n))
}

pub fn main() {
  let by = 10
  let add = fn(x) { x + by }

  io.println(int.to_string(add(5)))
  io.println(int.to_string(twice(add, 22)))
  io.println(int.to_string(twice(fn(x) { x * 2 }, 3)))
}
```

Output:

```text
15
42
12
```

`add` captures `by`, so applying it to `5` answers `15`.
Applying it twice to `22` answers `42`.

The function `twice` is higher-order: its first parameter
is itself a function. Its type, `fn(Int) / {} -> Int`,
describes a pure function from an integer to an integer.

The last call passes a lambda directly rather than giving it
a name first.

A parameter's function has one type in each call. To use it at
several, say that it must be generic, with `forall`:

```elya
fn both(f: forall a. fn(List(a)) -> Int, xs: List(Int), ys: List(String)) -> Int {
  f(xs) + f(ys)
}
```

`both(length, xs, ys)` is allowed for a generic `length`, and a `sum`
of `List(Int)` is not. The argument is a top-level function's name or
a `fn` that uses no local names, and only a top-level function's
parameter can have such a type (E0445).

Functions can also have effects; their function types carry
effect rows. See the [effects guide](effects.md) for functions
whose effects depend on the callback they receive.

## 7. Arrays and borrowing

A builtin `Array(a)` holds elements of type `a`, indexed
from zero. Unlike a list, it supports indexed reads and
updates in place.

An array is `linear`: a binding may be consumed at most
once. An update consumes the old binding and answers the
updated array. Bind that answer to a name to keep using it.

A read can instead *borrow* the array without consuming it.

[`07_arrays.elya`](types/07_arrays.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

fn first(borrow xs: Array(Int)) -> Int {
  array.get(xs, 0)
}

pub fn main() {
  let xs: Array(Int) = array.new()
  let xs = array.push(xs, 10)
  let xs = array.push(xs, 20)

  io.println(int.to_string(array.length(xs)))
  io.println(int.to_string(first(xs)))

  let xs = array.set(xs, 1, 32)
  io.println(int.to_string(first(xs) + array.get(xs, 1)))
}
```

Output:

```text
2
10
42
```

Each `let xs` introduces a new binding. The previous binding
has been consumed by `array.push` or `array.set`.

The reads do not consume the array. The function `first`
declares its parameter `borrow`, so calling it by name
also leaves the caller's array available for subsequent use.

The array builtins are:

| Builtin | Meaning |
|---------|---------|
| `array.new()` | Make an empty `Array(a)`. |
| `array.push(xs, x)` | Consume an array and append an element. |
| `array.set(xs, i, x)` | Consume an array and replace an element. |
| `array.update(xs, i, f)` | Consume an array and put `f` of an element in its place. |
| `array.get(xs, i)` | Borrow an array and read an element. |
| `array.length(xs)` | Borrow an array and read its length. |

The updates answer the array. An index outside the array
stops the program; `array.set` does not extend it.

Borrowing does not make a second owner. A borrowed parameter
cannot give its linear value away, and a binding cannot be
borrowed after it has been consumed.

### Taking apart what is borrowed

`match` on a `borrow` parameter gives its parts, borrowed too:

```elya
type Grid { Grid(Array(Array(Int)), Int) }

fn at(borrow g: Grid, y: Int, x: Int) -> Int {
  match g { Grid(cells, _) -> array.get(array.get(cells, y), x) }
}
```

On something of your own, `match` consumes. Say `match borrow g { .. }` to
only look, or `let borrow r = array.get(cells, y)` to name a part for the
rest of the block. `borrow` takes a name, or `array.get` of one.

The compiler checks two things. A borrowed part with an array, a buffer or
another linear value in it may only be read, never returned, stored or used
in a function made with `fn`. And it is not read after its owner is given
away or changed:

```elya
let borrow r = array.get(cells, 0)
let cells = array.push(cells, array.new())
array.length(r)                    // E0438: `r` is read after `cells` was given away
```

Any other part, an `Int` or a `String` say, is an ordinary value.

### Arrays of arrays

An array may hold arrays. `array.get` cannot copy a row out (E0437), but it
can be read where it is, and `array.update` changes it there:

```elya
let cells = array.update(cells, y, fn(row) { array.set(row, x, 7) })
```

The function runs once, so when it is written there, as here, it may use
what is around it: borrow another array, or give away a value. It cannot
use the array being changed.

These operations are pure: updating an array does not
perform `IO`.

### Sharing an array

An array has one owner. When it will not change any more, `array.freeze(xs)`
gives it up for a `Frozen(a)`, which is an ordinary value: put it in a type,
hold it twice, use it in a `fn`:

```elya
type Curve { Curve(Frozen(Float), String) }

let table = array.freeze(array.build(100, fn(i: Int) { i * i }))
let look = fn(i: Int) { frozen.get(table, i) }
```

`frozen.get(f, i)` and `frozen.length(f)` read it, as fast as an array's.
Nothing copies it. `array.build(frozen.length(f), fn(i) { frozen.get(f, i) })`
makes an array of it again. What is in it must be free to copy: an array of
arrays cannot be frozen as it is.

### Pieces of a shared array

`elya/piece` gives a part of a `Frozen(a)` without copying it:

```elya
import elya/piece

let row = piece.row(table, 10, 3)              // row 3 of an array that is rows of 10
let last = piece.after(piece.of(table), 90)    // its last ten
let odd = piece.every(piece.after(piece.of(table), 1), 2)
piece.fold(row, 0, fn(sum, x) { sum + x })
```

`piece.slice(p, from, n)`, `first`, `column` and `backwards` are there too, and a piece of a piece is a piece.
`piece.get(p, i)` and `piece.length(p)` read it; `piece.copied(p)` makes an array of its own.

### Arrays of records

An array of a small type made only of numbers, such as `type Star { Star(Float, Float, Float) }`, keeps the
numbers themselves, one star after another: going through it is fast, and changing one makes nothing on the heap. That is for
types with one constructor and up to eight numbers in all, and needs nothing from you.

When a loop reads one field of very many, keep each field together instead:

```elya
let stars = columns.build(1000000, fn(i: Int) { star(i) })
match columns.get(stars, 7) { Star(x, _, _) -> x }
```

A `Columns(a)` is made once and only read, with `columns.get` and `columns.length`; it is an ordinary value, like a `Frozen(a)`.

## 8. Buffers and building strings

Concatenating strings repeatedly can copy text that has
already been built. A builtin `Buffer` instead appends
text in place, without permitting another owner to keep
using the old buffer.

[`08_buffers.elya`](types/08_buffers.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn main() {
  let b = buffer.new()
  let b = buffer.push(b, "hello")
  let n = buffer.length(b)
  let b = buffer.push(b, " world")
  let text = buffer.finish(b)

  io.println(int.to_string(n))
  io.println(text)
}
```

Output:

```text
5
hello world
```

Like an array, the buffer is passed from one binding to
the next. Each push consumes one binding and answers a
buffer. `buffer.finish` consumes the buffer and answers
an ordinary, duplicable string.

The buffer builtins are:

| Builtin | Meaning |
|---------|---------|
| `buffer.new()` | Make an empty `Buffer`. |
| `buffer.push(b, s)` | Consume a buffer, append text and answer the buffer. |
| `buffer.length(b)` | Borrow a buffer and read its byte length. |
| `buffer.finish(b)` | Consume a buffer and answer its text. |

These builtins are pure. The buffer grows in place, with
amortised growth, rather than copying the accumulated
text on each append.

`Buffer` takes no type parameters: it always builds
`String` values.

## 9. Using a linear value twice

The guarantee behind arrays and buffers is checked
statically. A program cannot keep using an old binding
after giving its linear value away.

[`09_linear_error.elya`](types/09_linear_error.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn main() -> String {
  let b = buffer.push(buffer.new(), "a")
  let c = buffer.push(b, "b")
  buffer.finish(b) <> buffer.finish(c)
}
```

`elya check docs/guide/types/09_linear_error.elya` rejects it:

```text
[E0428] Error: affine value `b` used more than once
```

The call `buffer.push(b, "b")` consumes `b`. It answers
the updated buffer, now bound to `c`. Finishing `b`
would use the old binding again, so the checker refuses
the program.

Replace the last expression with `buffer.finish(c)`:
the program then answers the string `"ab"`.

Elya calls these types `linear`, but the discipline is
affine: a value may be consumed at most once, not
necessarily exactly once. An unused value can be dropped;
a [`must type`](must_types.md) cannot.

A programmer can also declare a `linear type`. A value
holding a linear value is itself not duplicable, and the
restriction follows values through function calls and
closure captures.

Other data errors you may meet:

| Code | Meaning |
|------|---------|
| E0400 | Types do not agree. |
| E0428 | An affine value may be used more than once. |
| E0429 | An affine value may be captured by a multi-shot handler. |
| E0430 | A match does not cover every possible value. |
| E0431 | A match arm is unreachable (a warning). |
| E0433 | A constructor is called with the wrong number of arguments. |
| E0436 | Values that are not comparable as data are compared. |
| E0437 | A value is required to be duplicable but is not. |
| E0438 | An affine binding is read after being given away. |
| E0439 | A borrowed value, or a part of one, is given away. |
| E0442 | A value of a `must type` is not used on every path. |
| E0443 | A value of a `must type` may be lost. |
| E0444 | An `any` type cannot have this class, or be taken apart. |
| E0445 | A `forall` type, or a function that takes one, is used where it cannot be. |
| E0446 | A constructor says a type it cannot, or an arm is for another type. |
| E0447 | A condition is not known to hold (see [conditions](conditions.md)). |
| E0448 | A function whose type depends on a size it is given is used as a value (see [sizes](sizes.md)). |

To find the cause of an affine error, follow the binding
from the place it is made to the place it is consumed.
The checker points to the use that cannot be allowed.

## Further reading

The [effects guide](effects.md) explains effectful functions,
one-shot continuations and multi-shot handlers. The
[modules guide](modules.md) explains how type declarations
and constructors cross module boundaries.

The standard library's [`map`](../../std/map.elya) builds
a hash map over linear arrays, and
[`math`](../../std/math.elya) builds numerical operations
from the primitive arithmetic and float builtins.
