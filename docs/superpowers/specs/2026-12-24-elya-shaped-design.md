# Tensors with their sizes in the types (design)

Date: 2026-12-24. Status: done.

`elya/tensor` knows its sizes when the program runs, so a product of the wrong tensors stops the program. `elya/shaped` is
the same tensors with their sizes in their types, so it is a type error.

- **Z1, over the tensors there are.** `Grid(r: Int, c: Int)` holds a `Tensor`; so do `Stack` (pictures: how many, colours,
  rows, columns) and the taped `GridVar` and `StackVar` of `elya/learn`. Each function is a signature over `tensor`'s own; nothing
  is calculated differently, and `tensor_of` gives the tensor back. A tensor whose sizes are not known in advance becomes an
  `AnyGrid(r, c, g)`: matched, its sizes are names, which `if c == k` can compare.
- **Z2, sizes a later argument tells.** `conv(a: Stack(n, p, r + k, c + l), w: Stack(q, p, k + 1, l + 1))`: `r + k = 8` alone
  does not say `r`. Where the parameters' types have sums of sizes, the arguments whose sizes are single names are made equal first
  (`sums_first`, `tell_all` in `selfhost/check.elya`), then all of them in their order, so messages are the first wrong argument's as before.
- **Z3, a signature's sizes are kept apart.** `fn f(a: Grid(r, c), b: Grid(s, c)) -> Grid(r, c)` used to be generalized over
  one size when its body made `r` and `s` one, as it is for types: the function then took less than it says, and its callers got the error.
  A function whose signature is written in full and has sizes now has rigid names for them while its body is checked
  (`gd_scheme`), so the error is in the body. Types without sizes are as they were.
- **Z4.** A constructor whose only fields are sizes (`Grid(r, c, ..)` with none left) no longer meets E0446's
  "has no parameters": that is for types declared without any.

Kernels read tensors through `Grid`, so nothing is slower.

Not here: a size for each of the tensor's own any number of dimensions; broadcasting other than one row or column over a grid
(`add_row`, `mul_col`), which is asked for by name.
