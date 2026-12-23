# Existential types (design)

Date: 2026-12-23. Status: done (phase 5).

`type Drawable = any(Area, Show)`: a value of some type with instances of
the classes, the type itself hidden.

- **X1, syntax.** `any(Class, ..)` after `=` in a type declaration, with no
  type parameters. The parser makes a type of one constructor, so names,
  modules and clashes are a type's, and a function `any$Drawable` with the
  classes.
- **X2, expansion.** `selfhost/exists.elya`, called by the resolver once
  the program is linked without errors, so a class may be another file's.
  Each becomes a type of closures, one a method; `pack$Drawable`, generic,
  with `where` its classes, which makes them over a value; and instances of
  the classes that call them. A use of `Drawable` as a value is renamed to
  `pack$Drawable`. The checker and every later pass see an ordinary program.
  A superclass's methods come too.
- **X3, what a class may have.** Each method takes one value of the class's
  type and gives it back alone or not at all, with no other type variable:
  the closures are not generic, and two values may hide two types. Else
  E0444 at the declaration.
- **X4, opacity.** The constructor is `Drawable$`, which no program can
  write; a pattern `Drawable(x)` is E0444.
- **X5, spans.** The checker's tables are by span, so each made node has
  one of its own, from the declaration's start to past its end; a
  diagnostic there is moved back to the declaration.

With it, the instance checks of the type checker (E0440, E0441) read
another module's classes, instances and `where` clauses, by the names the
linked program has; until now those were found only by the build.

## Checks

Golden programs `any_types` (also a board program), `any_types_step`,
`any_types_super`, `any_types_refused`, `any_types_opaque`,
`any_types_linear`, `any_types_no_instance`; the command-line test
`any_types` (a class, instances and types across files, and both cross-file
errors).
