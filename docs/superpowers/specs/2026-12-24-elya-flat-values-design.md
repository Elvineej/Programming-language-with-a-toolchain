# Values that are only passed through (design)

Date: 2026-12-24. Status: done. `selfhost/flat.elya`, after the kernels, before the results that
never reach the heap. Not with `--quick`.

`add(v, scale(k, cross(a, b)))` made three vectors, two of them for the next function to take apart. The
first inliner (2026-12-15) sees a constructor only where its `match` is around it; here there is
another `match` or a `let` between.

- **L1, one name each.** Every name in a function is made the only one of its kind, so code can be
  moved over other code without a name meaning something else.
- **L2, first things first.** `let a = (let b = x  y)  rest` is `let b = x  let a = y  rest`, and the same for a
  `match` with one way. What is done, and in which order, stays.
- **L3, what a name is made of** is remembered for types of one constructor: a `match` on it takes the parts.
  So it is for what a `match` has taken apart, within its arm only.
- **L4, functions written out**: up to 60 nodes, with a value made of numbers (a vector, a complex number, a
  colour) in or out, and no closure, handler or call of itself in it; seven deep, 1,500 nodes in one function.
- **L5, what nothing reads is not made**, if making it does nothing else.

## Results

Forty bodies in a box: 24.8 million objects to 4.3 million, 7.7 s to 1.85, the same output to the last bit. The
compiler is 2% larger and as fast as before.

## Checks

240 random programs of clashing names, nested patterns, closures and functions in functions, 13,440
results: the same as without the pass. Golden `flat_values`.

Not yet: a value that two branches make; a value carried round a loop.
