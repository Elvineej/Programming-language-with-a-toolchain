# Higher-kinded type classes (design)

Date: 2026-12-19. Status: done (first slice). The roadmap's "higher-kinded
types", phase 5.

## K1. The surface

- In a function's or a class method's annotation, a lowercase name applied
  to arguments, `f(a)`, is a type variable applied: the checker's
  `TCon("$app", Cons(f, args))`.
- `instance Functor(List)` names a constructor without its arguments. The
  parser wraps the instance marker's parameter type as `$partial(List)`, and
  the checker reads it as `TCon("List", Nil)` (no arity check there only).
- Substituting the class's variable into an instance method's annotations
  (typed instances, C6) turns `f(a)` into `List(a)`; the class's witness
  parameter may be `f(a)` as well as `a`.

## K2. Normal form

`head` (and so `resolve`) turns `$app(C(ys), as)` into `C(ys, as)` as soon
as the head is known.

## K3. Unification

`f(as)` against `g(bs)`: the heads, then the arguments (same count).
`f(as)` against `C(ys)` with at least as many arguments: `f` is `C` with the
arguments before, the rest unify pairwise (`f(a)` and `Map(String, Int)`
make `f` `Map(String)`). Anything else is a type mismatch, printed with the
application (`expected a(b), found Int`).

## K4. Instances

The monomorphiser's `match_ty` binds an applied variable the same way, and
`sub_ty` normalises after substituting, so the witness's head names the
instance (`List`).

## K5. Type declarations

`type Labelled(f) { Labelled(String, f(Int)) }`: the checker's declaration
elaborator and core's `ann_to_ty` read an applied parameter as `$app`, and
every place that instantiates a declaration's fields (emit's `inst_ty`,
rows' `g_inst` and `s_ty`, any's `substs`, mono's `sub_ty`) normalises
after substituting.

## Not yet

Kinds checked (a
constructor given too many arguments through a variable is a mismatch, not
a kind error).

## Checks

tests/golden/elya-only/higher_kinds (Functor over List and Maybe, a
`where Functor(f)` function), higher_kinds_mismatch, higher_kinds_data.
