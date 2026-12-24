# Drawing

![Five shapes on a floor, drawn by Elya](drawing.png)

`examples/12_scene.elya` makes this picture. Drawing in Elya is an effect: a function that draws performs
`Draw`, and does not say where the drawing goes.

```elya
import elya/bytes / {IO}
import elya/draw / {Draw}
import elya/geometry
import elya/mesh / {Draw}

fn scene() / {Draw} -> Unit {
  clear(Rgb(0.1, 0.1, 0.15))
  let sight = mesh.view(mesh.camera(Vec3(2.0, 2.0, 4.0), Vec3(0.0, 0.0, 0.0)), 1.5)
  let ball = mesh.sphere(48)
  mesh.draw(ball, geometry.identity(), sight, fn(p: Vec3, n: Vec3) { mesh.lit(Rgb(0.9, 0.3, 0.3), Vec3(1.0, 2.0, 2.0), n) })
}
pub fn main() {
  let picture = draw.image(600, 400, scene)
  bytes.write_file("ball.png", draw.png(picture))
}
```

## `elya/draw`

| | |
|---|---|
| `clear(c)`, `triangle(a, b, c)`, `line(a, b)`, `pixel(x, y, c)` | the effect's operations |
| `draw.image(width, height, body)` | what `body` draws, as an `Image` |
| `draw.png(i)` | the image as a PNG file's bytes |
| `draw.colour_at(i, x, y)`, `draw.width(i)`, `draw.height(i)` | |
| `draw.mix(a, b, t)`, `draw.shade(c, k)` | a colour between two; one made darker or lighter |

- A colour is `Rgb(red, green, blue)`, each from 0 to 1.
- A corner is `Corner(Vec4(x, y, z, w), colour)`. With w = 1, x goes from -1 (left) to 1 (right), y from -1
  (bottom) to 1 (top) and z from 0 (near) to 1 (far). What is nearer hides what is farther. A camera's
  `Mat4` works these out for you.
- The same drawing gives the same bytes on every machine, so a picture can be a test.

## `elya/mesh`

- Shapes: `sphere(parts)`, `cube()`, `cylinder(parts)`, `cone(top, parts)`, `torus(tube, around, along)`,
  `plane(parts)`, and `surface(nu, nv, f)` for any of your own. `join(a, b)` makes one of two.
- `mesh.draw(shape, place, sight, colour)`: `place` is a `Mat4` that puts the shape somewhere
  ([geometry](matrices.md)), `sight` comes from the camera, and `colour` is given where a point is and which way
  it faces. `mesh.lit` lights a colour with one lamp.
- `camera(eye, target)`, then `orbit`, `shift`, `lens` to move it and `view(camera, width / height)`.

A shape is made of arrays, so it has one owner. Make it inside the function that draws.

## Somewhere else

As `Draw` is an effect, your own handler can send a drawing anywhere. This one draws only the sides of the
triangles, wherever they were going:

```elya
fn wires(body: fn() / {Draw | e} -> Unit) / {Draw | e} -> Unit {
  handle { body() } with {
    Draw.clear(c) -> { clear(c)  resume(Unit) }
    Draw.triangle(a, b, c) -> { line(a, b)  line(b, c)  line(c, a)  resume(Unit) }
    Draw.line(a, b) -> { line(a, b)  resume(Unit) }
    Draw.pixel(x, y, c) -> { pixel(x, y, c)  resume(Unit) }
    return(_) -> Unit
  }
}
let picture = draw.image(600, 400, fn() { wires(scene) })
```

## Files that are not text

`elya/bytes` reads and writes a file as an array with a number from 0 to 255 for each byte:
`bytes.read_file(path)`, `bytes.write_file(path, xs)`.
