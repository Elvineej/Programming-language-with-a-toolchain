# Results that never reach the heap (design)

Date: 2026-12-23. Status: done (escape analysis; first slice: spec
2026-12-15-elya-inlining). `selfhost/returns.elya`, after inlining, before the
CPS passes.

- **V1.** Where `f`'s result is a `match`'s subject, or bound by a `let` whose
  body is that `match` and used nowhere else, `f$r` is called instead: `f`
  with each constructor it ends in replaced by leaving its fields in
  `@elya_ret` (eight words) and returning its place in its type. The `match`
  tests the place and loads the fields its patterns name.
- **V2, safe because at once.** Between the last store and the loads there is a
  return and a comparison: nothing allocates, so nothing is collected, and
  nothing else writes the area.
- **V3, which functions.** Every way out is a constructor, or a call of another
  such function, which stays a jump. Not one that takes a continuation, ends
  in a closure's call, or may end in a value made elsewhere (already on the
  heap). Types of 8 constructors and 8 fields at most; patterns of variables
  and wildcards.
- **V4, which are worth it.** A second body is made only if the first is not
  needed any more, or is small (40 nodes). Without this rule the compiler's IR
  grew by 29% and it was no faster; with it, 4%.
- **V5.** `let p = P(a, b)` where `p` is only ever taken apart: `a` and `b` are
  bound, and each `match` is the arm it would pick.

## Results

50 million calls: a function that gives a pair, 340 ms to 223; one that gives
`None` or `Some`, 345 to 148.

Not yet: a value passed to a function that only takes it apart; nested
patterns; a closure that is only called.

## Checks

Golden `returned_values` (also a board program) and `unbuilt_values`, both
with the output of the compiler before this.
