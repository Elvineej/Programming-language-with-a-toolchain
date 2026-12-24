# Bodies that bend (design)

Date: 2026-12-24. Status: done (phase 7). After `-covers`.

- **K1, joints have names**, each hangs on an earlier one and has a place in the standing body. A pose is
  how far all is moved and a turn for each joint; those not named are not turned.
- **K2, a skin** is a mesh whose points each go with the four nearest bones, by one over the eighth power of the distance.
- **K3, a pose between two** turns every joint the short way round, so `motion.along` makes a walk of four poses.
- **K4, a person** of round limbs comes with it, 1.8 high; any mesh may be used.

Checks: by hand, a joint's place after two turns; the standing pose gives the mesh back.

Not here: reading a body or its moves from a file, feet that find the ground.
