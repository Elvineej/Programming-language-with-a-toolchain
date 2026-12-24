# Arrays C keeps (design)

Date: 2026-12-23. Status: done (pinned memory). First slice: spec
2026-12-15-elya-arrays-to-c, for the length of one call.

- **P1.** `elya/pinned`: `must type Pinned(a) { Pinned(Array(a)) }`, `pin`,
  `unpin`. An extern parameter of type `Pinned(Int)`, `Pinned(Float)` or
  `Pinned(Float32)` is a pointer to element 0, as the array's is.
- **P2, why it stays.** The collector moves nothing, so an array is pinned
  while it is alive. A `must` value is used on every path, last by `unpin`,
  so it is a root until then; `region.unpin` names the array in a line of its
  own (what is still needed is read from the lines), so this holds when nothing reads what
  `unpin` gives. Arenas are pure and `pin` performs
  `IO`, so a pinned array is never an arena's. No list of pinned objects: one
  was written, and leaving it out changed no result.
- **P3.** The compiler reads the type by its name and shape; another type
  named `Pinned` is E0211.
- C must be done before `unpin`; nothing can check that.

## Checks

CLI `pinned`: C writes long after its call, 2 million cells collected in
between; one never read again; one forgotten refused. The same program with a
plain array against the rules reads something else (0 of 2 right).
