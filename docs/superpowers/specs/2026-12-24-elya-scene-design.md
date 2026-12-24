# Scenes and light (design)

Date: 2026-12-24. Status: done (phase 7; G6 of the graphics roadmap).

- **E1, a value.** A `Scene` is a tree: things, lights, what moves them, two in one. It
  is made anew for each frame, so there is nothing to keep in step. A thing holds the
  function that makes its mesh, as arrays have one owner and a scene does not.
- **E2, light after shape.** `render` draws the things twice with `elya/draw`: what is
  there (20 bits for each of three parts, a mark for shiny and glowing) and which way
  it faces. A kernel then lights each point once: its place from its depth, lamps that
  fall off, highlights (Blinn), and a little light from the sky.
- **E3, shadows** of the first sun: how far things are as the sun sees them, in a box
  around what the camera looks at; nine points around the place are asked, from a
  little off the surface.
- **E4, light adds as light**: colours are squared on the way in, rooted on the way out.
- **E5, `elya/motion`** is pure functions of time. `follow` gives the same however the
  time is cut into frames.

A kernel can now read values such as a `Mat4` from around it (spec
2026-12-24-elya-kernels): the picture twice as fast, the same bytes.

Tried by hand-worked places: in the sun, in and beside a shadow, under a lamp moved by
what it is part of, a highlight. 640 by 360 with 12 things: 70 ms a frame on two cores
here, most of it drawing the shapes on one.

Not here: pictures on surfaces, see-through things, lamps' shadows, things in the camera's
view alone being drawn, bones.
