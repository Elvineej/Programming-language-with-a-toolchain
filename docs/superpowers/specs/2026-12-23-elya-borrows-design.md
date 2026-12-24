# Borrow checking: parts, places and arrays of linear values

Builds on 2026-11-14-elya-arrays-and-borrowing (D3 to D5, D8). Status: built.

- B1. `match` on a borrowed name borrows; on an owned one it consumes, as
  before. `match borrow p` borrows a place `p`: a name, or `array.get(p, i)`.
  `let borrow x = p`, then the rest of the block, is `match borrow p { x ->
  { .. } }`. In the tree it is a unary `borrow`, gone in Core.
- B2. A pattern's name in a borrowing `match` has an owner, the binding the
  place starts from (or that binding's own owner). Reading it is reading the
  owner at that moment, so D3's one rule, no read after the consuming use,
  covers it: a borrow lives as long as it is read, not to the end of a scope.
- B3. Any use of such a name but a borrow is giving it away (E0439), if its
  type is linear; a part of any other type is copied, as values are.
- B4. Arrays may hold linear values. What must be duplicable is now the element
  `array.get` takes out, not every element of an array made: `array.get` in a
  place takes nothing out. The read of `array.get(xs, i)` given to a `borrow`
  parameter is at that call, after its other arguments.
- B5. `array.update(xs, i, f)` takes an element, gives it to `f`, puts the
  answer in its place. Nothing else can hold `xs` meanwhile, so it is held
  across `f`'s effects: `f` cannot perform a `multi` one (E0429, E0437). A
  function written there is part of the body it is in: it runs once.
- B6. A must type cannot be in an array: letting go of the array, or setting an
  element, would lose it. Borrowing one is not using it.

Checked by a fuzzer that writes functions changing arrays in place and reading
what was borrowed from them, against a model that copies every value: of 5,865
accepted, none printed otherwise; with B2's rule off, 25 of 190 did.

Not here: a function that gives a borrow back; `borrow` in a function's type;
a borrow used in a function made with `fn`, but for `array.update`'s.
