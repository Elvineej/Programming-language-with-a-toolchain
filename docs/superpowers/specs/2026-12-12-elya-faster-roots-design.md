# A faster compiler in Elya: roots and the collection budget

Status: built. Part of retiring Rust: the compiler in Elya will be the only
one, and it checked itself in 12.4 seconds where Rust's takes 0.65.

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

What is left, in order: allocation and sweeping (35%), marking (21%), and
the checker's linear lookups (`fn_index`, `me_get`, `f6_find_type`,
`lookup`, the affine tables: 17%).
