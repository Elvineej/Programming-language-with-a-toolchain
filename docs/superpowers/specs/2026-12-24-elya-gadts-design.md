# Constructors that say their type: GADTs (design)

Date: 2026-12-24. Status: done.

```elya
type Expr(a) {
  Num(Int) -> Expr(Int),
  IsZero(Expr(Int)) -> Expr(Bool),
  If(Expr(Bool), Expr(a), Expr(a))
}
fn eval(e: Expr(a)) -> a {
  match e { Num(n) -> n  IsZero(x) -> eval(x) == 0  If(c, x, y) -> if eval(c) { eval(x) } else { eval(y) } }
}
```

- **G1, syntax.** After a constructor, `-> T(..)`. Its names are the
  constructor's own, and every name in its fields must be among them, so a
  value's type tells what it holds (`any` types are for hiding one). `T` must
  have parameters, none of them a row. Errors: E0446.
- **G2, in the compiler** the type is a first field `$Is(T(..))`. A module
  without one is compiled as before.
- **G3, a function that takes one apart** and writes the types of all its
  parameters and its result has rigid type variables, and may call itself,
  and be called in its group, at other types. Its rows stay the group's, so
  no effect is lost. What its variables must be (duplicable, data) is asked
  again of such calls when the group is done. Without the types written, a
  constructor of another type than the first is E0446.
- **G4, an arm** knows that the constructor's type is the value's: a rigid
  variable is bound until the arm ends (`gd_given`, `gd_undo`). A variable
  still to be found takes the name (`a`), not what the arm knows (`Int`). The
  constructor's names that the value's type does not tell are types of the
  arm's own; a node outside with one in its type is E0446. The type wanted
  of a body or an annotated `let` is given to its branches one by one.
- **G5, exhaustiveness** reads the checker's types in such a module: a
  constructor that is never of a column's type is not missing, and one that
  is tells the types beside it. An arm that can never be is E0446.
- **G6, the back end.** Each copy of a function is at known types: the
  monomorphizer finds the constructor's names from the value's type and
  leaves out the arms of other types. A type's instance has the fields its
  constructors have there (`core.ctor_at`).

Why it is sound: an arm's body is checked under equations that hold whenever
the arm runs, and the copies' arms and fields are chosen by the same match of
types, so a value is read as it was made.

Not yet: `match x {}` for a type no constructor is of; rows as arguments.

## Checks

Golden programs `gadts`, `gadts_more` (results also worked out by hand),
`gadts_refused`, `gadts_own`, `gadts_coverage`, `gadts_linear`, `gadts_data`;
command-line test `gadts` (across files, recorded and replayed); the first
two on the boards.
