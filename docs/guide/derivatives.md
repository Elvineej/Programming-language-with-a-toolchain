# Derivatives

`float.derivative(f, x)` is the slope of `f` at `x`. The compiler writes the
function that finds it, so it is exact, not an estimate from two nearby points.

```elya
fn cube(x: Float) -> Float { x *. x *. x }

pub fn main() / {IO} -> Unit {
  io.println(float.to_string(float.derivative(cube, 2.0)))   // 12.0
}
```

`f` is a function's name or a `fn`, which may use names around it:

```elya
fn error(line: Line, points: List(Point)) -> Float { .. }

let slope = float.derivative(fn(a: Float) { error(Line(a, b), points) }, a)
let better = a -. 0.01 *. slope
```

Inside `f` almost everything works: calls, recursion, `if` and `match`, your
own types, lists, arrays, closures, handlers, and the functions of
`elya/math`. A derivative of a derivative is the second derivative:

```elya
float.derivative(fn(y: Float) { float.derivative(cube, y) }, 2.0)
```

Where an `if` picks between two formulas, the slope is that of the one picked.
At a corner, such as `math.fabs` at 0, it is the slope on one side.

## What is refused

- A function with effects of its own, such as `IO`: a type error.
- A function in a variable or a parameter: give its name, or a `fn`.
- Inside `f`: `float.to_bits` and `float.of_bits`, the other float types,
  vectors, C functions, and `==` between values with a `Float` in them.
  `elya build` names the one it met.

It costs a few times what `f` costs, for one variable at a time.

## Many variables at once

`float.gradient(f, x)` finds the slopes by every `Float` in `x`, for about the cost of five calls of `f` however many there are.
`x` can be of any type, and the slopes come back in one of the same shape:

```elya
type Line { Line(Float, Float) }

let g = float.gradient(fn(l: Line) { off(l, points) }, Line(1.0, 1.0))
match g { Line(by_a, by_b) -> … }
```

A list of layers, a `Frozen(Float)` of a million numbers, or one `Float` works the same way. What is no `Float` is left as it was. The same
things are allowed in `f`, and refused, as for `float.derivative`; there may be a `float.derivative` inside `f`, but no second
`float.gradient`. For models made of tensors, [`elya/learn`](tensors.md) does the same with whole tensors at a time, which is faster.
