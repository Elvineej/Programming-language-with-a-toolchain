# Faster builds: `--quick`, and what incremental compilation needs

Date: 2026-12-23. Status: `--quick` done; incremental compilation measured
here, done in spec 2026-12-23-elya-incremental.

## Q1 `--quick`

`elya build` and `elya run` with `--quick` give clang `-O0` for the
program's code; the runtime stays optimised (it is compiled once and kept).
`elya check` takes it and ignores it. The host's builds only: a board's or
WebAssembly's are as before.

The compiler's own build: 41.6 s, of which clang 30.0; with `--quick`
13.2 s. The compiler built so runs 1.15 times as long (its time is mostly
the runtime's, and Elya's own passes have already inlined). Every golden
program behaves the same unoptimised (1,893), tail calls 100 million deep
included: `tailcc` calls are jumps at every level.

## Q2 Compiling only what changed: the measurements

- The IR in 24 parts (`llvm-split`), each compiled alone at `-O2`: 22.1 s
  of processor time against 29.9 for the whole, 12.1 s on two cores, and
  the program as fast (2.39 to 2.88 s against 2.46 to 2.90). So parts cost
  nothing at run time.
- One function edited, so that it has one more `let`: 2,173 of the 2,904
  functions' IR differs, the strings' numbers aside. The heap tags are
  numbered across the program: a constructor, a closure and a frame each
  take the next, and the string's comes after them all, so it is in nearly
  every function and moves with any of them.

## Q3 What it needs

1. Tags that an edit elsewhere does not move: the string's and the array's
   first; the others numbered from their own function's or type's name (a
   table the linker lays out, or a hash with the descriptors found by it).
2. Strings named by their text.
3. The emitter giving its functions in parts by module, each part's object
   kept beside the output under a hash of its text.
4. The front end, 11 s of the 41 for the compiler, is a separate step: a
   module's inferred types kept while it and what it imports are the same.

## Q4 The compiler's own passes first

With `--quick`, clang is about 2 s of the build of the compiler, so keeping
its output for unchanged parts would save little; Elya's own passes were the
rest. They are what was made faster instead: inference runs once (the
lowering takes the checker's types), and the runtime and the emitter's tables
(spec 2026-12-23-elya-faster-collector). The compiler with `--quick`: 14 s to
8. Q3 stands for when the passes themselves are to be skipped.
