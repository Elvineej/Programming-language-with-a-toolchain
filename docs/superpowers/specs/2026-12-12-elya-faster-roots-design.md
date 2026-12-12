# A faster compiler in Elya: roots and the collection budget

Status: built. Part of retiring Rust: the compiler in Elya will be the only
one, and it checked itself in 12.4 seconds where Rust's takes 0.65. Now
2.2 seconds.

## Where the time went

`valgrind --tool=callgrind` on `elya check selfhost/elya.elya` (49.8
billion instructions): 80% in the runtime. `elya_gc_push` 24% and
`elya_gc_pop` 10% (the back end in Elya called each once per root, both
ways, around every call that may allocate); marking (`gc_gray_push`,
`gc_drain`) 22%; `gc_sweep_page` 12%; `elya_alloc` 10%.

## R1. Several roots in one call each way

A site with more than one root now makes one `elya_gc_reserve(k)` call,
which returns the k slots, then stores each root in its slot, and one
`elya_gc_drop(k)` after (`selfhost/emit.elya`, `push_roots`/`pop_roots`).
One root keeps `elya_gc_push`/`elya_gc_pop`. Nothing can allocate between
the reserve and the stores, so a collection never sees an unfilled slot.
Rust's back end is unchanged (it calls the old pair).

## R2. A larger budget between collections, hosted

A collection came when the words allocated since the last reached the
larger of 64K words and the last live level: the heap doubled at most,
and a program with a large live set marked it about once per its own size
allocated. Hosted, the budget is now twice the live level (the floor
unchanged, so every program's first collection comes when it did, and the
tests that need a collection still get one); on a board it is as before.
The heap peaks near three times what is live instead of two.

## Result

`elya check selfhost/elya.elya`: 12.4 s to 6.5 s; 26.9 billion
instructions. The output is the same program's: the golden programs, the
board programs, the CLI scripts and the fixed point are the checks.

## R3. The checker's linear lookups

Profiled again, the checker's own lookups were next, each a walk of a list:

- `fn_index` (the call graph's name to function) scanned every function for
  every name in every body: now a tree on the names' hashes, built once;
- the grants walk (`f6_find_type`) searched every declaration for each type
  named: it now searches only the type and effect declarations;
- the affine pass put each binding used many times by replacing it in
  place in a list, then sorted the list by insertion, both quadratic: now
  consed, merge-sorted and its newest of each key kept, then built into a
  balanced tree the checker's `me_get` searches;
- `lookup` walked the locals and then every top-level scheme: the top
  level's schemes are now one `EGlobals` entry at the environment's end, a
  tree on the names' hashes, refilled between SCC groups; the one walk of
  the whole environment (`env_mentions`, for an escaping type's message)
  reads the tree's names, each once, as the list's walk did.

`elya check selfhost/elya.elya`: 6.5 s to 2.2 s (12.4 s before R1). The
output is the same: the golden programs (diagnostics included), the board
programs, the CLI scripts and the fixed point.

## R4. A build

`elya build selfhost/elya.elya` took 51 s (Rust's: 25 s), 23 s of it clang.
Callgrind on the rest (128 billion instructions, clang not traced):

- `emit.tables`, three quarters of it: the GC descriptor table's text was
  built by appending each row, and each unused row, to the whole text so
  far (`r <> s`), quadratic in the tags. The rows are now pieces in a list,
  joined once through a buffer;
- `gc_take_run`, a sixth: a large object searched a fragmented chunk's
  every page for a free run, each time. A chunk now remembers the shortest
  run it was found not to have, and is skipped for runs as long until it
  is given pages back.

A build of the compiler: 51 s to 33 s, of which clang is 23 s.
