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
  `plane(parts)`, `pill(radius, long)`, `of_hull(h)`, and `surface(nu, nv, f)` for any of your own. `join(a, b)` makes one of two.
- `mesh.draw(shape, place, sight, colour)`: `place` is a `Mat4` that puts the shape somewhere
  ([geometry](matrices.md)), `sight` comes from the camera, and `colour` is given where a point is and which way
  it faces. `mesh.lit` lights a colour with one lamp.
- `camera(eye, target)`, then `orbit`, `shift`, `lens` to move it and `view(camera, width / height)`.

A shape is made of arrays, so it has one owner. Make it inside the function that draws.

## A window

`elya/window` opens a window and draws in it sixty times a second. The same program works on Windows, on
Linux, and on a web page. `examples/13_window.elya` is a scene you can turn, with the mouse and the keys:

```
elya run examples/13_window.elya
```

```elya
import elya/draw / {Draw}
import elya/window / {Draw, IO}

pub fn main() {
  window.run("Dot", 320, 200, 10.0, fn(x: Float, f: Frame) {
    clear(Rgb(0.0, 0.0, 0.2))
    pixel(float.round(x), 100, Rgb(1.0, 1.0, 1.0))
    if window.held(f, "right") { x +. 60.0 *. window.seconds(f) } else { x }
  })
}
```

`window.run(title, width, height, start, step)`: `step` gets what the last frame gave (`start` at first), draws
the whole image anew, and gives what the next frame gets. Nothing else is kept, so all that changes is in
that value. It ends when the window is closed.

| What `step` can ask the frame | |
|---|---|
| `window.seconds(f)` | time since the last frame: move things by this much |
| `window.held(f, "left")` | a key is down |
| `window.pressed(f, "space")` | a key went down just now |
| `window.mouse_x(f)`, `window.mouse_y(f)` | where the mouse is, in points of the image |
| `window.left_button(f)`, `window.right_button(f)` | |

Keys: `a` to `z`, `0` to `9`, `left`, `right`, `up`, `down`, `space`, `enter`, `escape`, `shift`, `control`, `tab`,
`backspace`.

**On a page**: `elya build game.elya --target wasm32`, put `web.mjs` ([WebAssembly](webassembly.md)) and
`game.wasm` beside this, and serve the folder:

```html
<canvas id="game"></canvas>
<script type="module">
  import { run } from "./web.mjs";
  run("game.wasm", { canvas: document.getElementById("game") });
</script>
```

There, what comes after `window.run` in your program is done before the first frame, so put `run` last.

The graphics card draws it where there is one that can (OpenGL 3.3, or WebGL 2 on a page), at the window's own size. Without
one, or with `ELYA_GPU=0`, the program does, at the size you gave: 640 by 360 is quick, a whole large screen is not.
For a picture that the card also works out, see [shaders](shaders.md).

## Scenes, lights and shadows

![Towers, a ball, a box and a ring in the sun](lights.png)

`examples/14_lights.elya` moves this scene in a window. `elya/scene` describes what there is as one value, and
`scene.render` makes the picture: every point is lit by itself, on every core.

```elya
import elya/bytes / {IO}
import elya/draw / {Draw}
import elya/geometry
import elya/mesh / {Draw}
import elya/scene

fn all() -> Scene {
  let ground = scene.sized(12.0, 1.0, 12.0, scene.floor(scene.matte(Rgb(0.5, 0.6, 0.45))))
  let ball = scene.at(0.0, 1.0, 0.0, scene.ball(scene.shiny(Rgb(0.9, 0.25, 0.3))))
  let light = scene.both(scene.sky(Rgb(0.6, 0.8, 0.9)), scene.sun(Vec3(-1.0, 1.5, 1.0), Rgb(1.0, 0.95, 0.85)))
  scene.both(light, scene.both(ground, ball))
}
pub fn main() {
  let picture = scene.render(all(), mesh.camera(Vec3(0.0, 3.0, 6.0), Vec3(0.0, 0.7, 0.0)), 640, 360)
  bytes.write_file("ball.png", draw.png(picture))
}
```

- **Things**: `ball`, `box`, `cylinder`, `cone`, `ring(tube, look)`, `floor`, `pill(radius, long, look)`, `solid(points, look)` around some
  points, `bar(from, to, thick, look)` between two places, and `shape(fn() { … }, look)` for a mesh
  of your own.
