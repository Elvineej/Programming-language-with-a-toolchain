# Things that fall and hit

![A wall of blocks a moment after a ball went through it](physics.png)

`examples/15_blocks.elya` makes this picture, and opens a window where you throw the ball yourself:

```
elya run examples/15_blocks.elya
```

`elya/physics` moves solid things: they fall, hit one another, slide, roll, topple and come to rest. Lengths are in
metres, masses in kilograms, times in seconds, and y is up.

```elya
import elya/geometry
import elya/physics

pub fn main() {
  let w = physics.with_body(physics.world(), physics.ground())
  let w = physics.with_body(w, physics.at(0.0, 5.0, 0.0, physics.ball(0.5, 2.0)))
  let later = physics.steps(w, 1.0 /. 60.0, 60)       // a second, a sixtieth at a time
  match physics.place(physics.body(later, 1)) { Vec3(_, y, _) -> io.println(float.to_string(y)) }
}
```

A world is a value. `step` gives the world a moment later and leaves the old one as it was, so you can keep it,
go back to it, or try two throws from it. The same steps give the same world on every computer.

| Bodies | |
|---|---|
| `ball(radius, mass)`, `block(x, y, z, mass)`, `ground()` | at the origin, at rest |
| `pill(radius, long, mass)`, `can(radius, high, mass)`, `cone(radius, high, mass)` | standing |
| `solid(points, mass)` | the solid around these points: anything without a hollow |
| `at(x, y, z, b)`, `turned(q, b)` | where it is, how it is turned |
| `moving(v, b)`, `spinning(w, b)` | its speed; its spin, in radians a second around `w` |
| `bouncy(e, b)`, `grip(k, b)` | 0 stops dead, 1 comes back as fast; 0 is ice, 1 rubber |
| `fixed(b)` | nothing moves it: a wall, a shelf |
| `struck(push, where, b)` | hit once, at a place in the world |
| `place`, `turn`, `speed`, `spin`, `energy` | what it is doing |
| `matrix(b)` | puts a shape of `elya/scene` where the body is |

| Worlds | |
|---|---|
| `world()`, `gravity(v, w)` | empty, with the earth's pull; with another |
| `with_body(w, b)`, `count(w)`, `body(w, i)` | bodies are numbered from 0, in the order they came |
| `change(w, i, f)` | body `i` as `f` makes it |
| `step(w, seconds)`, `steps(w, seconds, n)` | |
| `touch(w, i, j)` | whether two touch: for a sound or a goal |

## What holds them together

![A bridge of planks, things on it, and a ball on a rope](bridge.png)

`examples/21_bridge.elya` is ten planks on hinges and a ball on a rope. Put the bodies where they belong, then join
them there:

```elya
let door = physics.at(0.5, 1.0, 0.0, physics.block(1.0, 2.0, 0.05, 20.0))
let w = physics.with_body(physics.with_body(physics.world(), physics.fixed(physics.block(0.1, 2.0, 0.1, 1.0))), door)
let w = physics.hinge(0, 1, Vec3(0.0, 1.0, 0.0), Vec3(0.0, 1.0, 0.0), w)
```

| Bodies `i` and `j` | |
|---|---|
| `hinge(i, j, where, around, w)` | turn against each other only around this axis there: a door, a wheel |
| `pin(i, j, where, w)` | meet there, and turn as they like: a chain, a shoulder |
| `weld(i, j, where, w)` | are as one |
| `rope(i, j, from, to, w)` | two places on them are never farther apart than now |
| `rod(i, j, from, to, w)` | nor nearer |
| `spring(i, j, from, to, stiff, damp, w)` | are pulled back to this distance: `stiff` newtons for a metre, `damp` for a metre a second |
| `free(i, j, w)` | nothing holds them any more |

Two bodies that are held together pass through one another. A long chain with something heavy at its end gives a little.

To draw one, give its matrix to a shape: `scene.placed(physics.matrix(b), scene.box(look))`. It is
`scene.ball`, `box`, `cylinder` for a can, `cone`, `pill` with the same sizes, `solid` with the same points.

- Works best for things from some centimetres to some tens of metres. A small thing that is very fast can pass
  through a thin one: in 1/240 of a second it is on the other side. Nothing passes through the ground.
- Things that lie on one another sink in by some millimetres.
- Every pair is looked at in each step, so hundreds of bodies are fine and thousands are not.
