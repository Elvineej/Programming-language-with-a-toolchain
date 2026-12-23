# Strings and arrays read in the program's own code (design)

Date: 2026-12-23. Status: done.

`array.get`, `array.length`, `string.length` and `string.byte_at` were calls
of the runtime, as was `array.set`. Each program now has them as small
internal functions that clang always inlines, `--quick` included
(`elya_in_...`, `in_line` in `selfhost/emit.elya`).

- **A1** The index check is one unsigned comparison: a length is not
  negative. Out of range, the runtime's function is called with the same
  array and index and stops the program with the same words.
- **A2** One function for each width of element (8, 4 and 2 bytes).
- **A3** `array.set` of an element that is a pointer stays the runtime's: it
  has the arenas to see to. Of any other it cannot collect, so it needs no
  roots.

A sum of products over an array of a million `Float`: 4.1 to 1.6 s for 200
rounds.
