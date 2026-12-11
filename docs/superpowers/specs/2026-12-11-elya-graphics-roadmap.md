# Graphics in Elya: the roadmap

Date: 2026-12-11. The maintainer's list, in their priority order (Essential,
High, Medium, Advanced), laid out by what each piece needs first. Each phase
lands as every slice does: a spec, tests (golden programs), negative
controls, a review, the gate, CI.

## What Elya has today, and what graphics needs first

Elya has `Float` (IEEE-754 binary64: literals, arithmetic, `float.parse`,
`to_string`, bit casts), data types, closures, and algebraic effects with
handlers. It does not yet have:

- **square root and trigonometry** (`sqrt`, `sin`, `cos`, `tan`, `atan2`,
  `pow`, `floor`): needed for every rotation, normalisation and projection;
- **arrays**: a contiguous, indexable block of values (vertex and pixel data
  in lists would be far too slow);
- **a foreign-function interface**: calling a C library (a GPU API, a window
  library) from Elya;
- **a WebAssembly target**: running Elya in a browser.

## Phases

**G0. Foundations (language and runtime).**
- G0a `float.sqrt`, `sin`, `cos`, `tan`, `atan2`, `pow`, `floor`, `ceil`:
  builtins through the C library, in every back end.
- G0b `Array(a)`: create, length, get, set (a new array, or in place under
  the affine discipline), with bounds checked by name.
- G0c foreign functions: `extern fn` declarations naming C symbols, of data
  types only (Int, Float, Bool, String, Array), behind an effect so a pure
  function cannot call one.
- G0d a `wasm32` build target (LLVM has the back end; the runtime needs a
  small WASI/browser host layer).

**G1. Vector and matrix mathematics (Essential), a library in Elya.**
`Vec2`, `Vec3`, `Vec4`, `Mat2`, `Mat3`, `Mat4`, quaternions: add, scale,
dot, cross, length, normalise, lerp; matrix product, inverse, transpose;
translation, rotation (axis-angle, Euler, quaternion), scaling; perspective
and orthographic projection, look-at. Needs only G0a. Every function is
checked by golden programs against hand-computed values.

**G2. Graphics as an effect (Essential: "graphics effect handlers").**
An `effect Draw` (clear, set a pixel, draw a triangle, present) that
programs perform; handlers decide where drawing goes. The first handler is a
software rasteriser writing an image file (PPM/PNG), deterministic and so
testable byte for byte; replay (record the effect's answers) comes free.

**G3. Meshes and the camera (Essential).**
Mesh generation in Elya: cube, sphere, plane, cylinder, torus, from vertex
and index arrays, with normals; a camera (position, target, field of view,
zoom, movement) producing view and projection matrices from G1. Rendered by
G2's software handler first.

**G4. The GPU interface and shaders (Essential, High).**
A handler for `Draw` that renders on the GPU, through G0c to a portable C
API (WebGPU's `wgpu-native`, or OpenGL with GLFW for the window). Shaders
first as WGSL/GLSL source strings passed through; later, shader functions
written in a subset of Elya and compiled to WGSL.

**G5. Web rendering (Essential).**
G0d's wasm32 build plus a small JavaScript host: the browser's WebGPU (or
canvas 2D as a fallback) behind the same `Draw` effect, so one program
renders natively and in a page.

**G6. Scene graph, lighting and shadows, animation (High).**
A scene graph (nodes with transforms, parents, children, culling); lights
(directional, point, spot), Phong/Blinn and then PBR shading, shadow maps;
an animation engine (keyframes, easing, tweening, skeletal later), time
supplied by an effect so animations replay exactly.

**G7. Physics (Medium).**
Rigid bodies, gravity, collision detection (spheres, boxes, then meshes
through a broad phase), impulse resolution, a fixed-step integrator.

**G8. Ray tracing and AI integration (Advanced).**
A CPU ray tracer in Elya (it needs only G1 and G2's image handler, so it can
come early as a demonstration), then GPU ray tracing where the API allows.
Generating scenes from natural language needs a network effect (HTTP) to
call a model, and a scene description the model can write.

## Order

After the driver and stderr slices of retiring Rust: G0a, then G1 and G2
(both pure Elya plus an image file, fully testable), G3, then G0b and G0c,
G4, G0d and G5, then G6, G7, G8. While Rust's compiler exists, a new builtin
(G0a, G0b, G0c) has to be added to both compilers; the library phases (G1,
G2's software handler, G3, G6–G8's logic) are written in Elya once.
