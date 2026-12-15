# Elya: arrays given to C (pinned memory, first slice)

Date: 2026-12-15. Roadmap: group 1's "pinned memory, for C libraries and
GPUs" and the foreign function interface (F1), so native numeric libraries
can work on Elya's arrays.

## A1 The pointer

An array is one object, `[tag][length][capacity][elements…]`, one word per
element (spec 2026-11-14-elya-arrays-and-borrowing D6). An `Int` element is
an `int64_t` and a `Float` element a `double`'s bits, so the elements are
already C's `int64_t[]` and `double[]`. An extern parameter of type
`Array(Int)` or `Array(Float)` is passed as a pointer to element 0 (`gep
i64, ptr a, 3`): nothing is copied.

It is pinned for the call: the collector moves objects only when Elya
allocates, and nothing between taking the pointer and C's return allocates
(a string argument's C copy is `malloc`'s). C must not keep it after.

Other arrays (Float32, Float16, BFloat16, strings, data, which are words of
something else) are refused by name when the program is built.

## A2 Who keeps the array

- A `borrow` array parameter is lent: the affine pass reads every argument
  of an extern call as borrowed, so a borrowed array may be given, and the
  caller keeps it. C may read it, not write it.
- An array **result** means: C returns `void` and wrote into the first array
  it was given, which is the result. That parameter must be owned (no
  `borrow`), so the caller gives it up and gets it back written; refused
  otherwise when parsed (E0100). This is the linear array's rule (one owner,
  updated in place) carried across the call.

## Checks

`tests/cli/extern_arrays.sh`: a sum read from a borrowed `Array(Float)`, the
same array kept and then scaled in place by C and given back, an element
read after, an `Array(Int)` of 100,000 summed; a borrowed array given back
refused; an `Array(Float32)` refused by name. `extern_link`'s refusal text
now lists the array types.

## Later

Packed Float32 (and smaller) arrays, so `float *` works too; arrays of
data as C structs; a GPU's buffers.
