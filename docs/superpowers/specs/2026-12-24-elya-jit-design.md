# Compiling while running (design)

Date: 2026-12-24. Status: done (phase 6, JIT compilation).

`elya run --jit p.elya` compiles a function when it is first called, quickly,
and again, well, once it has been called often. An ordinary run gives the whole
program to clang first, which for the compiler itself takes 40 s (9 with
`--quick`); so it starts in 7, 5 of them the front end.

- **J1, the program that runs it.** `runtime/jit.c`: the runtime and a reader
  of the back end's IR, one executable, compiled once and kept beside the
  runtime (`jit-<hash>`, as its object is). It loads LLVM's library when it
  starts, the one clang is made of, through its C interface: Elya still needs
  nothing but clang, and an Elya program that is built has no LLVM in it.
  `ELYA_LLVM` names another; 17, 18 and 20 were tried.
- **J2, a stub for each function.** Every mention of `f` is its stub's: it
  counts the call and jumps where `f`'s slot says; an empty slot asks for the
  code. Elya's loops are tail calls, so a loop takes up better code at its
  next turn, with nothing to do for frames under way.
- **J3, the first time.** The function and those it names, up to 1,500 lines
  of IR, at -O0: a few milliseconds.
- **J4, often.** After 1,000 calls a second thread compiles it at -O2 with
  what it names in the same unit, so LLVM sees through the calls, and changes
  the slots of all of them that are called often. The most called go first.
  This is what the counts of the run decide: a function that is not called
  often is never compiled twice.
- **J5, the end.** The program leaves without LLVM being taken down, as the
  second thread may be in it.

Measured (built with -O2, and `--jit`): fib(40) 645 and 668 ms; sums over an
array 370 and 394; lists 1310 and 1441; 20 million effects 815 and 938. Hello
starts in 27 ms. All golden programs agree in it, and again with every function
compiled twice (`ELYA_JIT_OFTEN=2`), which CI runs on Linux.

Not here: `--link`, `--target` and `--incremental` with it; code compiled again
for the values seen (a guess that must be undone when it is wrong).
