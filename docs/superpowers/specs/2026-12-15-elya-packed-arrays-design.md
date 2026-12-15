# Elya: packed arrays of small floats

Date: 2026-12-15. Roadmap: group 1's "unboxed numeric arrays". An
`Array(Int)` and an `Array(Float)` were already unboxed (one word per
element, no pointers); an array of a small float spent a word on each.

## P1 Layout

`[tag][length][capacity][elements…]` as before, the capacity still counted
in elements, the elements packed: a Float32 4 bytes, a Float16 or BFloat16
2 (the low bits of its word, as the value is held). The object has
`3 + ceil(capacity × size / 8)` words. Its tag is the string's: nothing in
it is traced. The collector sizes an object by its slot (size classes), not
by its header, so nothing there changes.

## P2 Code

`array.new`, `push`, `set` and `get` on a packed element type call
`elya_array_*_w` with the size; `length` is the same word. Other arrays'
code is unchanged, byte for byte.

## P3 C

An `Array(Float32)` goes to an extern function as `float *` (spec
2026-12-15-elya-arrays-to-c); Float16 and BFloat16 arrays are refused by
name there (C has no standard type for them).

## Checks

`tests/golden/elya-only/packed_arrays.elya` (also a board program): 1,000
Float32s pushed, summed, set; Float16 and BFloat16 arrays grown past their
first capacity; its expectation recorded by the compiler before this change,
whose arrays were a word per element. `tests/cli/extern_arrays.sh` sums an
`Array(Float32)` in C.
