# Units of measurement (design)

Date: 2026-12-23. Status: done (phase 5, dimensional types).

Units as Kennedy's (and F#'s): a unit is a product of base units to whole
powers, equal up to order, and inference solves equations between them.

- **U1, declarations.** `unit Metre`; `unit Newton = Kilogram * Metre /
  Second / Second`. The parser makes each a type of one constructor over
  Float, so modules, name clashes and visibility are the types' own, and a
  function `unit$Newton` that records the definition. A definition of
  something that is not a unit, or of itself, is E0400 at the definition,
  once. `unit` is a word only before an uppercase name at the top level.
- **U2, types.** `Float(u)`, `u` a unit, a variable, `1`, or units
  multiplied and divided (`*` and `/` in a type's argument, leftmost
  first). In the checker `$Q(u)`, `u` as `$u` of its factors and their
  powers; `head` puts a unit in its normal form and makes a `Float(1)`
  `Float`, so the rest of the checker sees Float where there is no unit. A
  user's type takes units as arguments (`Leg(Metre)`); a unit as a type is
  E0400.
- **U3, inference.** Two units are made equal by solving their quotient = 1:
  the variable of the least power takes what divides by it, with a fresh
  variable for what is left, until none is. The operators are on units when
  either operand is known to have one: `*.` and `/.` multiply and divide,
  the others want equal units. `float.sqrt` halves the powers, refused when
  one is odd. The unit's constructor gives and takes `Float(unit)`.
  `float.value` and `float.with_unit` leave and enter.
- **U4, erasure.** When inference is done `$Q(u)` becomes Float and a unit
  Unit, in the typed table Core reads and in the instance check (a `Float(u)`
  uses Float's instances). Core drops the constructor, in calls, as a
  function and in patterns, and the two builtins. After it nothing knows of
  units: one copy of a function for all units, the same code as with plain
  Floats.

An operator between two values of unknown type is Float's, as before
(2026-12-15-elya-small-float-operators): it depends on the order of
inference, so parameters should say their units.

## Checks

Golden programs `units` (also a board program), `units_inferred` (`a * a`
made `b * b * b`, a unit solved from two equations, handlers, `with any`,
closures, arrays), `units_refused`, `units_unsolved`; the command-line test
`units` (another module's units). `speed` with units and without compiles
to the same LLVM function.
