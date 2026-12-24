# Differential equations (design)

Date: 2026-12-24. Status: done (phase 7).

- **O1, any state.** A class, `State`: add, multiply by a number, how large. Instances for
  Float, `elya/geometry`'s vectors and `Both`, a pair; users write their own.
- **O2, Dormand and Prince's 5(4)**, the last rate used again as the next first. A step's
  error is measured against `tol * (1 + size of y)`; what is not a number is too far off.
- **O3, in between** by Shampine's formula of order 4: `path` and `until` do not shorten
  the steps. `until` halves the step's inside 60 times.
- **O4, no way on** (a step too short to move the time) stops the program by name.

Tried against SciPy's DOP853 at 1e-13: Lorenz's equations at 24 times, 3e-8 off with a tol
of 1e-10; Van der Pol's and a driven linear one at five tols, always within the tol.

Not here: stiff methods; events that go to 0 and back in one step; states of arrays.
