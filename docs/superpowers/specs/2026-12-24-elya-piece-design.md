# Pieces of arrays (design)

Date: 2026-12-24. Status: done.

A row of a table or the end of a list of samples was copied to be given to a function. `elya/piece`'s `Piece(a)` is a part of a
`Frozen(a)`: the array, where the first element is, how far the next is, how many there are.

- **P1, a library type.** An array that is frozen is never changed and is freed by the collector once nothing holds it, so a
  piece needs no rule of its own. Columns and every k-th element are pieces too, as is a piece backwards; a piece of a piece is one.
- **P2, no cost in a kernel.** `kernel.elya` could read an array it takes from around it, but not one inside a value. A value of
  one constructor is now taken apart where the kernel is called, arrays included, and inside the kernel such a value is its parts
  (`KnT`), so `array.build(n, fn(i) { piece.get(p, i) *. 2.0 })` runs on every core or on a card.
- **P3, stopping.** `fail.stop(..)` inside a kernel stops that element; the program's own loop then runs and gives the message.

A read is checked against the piece, then against the array. Not here: a piece of an array that is still being changed, which the borrow checker
would have to keep apart from its owner (`array.update` changes one row in place already).
