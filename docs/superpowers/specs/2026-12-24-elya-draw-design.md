# Drawing as an effect (design)

Date: 2026-12-24. Status: done (phase 7; G2 and G3 of the graphics roadmap).

- **D1, the effect.** `Draw`: `clear`, `triangle`, `line`, `pixel`. Corners are given as
  a camera's matrix leaves them (four numbers, before the division by w), so another
  handler may be a graphics card's.
- **D2, `draw.image`**, a handler that fills an array: a state of colours and depths
  passed from operation to operation, changed in place.
- **D3, each point once.** Places are whole 256ths of a point and the sides' tests are
  exact in Int; a middle on a side is the triangle's to the right or below. Shapes are
  cut at the near end, and at eight times the image's width where they go far to a side,
  so that the numbers stay small.
- **D4, colours and depth** change evenly in the world, not in the image (over w).
- **D5, PNG** in Elya: rows as differences from the row above, runs of one byte packed
  with deflate's fixed code.
- **D6, `elya/mesh`**: points, directions and triangles in three arrays; every shape is
  a `surface`. Sides facing away are left out before they are drawn.
- **D7, `elya/bytes`**, two C functions beside `elya/disk`'s, as text cannot hold any
  byte.

A checker fault met on the way: `{Put | e}` handled in a function whose result was
written `{| e}` left `Put` in e (`add_row_labs`, where the ambient met the tail
without its labels). Golden: `handler_row_written`.

960 by 540, 5 shapes, 8,000 triangles: 43 ms; its PNG 70 ms.

Not here: pictures on surfaces, see-through colours, smoothed sides, a graphics
card (G4), shadows and a tree of shapes (G6).
