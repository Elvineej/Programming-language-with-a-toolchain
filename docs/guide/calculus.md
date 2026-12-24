# Equations and symbols

## `elya/ode`: what becomes of something that changes

When you know how fast something changes, `elya/ode` works out what becomes of it. You give a function of the
time and the state that gives the state's rate of change.

```elya
import elya/ode

pub fn main() {
  // Tea at 90 degrees in a room of 20 cools by a tenth of the difference each minute.
  let cooling = fn(t: Float, tea: Float) { -0.1 *. (tea -. 20.0) }
  io.println(float.to_string(ode.solve(cooling, 0.0, 90.0, 10.0, 0.000001)))    // 45.75…
}
```

- `solve(f, from, y, to, tol)` gives y at the time `to`. `tol` is how far off each step may be:
  `0.000001` for about six digits. The steps are as long as that allows.
- `path(f, from, y, to, tol, n)` gives `n + 1` evenly spaced times and values, as a `Path`.
- `until(f, from, y, to, tol, g)` stops the first time `g(t, y)` goes through 0: when a ball lands, say. It gives
  `Reached(time, y)` or `NotReached(y)`.
- `step` and `fixed` take steps of one length, for games.

The state is a `Float`, a `Vec2`, `Vec3` or `Vec4`, or two of these as `Both(place, speed)`. For a type of your own,
write an `instance State(Yours)` with `plus`, `times` and `large`.

If there is no answer because the value runs off to infinity on the way, the program stops and says when.
Equations where one part changes thousands of times as fast as another ("stiff" ones) work but are slow.

## `elya/symbolic`: expressions with names in them

```elya
import elya/symbolic

pub fn main() {
  let a = symbolic.parse("x^2*sin(3*x)")
  io.println(symbolic.to_string(symbolic.derivative(a, "x")))    // 3*x^2*cos(3*x) + 2*x*sin(3*x)
  match symbolic.solve(symbolic.parse("x^2 - x - 1"), "x") {
    TwoSolutions(p, q) -> io.println(symbolic.to_string(q))      // sqrt(5)/2 + 1/2
    _ -> Unit
  }
}
```

Everything is exact: `1/3` stays a third, `sqrt(8)` becomes `2*sqrt(2)`.

| | |
|---|---|
| `parse("…")`, `read("…")` | from text; `read` says what is wrong and where, for text someone typed |
| `number(n)`, `fraction(n, d)`, `name("x")` | from parts, with `add`, `sub`, `mul`, `div`, `pow`, `sqrt`, `exp`, `log`, `sin`, `cos`, `tan`, `atan` |
| `derivative(a, "x")` | |
| `integral(a, "x")` | `Integral(b)`, or `NotFound` when the ways it knows do not find one |
| `solve(a, "x")` | where `a` is 0, for one of the first or second degree |
| `expand(a)` | multiplied out |
| `polynomial(a, "x")` | the number in front of each power of x |
| `put(a, "x", b)` | `b` wherever `x` is |
| `at(a, "x", 2.0)`, `value(a, names)` | as a `Float` |
| `equal(a, b)`, `to_string(a)` | |

- Like terms are put together as soon as they are made, but brackets stay until you `expand`.
- `equal` says whether two are the same once in this form. Two that are equal for a deeper reason, such as
  `sin(x)^2 + cos(x)^2` and `1`, are not found to be.
- `integral` knows sums, powers, `exp`, `sin`, `cos`, `log` of something linear, and those times a polynomial. It
  gives one answer; any constant can be added.
