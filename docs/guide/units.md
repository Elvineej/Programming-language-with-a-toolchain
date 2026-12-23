# Units of measurement

A `Float` can carry a unit, and the compiler checks the units as it checks
types: adding metres to seconds is an error before the program runs (spec
`docs/superpowers/specs/2026-12-23-elya-units-design.md`). The program that
runs has only the numbers, so units cost nothing.

```elya
unit Metre
unit Second
unit Kilogram
unit Newton = Kilogram * Metre / Second / Second

fn speed(d: Float(Metre), t: Float(Second)) -> Float(Metre / Second) { d /. t }

pub fn main() / {IO} {
  let v = speed(Metre(100.0), Second(8.0))
  io.println(float.to_string(float.value(v)))    // 12.5
}
```

- `unit Metre` declares a unit. `unit Newton = …` names a product of others;
  a `Float(Newton)` is a `Float(Kilogram * Metre / Second / Second)`.
- `Metre(100.0)` is a number of metres. `match d { Metre(x) -> … }` gives
  the number back.
- `*.` and `/.` multiply and divide the units. `+.`, `-.` and the
  comparisons want the same unit on both sides. `float.sqrt` of a
  `Float(Metre * Metre)` is a `Float(Metre)`.
- A plain `Float` has no unit: `d /. Metre(1.0)` is one, and so is
  `ratio` below.

`Float(Metre)` where seconds belong:

```
expected `Float(Metre)`, found `Float(Second)`
```

## Any unit

A lowercase name is any unit, as it is any type elsewhere:

```elya
fn square(x: Float(u)) -> Float(u * u) { x *. x }
fn ratio(x: Float(u), y: Float(u)) -> Float { x /. y }
type Leg(u) { Leg(Float(u), Float(u)) }        // Leg(Metre)
```

A function's units are worked out from what it does, so write them on its
parameters: `fn(x) { x *. x }` takes a plain `Float`.

`float.value(x)` drops a unit, to print a number or to call a function of
plain Floats. `float.with_unit(x)` gives a plain Float the unit its use
wants, unchecked: it is for a zero to start a sum from, `float.with_unit(0.0)`,
and for the edges of a program.

## Converting

A conversion is a number with a unit:

```elya
unit Kilometre
fn to_metres(d: Float(Kilometre)) -> Float(Metre) { d *. (Metre(1000.0) /. Kilometre(1.0)) }
```

## Not yet

Units on `Float32`, on a vector's elements and on `Int`, and powers
(`Metre * Metre` is written out).
