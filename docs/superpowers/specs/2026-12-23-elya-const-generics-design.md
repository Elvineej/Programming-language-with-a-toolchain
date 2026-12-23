# Sizes in types (design)

Date: 2026-12-23. Status: done (phase 5, const generics).

A type can be parameterised by a number, so that a vector's length and a
matrix's shape are checked. The checker already unifies types by name and
the monomorphiser already makes one copy of a function for each type it is
used at, and both treat a parameter no field uses correctly. So a size is a
type whose name is a number, `TCon("3", Nil)`, and the work is in what may
be written where.

- **G1, declarations and arguments.** `type Vec(n: Int, a)` declares a size
  parameter; only `Int` may follow the colon, only a `type` may have one. A
  non-negative integer literal is a type argument, by its value (`05` is
  `5`). The parser records the parameter as a function `size$Vec$n`, as
  `where` and superclasses are recorded, so `DType` does not change.
- **G2, kinds.** A parameter's kind (`KP`) says whether it is a size. A size
  position takes a number or a lowercase name (in a declaration, one of its
  own size parameters); a type position takes no number and no size
  parameter. Every mistake is E0400 at the argument.
- **G3, reading a size.** `int.of_size(n)`, `n` one of the signature's
  names. The parser makes it a call on a function whose parameter's type is
  `$Size(n)`: the name then resolves, unifies and is monomorphised as any
  other type annotation is. The monomorphiser puts the number in place. A
  `n` that no call decides is refused by name when the program is built, as
  a class method without its instance is; so is a type's variable.
- **G4, equality.** A size is data: `==` works on a sized type whose fields
  are data.

Sizes are checked where signatures state them. A constructor's contents are
not counted.

Not done: arithmetic on sizes, constants' names as sizes, sizes of effects
and classes, partly applied constructors in instances (`Functor(Vec(3))`;
an existing limit of any type of two parameters).

## Checks

Golden programs `sizes`, `sizes_everywhere` (closures, recursion, `==`, an
effect's operation), `sizes_mismatch`, `sizes_refused` (each G2 and G3
error); the command-line test `sizes` (another module's sized type, the
build's refusal). The guide: `docs/guide/sizes.md`.
