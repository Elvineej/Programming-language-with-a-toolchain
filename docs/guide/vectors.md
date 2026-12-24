# Vectors and SIMD

`Vector(Float, 4)` is four numbers worked on at once: `a +. b` on two of
them is one or two processor instructions, not four additions in turn (spec
`docs/superpowers/specs/2026-12-23-elya-vectors-design.md`). The elements
are `Float`, `Float32` or `Int`, 1 to 64 of them, and the size is part of the type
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
| `+` `-` `*` `/` `%`, `-v` | the same for a vector of `Int` |
| `vector.min(a, b)`, `vector.max(a, b)` | the lesser, the greater of each pair (`b`'s when one is a NaN) |
| `vector.sqrt(v)`, `vector.abs(v)` | each element's square root; without its sign |
| `vector.where_less(a, b, x, y)` | `x`'s element where `a`'s is less than `b`'s, else `y`'s |
| `vector.where_equal(a, b, x, y)` | the same where they are equal (a NaN never is) |
| `vector.get(v, i)`, `vector.set(v, i, x)` | one element; a vector with it changed |
| `vector.sum(v)` | the elements' sum |
| `vector.load(xs, i)` | elements `i`, `i + 1`, … of an array, or of a `Frozen` one |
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

## Whole numbers

A `Vector(Int, 4)` is checked as `Int` is: when any element overflows, or is
divided by zero, the program stops. Adding, subtracting, `min`, `max`, `abs`
and `where_less` are done at once; `*`, `/` and `%` one element at a time,
since processors have no such instruction for 64-bit integers.

## For your own processor

`elya build --native` and `elya run --native` use everything the processor
they run on has, four or eight numbers at a time where the usual build uses
two. The results are the same, bit for bit; the program may not start on an
older processor, so leave it out for one you give to others.

The largest vector kept in registers from one call to the next is 64 bytes: 8
`Float` or `Int`, 16 `Float32`. A longer one works, but is made anew at each
call, which can be slower than no vector at all.

## With C

C is given a pointer to the elements, a copy it may read, and writes a vector
result through one more pointer, after the others:

```c
void scale(const double *a, double k, double *out) { for (int i = 0; i < 4; i++) out[i] = a[i] * k; }
```

```elya
extern fn scale(a: Vector(Float, 4), k: Float) -> Vector(Float, 4)
```
