# Shaders

A shader is a picture given as a function: for each place, its colour. The graphics card works it out for every point
at once, sixty times a second, in a window or on a web page. In Elya it is an ordinary pure function:

```elya
import elya/draw / {Draw}
import elya/math
import elya/shader / {IO, Draw}

pub fn main() {
  shader.play("Rings", 800, 450, fn(t: Float) {
    shader.of(fn(x: Float, y: Float) {
      let far = math.hypot(x, y)
      let k = 0.5 +. 0.5 *. math.sin(20.0 *. far -. 4.0 *. t)
      Rgb(k, 0.4 *. k, 1.0 -. far)
    })
  })
}
```

(0, 0) is the middle, `y` goes from -1 at the bottom to 1 at the top, and `x` is as long, so a circle is round in any window.

![Hills at sunset](shader.png)

These hills are `elya run examples/19_shader.elya`: each point looks along its own line of sight until it meets the
ground. Move the mouse to look around.

| | |
|---|---|
| `shader.of(f)` | the shader of `f(x, y)` |
| `shader.play(title, width, height, at)` | a window; `at(t)` gives the shader at `t` seconds |
| `shader.run(title, width, height, start, step)` | as `window.run`: `step(state, frame)` gives `Shaded(shader, next)`, and the frame has the mouse and the keys ([drawing](drawing.md)) |
| `shader.picture(width, height, s)` | one picture, for `draw.png` and a file |
| `shader.text(s)` | the card's program, in GLSL |

- **What it may use**: numbers, `Bool`, types made of those, `match`, `if`, functions that call themselves last, `elya/math`,
  `elya/geometry` and your own functions like that. The build says so when something else is in it.
- **What it reads from around it**, such as `t` above, a `Vec3` or a camera, is given to the card anew for each frame. An array
  (a `Frozen`, up to eight of them) and a [picture](drawing.md#pictures-on-things) are kept on the card until they change.
- **On the card a `Float` has 32 bits** and so has an `Int`, so the last digits differ from Elya's own. Where an `Int`
  grows past that, or the function divides by zero, or a loop takes more than two million turns, the point is magenta.
- **Without a card** for it (it wants OpenGL 3.3, or WebGL 2 on a page), or with `ELYA_GPU=0`, every core of the computer works
  the picture out instead: the same, but slower. `ELYA_KERNEL_STATS=1` says which it is.

A picture under the shader, bent by waves:

```elya
fn waves(p: Picture, t: Float) -> Shader {
  shader.of(fn(x: Float, y: Float) { picture.look(p, 0.5 +. 0.3 *. x +. 0.02 *. math.sin(9.0 *. y +. t), 0.5 -. 0.5 *. y) })
}
```

For a page, build with `--target wasm32` ([WebAssembly](webassembly.md)): the same program then draws by WebGL.

## A function that takes one

`shader.of` has to know its function, so a function of yours that hands one on is written out by the compiler where you
call it:

```elya
fn dimmed(f: fn(Float, Float) -> Colour) -> Shader { shader.of(fn(x: Float, y: Float) { draw.shade(f(x, y), 0.5) }) }
```

What it is given must be a function written there or named. One picked while the program runs, or taken out of a list, is refused.
