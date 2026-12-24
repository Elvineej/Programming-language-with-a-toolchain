# Solid bodies (design)

Date: 2026-12-24. Status: done (phase 7).

- **P1, a world is a value**: the pull, the bodies, and how hard each touch pushed last. In a
  step the bodies are in arrays, changed in place; between steps they are a list.
- **P2, shapes**: a ball, a block, a half space. Two blocks by the 15 ways that can part them,
  then one's side cut to the other's, or the place where two edges are nearest.
- **P3, the solver**: parts of at most 1/240 s. In each, speeds are changed by pushes at the
  touches, one after another (4 rounds, up and down in turn), beginning from the last part's; the bodies
  are moved; then 2 rounds more take back the speed that only parted them. Grip is at most
  the pushing times the two grips' middle. A touch begins a centimetre before the bodies meet,
  so that a corner does not come and go, but not for what comes fast, which would not bounce.
- **P4, free turning** keeps the angular momentum exactly (the spin is found from it at the
  middle of the part and at its end).

Without the last part's pushes a tower of ten fell in seconds; with them, and touches that
give a little, it stood for a minute of steps and did not move at all.

## Checks

By hand: a block sliding to a stop (0.4% off), down a slope (exact), held on one; a ball rolling
down (0.1%), set down spinning (0.05%), bouncing (1%); two balls head on (exact). A free block's spin that
turns over goes to SciPy's as the step gets shorter. Forty bodies in a box: all inside, at rest in
six seconds; 2.6 ms for a sixtieth of a second.

Not here: joints, other shapes, bodies at rest left out, a grid for the pairs.
