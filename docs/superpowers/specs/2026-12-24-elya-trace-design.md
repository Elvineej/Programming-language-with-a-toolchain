# Photos by following light (design)

Date: 2026-12-24. Status: done (phase 7, ray tracing).

- **T1, the scenes of `elya/scene`**, with two looks more, metal and glass. A ball is a ball here
  (`SceneBall`), not its mesh; everything else is triangles, taken from its mesh where it stands.
- **T2, one kernel** makes a point of the picture: all its ways of the light. So it runs on every
  core, and with `on_card` as OpenCL. Everything it reads is arrays of numbers.
- **T3, boxes in boxes**, cut where the two halves cost least (12 bins, three axes). A kernel has no
  stack, so each box says where to go on when it is hit and when not, once for each of the 8
  ways a ray leans: the nearer half first.
- **T4, light**: dull things throw it anywhere (more often straight up); shiny ones and glass part
  of it like a mirror (Schlick, 0.04 straight on); metal all of it, spread by `rough`. Lamps and suns are asked
  directly at every dull place, as `render` weighs them; their edges are soft. After three turns a way ends at
  random, and what is left counts more.
- **T5, chance** is numbered: point, way, turn. No order of work changes it. The first turn of a
  point's ways is spread evenly (R2).

`elya/math`'s sine of huge angles kept its table on the heap, so no sine could be in a kernel; it is
numbers now (300,000 angles of any size: the same bits), and `log2` and `log10` take no function.

## Checks

White things in an even white room, where they must not be seen: dull, shiny and mirror exactly,
glass 0.1% dark (ways end after 16 turns). The cores, OpenCL (pocl) and WebAssembly give the same bytes:
golden `trace_photo`. The example with 48 ways: 54 s at first; shadow rays that stop at anything, box tests of one
instruction a comparison and the better boxes make it 10.

Not here: bright spots behind glass; textures; fog; taking the grain out afterwards.
