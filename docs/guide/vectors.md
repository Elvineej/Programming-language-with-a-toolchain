# Vectors and SIMD

`Vector(Float, 4)` is four numbers worked on at once: `a +. b` on two of
them is one or two processor instructions, not four additions in turn (spec
`docs/superpowers/specs/2026-12-23-elya-vectors-design.md`). The elements
are `Float` or `Float32`, 1 to 64 of them, and the size is part of the type
(see [sizes](sizes.md)).

```elya
pub fn main() / {IO} {
  let a = vector.of(1.0, 2.0, 3.0, 4.0)
  let b = a *. vector.splat(2.0) +. vector.set(a, 0, 9.0)
  io.println(float.to_string(vector.get(b, 0)))    // 11.0
  io.println(float.to_string(vector.sum(a *. b)))  // 98.0
}
```

| | |
|---|---|
| `vector.of(x, y, …)` | a vector of these elements |
| `vector.splat(x)` | every element `x`; the size from where it is used |
| `+.` `-.` `*.` `/.`, `-. v` | element by element |
| `vector.min(a, b)`, `vector.max(a, b)` | the lesser, the greater of each pair (`b`'s when one is a NaN) |
| `vector.sqrt(v)`, `vector.abs(v)` | each element's square root; without its sign |
| `vector.where_less(a, b, x, y)` | `x`'s element where `a`'s is less than `b`'s, else `y`'s |
| `vector.where_equal(a, b, x, y)` | the same where they are equal (a NaN never is) |
| `vector.get(v, i)`, `vector.set(v, i, x)` | one element; a vector with it changed |
| `vector.sum(v)` | the elements' sum |
| `vector.load(xs, i)` | elements `i`, `i + 1`, … of an array |
| `vector.store(xs, i, v)` | the array with them replaced, in place |

An index out of range stops the program by name, as an array's does.

## Over an array

```elya
fn dot(borrow a: Array(Float), borrow b: Array(Float), i: Int, n: Int, acc: Vector(Float, 8)) -> Float {
  if i == n { vector.sum(acc) } else { dot(a, b, i + 8, n, acc +. vector.load(a, i) *. vector.load(b, i)) }
}
```

On arrays whose length is a multiple of 8 this is about two and a half times as
fast as one element at a time. A vector stays in the processor's registers
through operations, `let`s and calls of your functions; one that you store
in another value, capture in a `fn`, or return is a small object on the
heap.

`vector.sum` adds a vector's halves together, then the halves of that, so
its last digits can differ from adding the elements in order. They are the
same on every machine.

`where_less` keeps, replaces or counts elements without a loop: the negative
ones as zero is `vector.where_less(v, zero, zero, v)`, and how many are below
a limit is `vector.sum(vector.where_less(v, limit, one, zero))`, each of
`zero`, `one` and `limit` a `vector.splat`.

## Not yet

Vectors of `Int`, and passing a vector to C.
