# Types that depend on values (design)

Date: 2026-12-23. Status: done (dependent types), over whole numbers: a type
may name a value of type `Int` that the program only knows as it runs. After
specs 2026-12-23-elya-const-generics, 2026-12-24-elya-size-sums and
2026-12-24-elya-gadts, whose equations it uses.

- **D1, parameters.** A parameter `n: Int` whose name is a size in the
  signature has the type `$Int(n)`, the `Int` that is that size. Only a
  parameter or a constructor's field has such a type: in the body `n` is an
  `Int`, and the environment keeps its size beside it. So no `Int` can become a
  size unseen, by a type variable or a function's type; a function with such a
  parameter can only be called (E0448).
- **D2, arguments.** A size is read from how an argument is written: a number, a
  name, sums, and differences no less than 0. A name bound to any other `Int`
  has a size of its own, unknown and equal to nothing else; any other
  expression one of that use's own. A function that takes a size looks that it
  is not below 0 and stops the program otherwise: the checker takes `n + 1`
  never to be 0.
- **D3, tests.** In a branch of `if` where two sizes are equal, they are for the
  checker (`gd_given`, as in an arm that takes a GADT apart); where one is not
  0, it is 1 more than another. Over when the branch is.
- **D4, constructors.** `Some(n: Int, Vec(n, a))`: a field named as a size of
  another. The constructor is one that says its type, `Some(a)`, with `n` its
  own: made only with what fits, taken apart as an unknown size that cannot
  leave the arm (E0446).
- **D5, erased.** The monomorphizer binds a size that a function is given to
  `$dyn`, one for all, so recursion on it makes one copy; a sum with it is it.
  After it `selfhost/sized.elya` puts `$dyn` for every size argument of every
  type: a value's tag and layout never depended on one. `int.of_size` is
  resolved before; of a size only the program knows it is refused.

Not yet: `match` on a number as a test; products; types that depend on other
values than an `Int`; errors that name sizes by the program's names.

## Checks

Golden `dependent`, `dependent_pairs` (also a board program; results worked out
by hand), `dependent_refused` (each way to get it wrong), `dependent_below`.
