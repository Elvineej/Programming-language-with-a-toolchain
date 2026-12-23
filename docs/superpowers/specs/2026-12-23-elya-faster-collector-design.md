# A faster runtime: the collector, strings, name tables (design)

Date: 2026-12-23. Status: done.

The compiler's own passes took 8.0 s on itself (`elya build`, clang left
out); 4.3 s after this. The whole build, clang and all: 40 s to 30, with
`--quick` 14 s to 8. What was measured (a sampling profile, and
callgrind) and what was done:

- **F0, inference once.** The lowering inferred every type again; it now
  takes what the checker found (`check_parts_full`'s `recs`). 8.0 to 6.8 s,
  the generated code the same to the byte.
- **F1, marking.** A pointer's page was looked up twice and its slot found
  by a division. One lookup, the last chunk tried first, and a
  multiplication by the slot size's inverse, kept in the page.
- **F2, sweeping.** Without the stress mode, a page is swept from its mark
  bits alone, not by a walk of its free list, and a page nothing marked is
  given back unwritten. `ELY_GC_STATS`' `freed` counts large objects only
  outside the stress mode.
- **F3, the worklist** hands an object to the cache eight objects before it
  scans it.
- **F4, allocation** clears a small object by stores; clang had made the
  loop a call of `memset`, 97 million times.
- **F5, string literals are constants** of the program, laid out as the
  heap has strings, where each evaluation allocated a copy: `n == "abs"`
  allocated. The collector already passes over a pointer that is not the
  heap's. They need no root. Not on boards, where flash is not always read
  by the byte: there they are copied as before.
- **F6, string equality** compares the lengths in the program's own code
  and calls the runtime only when they are the same; the runtime compares
  up to 64 bytes by words.
- **F7, `selfhost/names.elya`**, a table by name's hash, for the emitter's
  functions, constructors and type instances and the lowering's
  constructors: a walk of a list for each expression before.

A collection at three times the live size instead of two gains 4% for 14%
more memory: left at two.

## Checks

The stress mode sweeps as before. A sample of the golden programs (one in
six) was run with `ELYA_GC_STRESS=7` and without: 206 print the same; those
that did not finish in 60 s under stress were left out. The stress mode does
not take F2's sweep; the golden programs and the compiler itself do. The fixed
point holds.
