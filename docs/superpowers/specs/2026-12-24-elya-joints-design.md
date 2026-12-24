# Joints and more shapes for solid bodies (design)

Date: 2026-12-24. Status: done (phase 7). After `-physics`.

- **J1, shapes**: a pill (all that is so near to a line), and a solid: the hull of some points
  (`elya/hull`), of which a can and a cone are made with 20 sides. A solid's middle and how hard it is
  to turn come from its sides; it is turned to its own axes, so that the solver stays as it was.
- **J2, touches**: a pill is balls where it is nearest: both ends, and between them one more. Two solids, or
  one and a block, are parted along a side or two edges as blocks are, and one's side is cut to the
  other's; of many corners the eight outermost are kept. Two blocks, balls and the ground go the
  old way and give the same numbers as before.
- **J3, a joint is ways in which it holds**, each like a touch: a pin has 3, a hinge 5, a weld 6, a
  rope, a rod and a spring 1. They are solved in the same rounds before the touches, begin with
  their last pushes, and give a little. A rope only pulls. With joints there are twice as many rounds.
- **J4, a spring** is solved with the speed it will have, so none is too stiff for a step.
- **J5, two that are held together do not touch**: a hinge is usually inside both.

## Checks

By hand: a pendulum's swing and a stick's on a pin (0.0%), a spring (0.1%), a slack rope and then a tight one, a weld
turning, a door, a pill rolling down (0.1%). A solid with a block's corners falls as the block does. Every pair of
shapes rests at the right height. Hulls against SciPy's: 20 of random points, volume, middle and turning.

Not here: motors, joints that stop at an angle, hollow solids.
