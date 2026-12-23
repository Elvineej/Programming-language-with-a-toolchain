# Generations (design)

Date: 2026-12-24. Status: done (phase 6, generational GC).

Marking everything that lives, again and again, was 30% of the compiler's
time building itself, with pauses of 130 ms. Most of it had not changed.

- **G1, sticky marks.** The mark bits outlive a collection: an object with
  one is old. A **minor** collection keeps them, so marking stops at every
  old object; what it does not reach of the young is free. A **major** one
  clears them first. Nothing moves, no bit is added to an object, and the
  sweep is the same but for keeping the marks.
- **G2, the barrier.** Elya's values do not change, so an old object names a
  young one only where the runtime wrote into it after it was made. There
  are three such places, found by reading every store in the runtime and in
  generated code: `array.push` and `array.set` in place on an array of heap
  values; a handler's frame as it is resumed (its parent and its next
  continuation); a multi-shot copy's frames, linked after they are all made.
  Each calls `elya_gc_wrote`, which lists the object once if it is old. A
  minor collection scans the listed ones too. Other code pays nothing.
- **G3, when.** After 128 Ki words, or twice the words the last collection
  looked at (roots, listed objects, what it marked) if that is more: so a
  deep stack or a large array written into costs a bounded share. Major when
  what is live has doubled since the last major one, when the list is full,
  or with an arena open.
- **G4, warm memory.** Only pages allocated from since the last collection
  are swept again after a minor one, and they are used first: a program with
  little alive goes round in the same megabyte.
- **G5, boards** are all major, as before: their region is small.

## Measured

| | before | after |
|---|---|---|
| 1M live nodes, much garbage | 2.30 s | 1.13 s |
| the same garbage, nothing live | 0.92 s | 0.97 s |
| the compiler checking itself | 1.89 s | 1.78 s |

The compiler's peak memory is as before (324 MB).

The scale check's `chain` (types that grow with the program) failed CI after
this: at n it was faster, at 2n the checker's own list searches, cubic there,
took what the collector saved. Long lists are now looked up by an integer map
(`Ints` in `selfhost/affine.elya`): 3.6 to 2.1 s at 800 links, 4.4 times what
400 take.

## Checks

Golden program `generations`; with each barrier taken out in turn it stops
under `ELYA_GC_STRESS` (every fourth collection there is major). All golden
programs with a window of 64 words instead of 128 Ki, and with a collection
at every third allocation. The compiler with the small window writes the same
code for itself.
