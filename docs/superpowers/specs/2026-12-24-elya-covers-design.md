# Pictures on things, and things seen through (design)

Date: 2026-12-24. Status: done (phase 7). After `-scene`.

- **V1, a picture** (`elya/picture`) is its size and a `Frozen(Int)` of colours, so it is shared without a copy, by
  kernels and shaders too. PNG files of every kind are read here, in Elya, except interlaced ones, which are refused with
  a reason.
- **V2, a look has layers**: `Covered` and `Faint` go around another look. A shape says how a picture goes on
  it: by sides, around, or around and along.
- **V3, faint things** are drawn after the others from the farthest to the nearest point, for each point of the picture.
  In `render` they throw no shadow.
- **V4, photos**: a way of the light goes on through a faint thing as often as it is faint.
- **V5, an array in a shader** is a texture of whole numbers, sent once and kept by what is in it. Eight at most.

Checks: the PNG reader against Pillow on 10 kinds, and damaged files refused; the card's picture against the
program's, at most 1 of 255 apart, with Mesa and in Chromium; pictures of earlier scenes unchanged.
