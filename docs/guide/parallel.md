# Many at once: every core, and the graphics card

`array.build(n, f)` makes an array of `f(0)` to `f(n - 1)`:

```elya
let squares = array.build(1000, fn(i) { i * i })
let sums = array.build(1000, fn(i) { array.get(squares, i) + array.get(squares, 999 - i) })
```

The function may read arrays from around it (it borrows them). It must be pure: the elements are
made in any order.

## Every core

Where the function works on numbers and on arrays of numbers, its elements are made on every core
of the computer, when there is enough work for that to pay. You write nothing for it, and the
answer is the same as one core's, always. A program that would have stopped (a division by zero,
an index out of range) stops at the same element, with the same message.

Your own loops are given the same treatment when each turn stands alone:

```elya
fn fill(i: Int, n: Int, acc: Array(Float)) -> Array(Float) {
  if i == n { acc } else { fill(i + 1, n, array.push(acc, float.sqrt(float.of_int(i)))) }
}
fn halve(xs: Array(Float), i: Int, n: Int) -> Array(Float) {
  if i == n { xs } else { halve(array.set(xs, i, array.get(xs, i) *. 0.5), i + 1, n) }
}
fn count(borrow xs: Array(Float), i: Int, t: Int) -> Int {
  if i == array.length(xs) { t } else { count(xs, i + 1, t + (if array.get(xs, i) >. 1.0 { 1 } else { 0 })) }
}
```

That is: a function that counts `i` up by one to a limit, and in each turn pushes one element, sets
element `i`, or adds an `Int`. A sum of `Float`s is left as it is, because adding in another order
gives another answer.

What the function may use: `Int`, `Float`, `Float32`, `Bool`; your own types when they hold only
those; `if`, `match`, `let`; `array.get` and `array.length` of arrays of numbers; other functions of
the same kind, which may call themselves only last (a loop). Anything else still works in
`array.build`, one element after another.

From around it the function may read numbers, arrays of numbers, and your own values of one shape made of
numbers, such as a `Vec3` or a `Mat4`.

## The graphics card

`gpu.build(n, f)` is the same, on the computer's graphics card:

```elya
let image = gpu.build(width * height, fn(i) { colour(i % width, i / width) })
```

It uses OpenCL, which the drivers of NVIDIA, AMD and Intel cards bring. Where there is no card, or
it has no `Float` (64 bits) and the function uses one, the cores do the work, so the program runs
everywhere. A function that cannot go to a card is refused when you build, with the reason.

- A card pays when there is much arithmetic for each element. The arrays the function reads are
  copied to the card each time, and the answer back.
- `Float32` is what cards are fastest at. Give constants as `float32.of_float(0.5)`: that is done
  when the program is built.
- `+`, `-`, `*`, `/` and square roots give the same bits as the processor. The exceptions are cards
  without `Float`: their `Float32` divisions and square roots may differ in the last bit, and some
  treat the very smallest `Float32`s as zero.

## Settings, for measuring

| Set before running | |
|---|---|
| `ELYA_KERNEL_STATS=1` | print where each array was made and how long it took |
| `ELYA_THREADS=4` | use this many cores |
| `ELYA_GPU=0` | no card |
| `ELYA_KERNELS=0` | plain loops only |

On a board and in WebAssembly both are plain loops.
