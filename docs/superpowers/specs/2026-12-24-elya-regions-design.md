# Regions, found by the compiler (design)

Date: 2026-12-24. Status: done (phase 6, region-based memory).

`sum(add(3, upto(100000, Nil)), 0)` is a number: every object made on the way
is garbage when it is known. `arena.run` (spec 2026-12-19-elya-arenas) says so
by hand; now the compiler finds it.

- **R1, found** (`selfhost/region.elya`, on Core, after ownership). A call that
  gives a number (`Int`, `Float`, `Bool` or a small float), of pure functions
  only, that runs a loop which makes things, and is not a function's last act
  (a loop must stay one). Only the innermost: none with another in what it
  calls. Not a call of `f$r`, whose number is a constructor's and whose fields
  wait for the caller.
- **R2, a region** is an arena at depth 1 of the ones there are:
  `elya_region_open(site)`, `elya_region_shut`. Nothing is copied out. Its
  first page is kept for the next.
- **R3, full.** After 8 MB what the call makes goes in the heap, and the region
  stays as it is until the call ends.
- **R4, collections in a full one.** The first is major. Then the region's
  objects are as old as any: a minor one passes them by, but for those written
  into since (`elya_gc_wrote` lists them too), and `elya_own` makes no more use
  of them. When the region goes, the listed objects of the heap may name it, so
  the next collection begins at the roots.
- **R5, only where it pays.** Collecting the young is cheap when all of it is
  dead: a call that makes little gains nothing from a region, and one that
  makes much garbage loses, as the region is fresh memory. What pays is a call
  whose objects live through a collection and die at its end. So a call is
  first watched: a region is given to it after it allocated between 256 KB and
  16 MB twice in a row. One that never does is asked only now and then; one
  that filled its region, never again.

Measured (best of nine, without and with): four lists of 100,000 for a sum, 969
and 669 ms; 20,000 texts for their length, 347 and 262; trees of 20,000, 417
and 459; short lists, a tree of 300,000, sorting: no difference.

`ELYA_REGIONS=1` gives every call one, for tests: a fuzzer of 170 programs, with
regions forced and filled, found no difference from the compiler before. (It
found the calls of `f$r`.) `--quick` builds, boards and WebAssembly have none.
