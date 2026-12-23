# Inclusions that wake (design)

Date: 2026-12-23. Status: done.

A call whose row is still a phantom leaves a pending inclusion: what the
row comes to hold must reach the caller's. The checker visited every pending
inclusion after each lambda, so many closures in one body cost the square
of their number (`scripts/scale.sh`'s `closures`, in KNOWN since
2026-12-12). Rust's queue visited only those whose rows had changed.

- **W1** An inclusion is settled when the destination has the source's
  labels and the source's tail is closed, a phantom, or the destination's
  own. The destination's labels only grow, so another visit does nothing
  until the source's tail is bound or loses its phantom mark.
- **W2** A settled inclusion waits on that variable (`Pm`, with the mark);
  `set_row` and `set_phantom` wake what waits there (`Pend`).
- **W3** The order is as before: inclusions are numbered, a pass visits the
  awake ones by number, one woken ahead is in the same pass, one woken
  behind in the next. The passes end as before.
- **W4** An inclusion not settled after its visit stays awake.

1,600 closures: 2.1 s to 0.24 s. KNOWN is empty.

## Checks

The dump of the inferred types and diagnostics, the compiler before against
the compiler after: the same for every golden program and source file, and
for 8,000 random programs (about half with E0423) of nested lambdas,
handlers, and function values called and then joined with others. The
comparison finds a wake-up left out in either place of W2 (191 of 1,500
programs each); its first version did not, never joining a value already
called. Two of the programs that find them are golden
(`inclusions_wake_1`, `_2`), recorded by the compiler before.
