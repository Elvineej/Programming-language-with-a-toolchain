# Sizes in types

A type's parameter can be a size, a number the compiler checks and the
program never carries at run time (spec
`docs/superpowers/specs/2026-12-23-elya-const-generics-design.md`):

```elya
type List(a) { Nil, Cons(a, List(a)) }
type Vec(n: Int, a) { Vec(List(a)) }
type Matrix(r: Int, c: Int) { Matrix(Vec(r, Vec(c, Float))) }
```

`Vec(3, Float)` and `Vec(4, Float)` are different types. In a signature a
lowercase name stands for any size, as it does for any type, so a function
can say which sizes must agree:

```elya
fn dot(a: Vec(n, Float), b: Vec(n, Float)) -> Float { … }
fn mul(a: Matrix(r, k), b: Matrix(k, c)) -> Matrix(r, c) { … }
```

Multiplying a 3 by 1 matrix by a 2 by 3 one is a type error, "expected `1`,
found `2`", from `elya check`.

`int.of_size(n)` is the size as an `Int`, inside a function whose signature
names `n`. The size can come from an argument's type or from the type the
result is wanted at:

```elya
fn tab(k: Int, n: Int, f: fn(Int) -> a) -> List(a) { if k == n { Nil } else { Cons(f(k), tab(k + 1, n, f)) } }
fn make(f: fn(Int) -> a) -> Vec(n, a) { Vec(tab(0, int.of_size(n), f)) }

let v: Vec(4, Float) = make(fn(i) { 1.5 })
```

Each size a function is used at is compiled as its own copy, with the
number in place.

The compiler checks the sizes that signatures state. It does not count what
a constructor holds: `Vec(Nil)` can be given the type `Vec(3, Float)`, so
keep the constructor inside the functions that build it properly, as `make`
does.

## Sums

Sizes can be added in types:

```elya
fn append(x: Row(n, a), y: Row(m, a)) -> Row(n + m, a) { … }
```

A `Row(2, Int)` appended to a `Row(3, Int)` is a `Row(5, Int)`, and
`n + m` is the same size as `m + n`.

With constructors that [say their type](types.md), the compiler counts what
is held, too:

```elya
type Vec(n: Int, a) { VNil -> Vec(0, a), VCons(a, Vec(n, a)) -> Vec(n + 1, a) }

fn head(v: Vec(n + 1, a)) -> a { match v { VCons(x, _) -> x } }
```

`head(VNil)` is a type error, and `head` needs no arm for `VNil`: a size is
never below 0, so `n + 1` is never `0`.

## Not yet

- Subtraction and products of sizes: write `Vec(n + 1, a) -> Vec(n, a)`.
- A constant's name as a size, `Vec(side, a)`.
- Sizes on an effect's or a class's parameters.
- A function that calls itself at an ever larger size.
- An instance over a sized constructor, `Functor(Vec)`: a class takes a
  constructor of one parameter.
