# Fewer roots (design)

Date: 2026-12-23. Status: done.

A call that may collect is given every pointer in scope as a root. In the
compiler built by itself that was 65% of the generated text (31 MB): most
of it values with two names, stored twice, or values nothing uses again.

- **R1** A value with two names is one root (`with_root`): 31.1 to 26.9 MB.
- **R2** When a definition is done, its lines are read backward with the
  values used after each (`fewer`). A call keeps the roots used after it,
  and, when it calls the runtime, those it is given; a function of the
  program (`call tailcc`) roots its own parameters. Branches only go
  forward, so one pass is exact. 165,000 roots to 87,000; 20.8 MB.
- **R3** What makes R2 safe: a pointer used after a call that may collect
  is a root there by its own name, never only through an object that holds
  it. Two exceptions, found by analysis before the pass was written:
  - A pointer made a word (`ptrtoint`) and given to the runtime: the word
    is named after the pointer (`%t12.w40`), so its use is the pointer's.
  - Functions that read or set the current handler keep all their roots
    (`line_h`), as do the pieces of functions that perform (`define_mode`).
- **R4** A call of the program's own that is not a tail call is `notail`.
  Clang turned `max(x, f(r))` in `f` into a loop with the maximum so far
  and put it after the `musttail` call of another function that `f` ended
  with elsewhere, which it then refused: "failed to perform tail call
  elimination" (LLVM 18). The roots stored around such a call had mostly
  kept it from that; R2 took them away, so befc93a did not build some
  programs that 39e7ec9 did (`tail_after_max`).

The compiler's own passes: 4.4 s to 4.2, the new pass included; its file
a sixth smaller. `clang -O0` on its text takes a fifth less time; `-O2`
about the same: its time is not in the stores.

`-O1` in place of `-O2` was measured too: the compiler builds in two thirds
of the time and is as fast, but float programs are 5 to 8% slower. `-O2`
stays.

## Checks

- An analysis of the generated text of the compiler and of the 1,268
  golden, board and example programs that build (control flow, with the
  merges' inputs at the ends of their branches): after the pass, as before,
  no pointer is used after a call that may collect without being its root.
- The golden programs; and 1,177 of them again with a collection at every
  third allocation, each the same as without (62 were too slow to count). A
  compiler made to leave out one value in seven fails that within 30.
