# A block's live names, found once (design)

Date: 2026-12-22. Status: done.

At each `let` in a tail the emitter keeps only the bindings the rest of the
block still uses. It asked `free_vars` of the rest at every `let`, so a
block's build grew with the square of its `let`s. A profile (callgrind) of
1,000 and 2,000 `let`s: `free_vars` and `free_list` 4.0 times, 27% of the
work at 2,000 without the allocations they make; everything else but one
small part of the affine pass, 2.0 to 2.1 times.

- `block_lives` walks a block once from its end: for each `let`, the names
  its value reads and the names its body reads besides its own (the body's
  free names less the `let`'s, before the value's).
- `emit_tail`, `cps_tail` and `clause_tail` make the walk at a block's first
  `let` and take one step of it at each next. A site's resumption carries
  the steps left (`SiteJob`, `TRest`).
- The names keep `free_vars`' order, so a frame's layout does not change.

## Checks

The IR of every golden program that builds, and of the compiler itself, is
byte for byte what it was. 4,000 `let`s: 4.0 s to 0.83 s (2,000: 0.68 to
0.39). A block of performs spends its time in clang, in proportion.
`scripts/scale.sh` no longer lists `long_block:build` as known.
