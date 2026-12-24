# Matrices and geometry

Two modules: `elya/matrix` for tables of numbers of any size and linear algebra, `elya/geometry` for
points, turns and cameras in 2 and 3 dimensions.

## `elya/matrix`

```elya
import elya/matrix

pub fn main() {
  // 2x + y = 5 and x + 3y = 10
  let a = matrix.of_array(2, 2, array.build(4, fn(k) { if k == 0 { 2.0 } else { if k == 3 { 3.0 } else { 1.0 } } }))
  let b = matrix.build(2, 1, fn(i: Int, j: Int) { if i == 0 { 5.0 } else { 10.0 } })
  let x = matrix.solve(a, b)
  io.println(matrix.to_string(x))    // 1.0 and 3.0
}
```

| | |
|---|---|
| `build(rows, cols, f)` | element (i, j) is `f(i, j)`, counting from 0 |
| `of_array(rows, cols, xs)`, `to_array(a)` | from and to an array, row after row |
| `zeros`, `identity`, `copy` | |
| `get(a, i, j)`, `set(a, i, j, x)`, `rows(a)`, `cols(a)` | |
| `add`, `sub`, `scale(x, a)`, `map(f, a)`, `transpose` | |
| `mul(a, b)`, `apply(a, v)` | the product; a matrix times an array |
| `solve(a, b)` | the X with a X = b |
| `inverse`, `det`, `trace`, `norm` | |
| `factor(a)`, then `solve_with(f, b)`, `det_of(f)` | the slow part of `solve`, done once for many |
| `least_squares(a, b)` | the X that comes closest, when there are more equations than unknowns |
| `cholesky(a)`, `eigen(a)` | for a matrix that is the same across its diagonal |

A matrix is an array inside, so like an array it has one owner. These functions borrow it, so you can
go on using it; `set` and `to_array` take it.

Large products use every core. Two 600 by 600 matrices take about 75 ms on two cores here, five times
as long as numpy's hand-written machine code.

- Sizes that do not fit, and an equation with no single answer, stop the program (`division by zero`).
- The function given to `build` cannot read another matrix or array. Where it has to, use
  `of_array(r, c, array.build(r * c, fn(k) { .. }))`.

## `elya/geometry`

`Vec2`, `Vec3` and `Vec4` share the same functions: `add`, `sub`, `scale(k, v)`, `neg`, `dot`, `length`,
`distance`, `normalize`, `lerp(a, b, t)` and `reflect(v, normal)`. For `Vec3` there are also `cross` and
`angle`.

```elya
import elya/geometry

let turn = geometry.turn(Vec3(0.0, 0.0, 1.0), 1.5707963267948966)    // a quarter turn around z
geometry.turned(turn, Vec3(1.0, 0.0, 0.0))                            // Vec3(0, 1, 0), nearly
```

- A turn is a `Quat`. `turns(a, b)` is `b` first, then `a`; `slerp(a, b, t)` goes from one to the other
  evenly; `turn_back` undoes one.
- A `Mat4` moves, turns and stretches: `translation`, `rotation(turn)`, `scaling`, and `mul(a, b)` for `b`
  first, then `a`. Use `move_point` for places, `move_direction` for directions, `inverse` to go back.
- For a camera: `look_at(eye, at, up)`, then `perspective(angle, width / height, near, far)` or
  `orthographic`. What is seen is between -1 and 1 across and up, and 0 (near) to 1 (far) in depth.
