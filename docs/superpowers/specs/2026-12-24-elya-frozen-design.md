# Arrays that are shared (design)

Date: 2026-12-24. Status: done.

An `Array` is linear, so it can be changed in place, and so no two values can hold one. What is made once and only read
after (a tensor, a table) had to be a list or be passed around by borrowing.

- **F1.** `array.freeze(xs)` consumes an `Array(a)` for a `Frozen(a)`, an ordinary value. `frozen.get`, `frozen.length`. The element must be free to copy
  (E0437). `Frozen` is the compiler's name (E0211).
- **F2, no cost.** Nothing is copied or marked: only the checker knows a `Frozen(a)` from an `Array(a)`. `sized.erase`, after monomorphization, makes the
  type an array's, `freeze` its argument and the two reads an array's. So kernels, the emitter and the collector know nothing new.
- Why that is sound: the one owner gave it up, and no operation that changes an array takes a `Frozen`.
- No `thaw`: an `array.build` over it is one line.

Not here: an instance of a class for both `Array` and `Frozen` of the same type; patterns.
