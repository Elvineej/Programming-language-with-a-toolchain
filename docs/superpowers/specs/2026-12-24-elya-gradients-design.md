# Gradients made by the compiler (design)

Date: 2026-12-24. Status: done (reverse mode).

`float.derivative` finds one slope for the cost of a few calls, so a function of a thousand numbers took a thousand of them.
`float.gradient(f, x)` finds the slopes by every Float in `x` at once, `f` a pure `fn(t) -> Float`, and gives them as a `t`: in the
places the Floats had, the rest as it was.

- **G1, the same copies.** `selfhost/derive.elya` makes copies in which a Float is a pair. For a slope the second is the slope; for a
  gradient it is a place on a tape (0: it does not move). The rules are the same: each step's rule at slopes (1, 0) and (0, 1) says how
  much it moves by each of the two it was made from, which is what the tape keeps. The copies are `g$r`, beside `g$d`.
- **G2, the tape** is the runtime's (`elya_tape_*`): 32 bytes a step, only for values that move. It is read once from its end. Gradients follow
  one another, so one is enough.
- **G3, the shape.** A function for each type goes through `x`, giving each Float its place, and another through it again, putting
  the slopes in. Lists, arrays (`Frozen` too) and declared types; not a function with a Float in its type.
- **G4.** A `float.derivative` inside is copied like any other code, which gives slopes of slopes. A gradient inside a gradient or a
  derivative is refused by name: the inner tape would have to move.
- An array from around `f` is lifted too now, for `float.derivative` as well.

## Checks

Golden `gradients`: by hand, against `float.derivative`, a hundred thousand numbers at once, slopes of slopes.