- **Looks**: `matte(c)`, `shiny(c)` with highlights, `glowing(c)` for what gives its own light.
- **Lights**: `sun(toward, c)`, whose shadows are drawn (the first one's); `lamp(c, reach)`, which has a place; and
  `sky(c)`, the colour behind everything.
- **Together**: `both(a, b)`; `at(x, y, z, s)`, `turned(axis, angle, s)`, `sized(x, y, z, s)`, `placed(matrix, s)` move all
  that is in `s`, lamps too, so a lantern is a lamp and a glowing ball in one `both`.

### Pictures on things

A look may be covered with a picture, or let through what is behind it:

```elya
import elya/picture / {IO, Draw}

let wood = picture.file("wood.png")
let crate = scene.box(scene.covered(wood, scene.matte(Rgb(1.0, 1.0, 1.0))))
let ghost = scene.ball(scene.faint(0.4, scene.shiny(Rgb(0.4, 0.8, 1.0))))
```

- `covered(picture, look)` puts it once on each side of a box or around a ball; `tiled(picture, across, up, look)` puts it
  so many times. The look's own colour goes over it: white leaves it as it is.
- `faint(k, look)` is seen through: 0 is not there, 1 is solid. Faint things lie over one another in the right order, and
  throw no shadow in `render`.
- `elya/picture`: `picture.file(path)` reads a PNG file, `picture.read(path)` says why it could not, `picture.build(w, h, f)` makes
  one from a colour for each point, `picture.of_image(i)` takes something drawn. `picture.look(p, u, v)` is the colour at
  a place from 0 to 1, between the points; `picture.at(p, x, y)` is one point.
- In a photo (`elya/trace`) they work as well, and there a faint thing's shadow is as faint.

### Bodies that bend

![Somebody walking, with a ball in one hand](walk.png)

`examples/20_walk.elya` is somebody walking. `elya/skeleton` puts joints inside a shape, and the shape goes along when they turn:

```elya
let b = skeleton.person()
let s = skeleton.skin(b, skeleton.person_body(b))
let up = skeleton.pose(b, Vec3(0.0, 0.0, 0.0), Bent("left shoulder", geometry.turn(Vec3(0.0, 0.0, 1.0), 2.4), TurnsEnd))
let waving = scene.shape(fn() { skeleton.posed(s, up) }, scene.matte(Rgb(0.8, 0.4, 0.3)))
```

`skeleton.bones(joints)` is for a body of your own: each joint has a name, the name of the one it hangs on, and a place.
`skin(bones, mesh)` takes any mesh. `mix(a, b, t)` is a pose between two, for `motion.along`; `place(bones, pose, "right hand")` is a
matrix to put something in the hand with.

In a window, use `window.images`, whose `step` gives `Drawn(picture, next)`:

```elya
window.images("Ball", 640, 360, 0.0, fn(t: Float, f: Frame) {
  Drawn(scene.render(all_at(t), camera, 640, 360), t +. window.seconds(f))
})
```

`elya/motion` has what moving things need: `wave`, `round_of` and `passed` for time; `ease`, `ease_in`, `ease_out`,
`overshoot` and `bounce` for how; `along(keys, t, mix, none)` through given places at given times; and
`follow(now, goal, half, seconds)` to go after something.

## Photos, by following light

![Glass, metal and lamps at dusk](photo.png)

`examples/16_photo.elya` makes this picture. `elya/trace` takes the same scenes and cameras, and follows the light:
from the eye through each point of the picture to what is there, and on from there at random, as light goes. Mirrors,
glass, soft shadows and the colour one thing throws on another come of themselves.

```elya
import elya/trace

let film = trace.samples(200, trace.film(640, 400))
let picture = trace.picture(all, camera, film)
```

| | |
|---|---|
| `trace.film(width, height)` | 64 ways of the light through each point |
| `trace.samples(n, film)` | another number: four times as many leave half the grain |
| `trace.focus(open, far, film)` | sharp at this distance and blurred before and behind it, the more the wider the lens is open (0.05, say) |
| `trace.picture(scene, camera, film)` | the picture, made on every core |
| `trace.on_card(scene, camera, film)` | made on the graphics card, if there is one that can |
| `scene.metal(colour, rough)` | a mirror at 0, brushed at 0.3 |
| `scene.glass(colour)` | |

- It takes seconds to minutes. `scene.render` is for moving pictures; there, metal and glass only shine.
- A thing that glows lights others too, the more the larger it is. Its colour may be above 1. For a small bulb,
  put a `scene.lamp` in it, which leaves much less grain.
- The way to a lamp goes straight through glass, so glass has no shadow and gathers no bright spots.

## A scene from words

`elya/imagine` makes a scene of what you say:

```
elya run examples/18_words.elya -- "a red ball on a blue box beside a house, two pines, a small snowman beside a lamp in the snow at dusk"
```

![What the small reader makes of those words](words.png)

`imagine.simple(words)` is a small reader that knows seventeen kinds of thing (balls, boxes, houses, trees, snowmen,
lamps, mountains, a lake…), their colours, sizes and numbers, where each is to the one named next, and the time of day. It runs
here and always gives the same scene.

`imagine.ask(words)` has Claude think of the scene instead, for anything you can describe. For that, put a key from
the [Claude Console](https://platform.claude.com) in `ANTHROPIC_API_KEY`; each scene costs what its words cost there, and
what you say goes to Anthropic. What comes back is a list of shapes and is read as nothing else. Without a key it is
`NotImagined(why)`, and the example then reads the words itself.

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
