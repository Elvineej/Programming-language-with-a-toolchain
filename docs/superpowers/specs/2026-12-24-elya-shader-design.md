# Shaders, and windows drawn by the graphics card (design)

Date: 2026-12-24. Status: done (phase 7, GPU and web rendering, shaders: the last of the roadmap's first list).

- **S1, `gpu.shader(f, k)`**, a builtin: `k` is given `f` as a text and the numbers `f` reads from around it. `elya/shader` keeps
  these with the same picture made by `array.build`, for where there is no card.
- **S2, functions handed on.** A function that gives one it was given to `gpu.build` or `gpu.shader`, or to another that
  does, is written out where it is called, its function in it (`flat.lent`). So `shader.of` is library code.
- **S3, the text** is the kernel writer's third dialect (`selfhost/kernel.elya`), beside LLVM's and OpenCL C: GLSL, words
  kept as `int`, a `Float` as a `float`'s bits. It is made before small functions are written out, while `elya/math`'s have
  their names: the card has those of its own. Int's checks are for 32 bits; what stops sets a flag, and the point is magenta.
  `#version` and the precision are left to whoever compiles it, as a page and a desktop want different ones.
- **S4, the numbers read** are words told one by one, with a line of `f` and `i` at the text's start. An Int that has not 32
  bits makes that frame the program's own.
- **S5, the desktop** (`runtime/opengl.c`): OpenGL found while running, on Windows and X11. The version-3.3 compatibility
  kind, which has both GLSL and the plain way of drawing corners. A driver without it is not used. On X11 the card's window is one
  within ours, as it may need a visual of its own.
- **S6, a page**: WebGL 2 on a canvas of its own, copied to the window's. The program asks (`card`) and is told, with each
  frame's input, whether there still is one.
- **S7, `window.run`** now lists what `Draw` does (`draw.listed`: corners, and runs of one kind) for the card when there is one, and
  fills triangles itself as before when not. At the window's own size, so a larger one is sharper.
- **S8.** With `ELYA_HEADLESS`, as in tests, no card is asked.

Compared, point by point, by Mesa's OpenGL, under Wine, and in Chromium: the drawing differs only in how a line's steps round;
twenty shaders of all the operations and `elya/math`'s functions only where a Float is cut to an Int on the very edge.

Not here: arrays in a shader (textures), corners moved by a shader, a Mac's window.
