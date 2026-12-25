# Auto-run log

Runs working on `main` (on branch `auto/elya` until 2026-10-30) record their state here,
newest entry first.
A run whose top entry says IN PROGRESS and started less than 3 hours ago is still active.

## 2026-12-05 10:25 UTC — IN PROGRESS

- **Landed:** `elya/math`, the effects guide and `elya help` (4a772ed; gate
  1737, Windows green), the Linux gate on Actions (f00a1cc), then F6, E3 and
  the modules guide together (gate 1745 / 234 as predicted, Windows green).
- F6 and the guides are ChatGPT's (chat, High) to Claude's briefs; all 40 of
  its F6 predictions held. The F6 walk needed reshaping for mono.rs's budget
  (no new `List`/`Maybe`/`R` instances).
- E3: the review agent found two wrongly built programs (refused now);
  Windows found the `$k` clash (core's let-bound callee vs the back end's
  continuation; now `$kont`), which Linux survived by luck.
- A push to `main` was refused once by the session's permission check until
  the maintainer said "ok" (2026-12-05).
- Then E4 (multi-shot) and the types and testing guides (gate 1763 / 238
  as predicted after the refusal list dropped focused 89-91, which E4
  builds; Windows green); E4's review found nothing.
- Then E5 step 1 (main's value) and E5a (rows.elya: specialization and
  adapters; gate 1763 / 238, Windows and Linux Actions green). The first
  gate caught examples/06 segfaulting (pattern binders typed through
  fields whose row core in Elya drops); a gate run was voided because
  files changed under it (never edit a worktree a gate is reading).
- Then the time builtins (gate 1763; Linux Actions failed once on a
  measured duration, fixed by replaying the clock: 0c6312b), local
  let-polymorphism and E5b, `with any` (gate 1763 / 238, as predicted;
  the review agent's six findings fixed before landing). ChatGPT was given
  a job of `with any` test programs (chat, High); Chrome dropped before
  its answer was read.
- Then E6 part 1 (gate 1763 / 238, Windows green). The local gates of E5b
  had run test binaries built from another worktree (one shared target
  directory): CI caught it; HANDOFF now says one target per worktree, or
  `cargo clean -p elya -p elya-cli -p elya-codegen` before a gate. The
  maintainer asked for the work on E: (2026-12-05): a zip of `main` and a
  .bat that unpacks it into the clone's working tree, beside the clone.
- Then E6 parts 2 and 3, `elya run` (build and execute, the maintainer's
  decision) and the renderer spec, each landed after gate 1763 and both
  CI gates. Then renderer R0, part 1: `--dump-full` and 13 checker codes
  carrying Rust's labels and helps (gate 1763; 49 mutants of the labels
  and helps run, three survivors given focused programs; the review agent
  found no mismatch, one usage message fixed).
- R0 part 2: the five affine codes (40 mutants; six survivors given
  focused programs through generic functions).
- R0 part 3: E0434-E0436 (29 mutants; one survivor given a focused
  program); Rust's E0435 no longer depends on a hash map's order.
- R0 part 4: E0606 (7 mutants; one survivor given F6-42). The checker's
  codes are all carried; the resolver's are next.
- R0 part 5a: resolution's codes (34 mutants; one survivor given a focused
  program). Cline given one file of all its jobs (E:\Elya\CLINE-ALL.md).
- R0 part 5b: the module codes (21 mutants, all caught).
- R0 part 6: the lexer's and the parser's codes (19 mutants, all caught
  on the parser's own test, which runs the whole corpus).
- R0 part 7: exhaust's two labels. R0 done: every pass carries every label.
- R1 stage (a): `selfhost/render.elya`, 4,837 diagnostics rendered byte
  for byte, 14 fall back; 21 mutants (six survived the corpus, five now
  fail on synthetic cases, one equivalent).
- R1 stage (b): labels in several files, a group per file; 4,842 rendered,
  9 fall back; 11 mutants (one survivor given a synthetic case); the
  review's fix: a later file's location inside a character falls back.
- R1 stage (c): labels spanning lines, the margin and its gaps; 4,848
  rendered, 4 fall back (outside ASCII); 840 random layouts agree; 25
  mutants (23 caught, 2 equivalent).
- R4: characters' widths (unicode-width 0.1.14's table, generated, a test
  checks it); 4,852 rendered, none fall back; 1,200 random layouts (17
  where ariadne panics, the port falls back); 14 mutants (13 caught, 1
  equivalent).
- R3: `elya build` and `elya run` in Elya print their diagnostics rendered,
  `--dump` keeping the dump form; the switch test compares stage 2 with
  `elya check` on 454 rejected corpus programs, modules, path spellings and
  `run`'s warnings; 17 mutants (14 caught; the survivors a directory ending
  in `/` and the unreachable fallback line). The review's fixes: `run` shows
  warnings after the program's output, the directory as Rust's `parent`.
- The golden programs, O1: 570 programs snapshotted from the tests' Rust
  sources into `tests/golden/` with their expectations; the evaluator, the
  Rust back end and stage 2 agree on every one. Negative controls caught
  (stdout, status, diagnostics, the NOT_NATIVE list, main's value line).
  The review: programs reaching the host (files, `io.run`, `io.os`) left
  out, two stray files removed, no input given to the evaluator.
- O4: `scripts/golden.sh`, the golden runner without Rust; the switch
  test runs it with stage 2 on Unix (568 agree); the list of programs the
  back ends cannot build is a file both runners read.
- O3, first slice: the codegen tests' programs join the golden set (1,017);
  the back end in Elya was wrong on 8. mono.elya's alias rule now sees an
  open row anywhere in the type and aliases of top-level functions (6 and 2
  fixed); 2 listed in NOT_SELFHOSTED. The runner runs 4 at once with a
  60-second limit. Mutants 5: 3 killed, 2 equivalent.
- rows.elya: a ground type's field binders are tracked (a ground type
  cannot write a row variable), fixing the upcast at an `if`'s join (4 for
  304); NOT_SELFHOSTED down to one. Mutants 2, killed.
- emit.elya: type instances follow use, not an instance's fields, so a
  non-regular type (`Nest(List(a))`) builds; NOT_SELFHOSTED is empty and
  the runner agrees on 1,014 of 1,014. The review: a decode target and the
  ground types' fields still take their closure, and patterns are walked
  (three golden programs; each part, taken out, fails one).
- O3, second slice: the `golden-capture` feature captured 1,695 programs
  the tests build at run time; screened (twice, 10 s, the same), the set
  grows to 1,817. The clock counts as the host now. The back end in Elya
  agrees on 1,786; its 23 known limits are NOT_SELFHOSTED and 4 slow long
  blocks are TOO_SLOW.
- emit.elya: a tail's `let` roots only what the rest still uses, so a
  block's IR is linear in its `let`s (100 lets: 680 KB to 55 KB); TOO_SLOW
  is gone and the 4 long blocks are back (1,826). The review found the
  first version unrooted an operand's siblings; operand lets are no longer
  narrowed, five golden programs collect mid-expression. Mutants 7, 5
  killed (one after a program was written for it).
- emit.elya: rows wider than one mask word, as Rust's (mask words after
  the table, the float masks too): constructors over 62 fields, closures
  over 61 captures and frames over 60 saved values build. NOT_SELFHOSTED
  23 to 9; four golden programs collect around wide values. Mutants 6,
  killed (bit 63's after a program for it). (The long-block entry's "5
  killed" was wrong: all 7 were.)
- The last limits: a generic `main` is built at `Unit` (mono.rs's rule), a
  `let` of a non-value is left at the default instead of refused, and the
  back end lowers any literal (`plain` is for the Core dump only).
  NOT_SELFHOSTED is empty; 1,832 golden programs, stage 2 agrees on 1,824.
- Every golden program under stage 2: NOT_NATIVE is Rust's list only. Stage
  2 builds and agrees on two of its eight; the six it refuses, as Rust's
  does, are NOT_SELFHOSTED. Stage 2 agrees on 1,826.
- The seed (spec 2026-12-11-elya-the-seed, the maintainer's choice of a
  released binary): `io.exe_path()` on both back ends, recorded and
  replayed; the driver in Elya finds `../lib/runtime` and `../lib/std`
  beside its executable without flags, so an unpacked release runs.
  Mutants 4, killed. Gate 1,782 (710ba3d).
- Then S5: `scripts/bootstrap.sh <seed> <out>`, Elya from a seed with no
  Rust: three stages, the fixed point, stage 2 laid out as a release. The
  switch test runs it on Unix with the unpacked stage 2 as the seed. By
  hand: a missing seed, a seed that builds nothing and a tampered stage 3
  each fail it. Gate 1,782 (7f86e83).
- The release workflow (S1, S2, S3, S7; 159bd75): seed, bootstrap,
  golden.sh (1,826 agree on Linux and on Windows), archive and .sha256;
  a draft release on a `v*` tag. The trial run passed on both. `main` is
  159bd75. The maintainer said to tag v0.1.0; the session's proxy refused
  the tag push (403), so the maintainer pushes it.
- The bootstrap check on every push (e18b2d7); install scripts (89a1028).
- The driver (spec 2026-12-11-elya-the-driver): `check` agrees with every
  golden program's diagnostics (1,832; the compiler without it, 0), and
  golden.sh now checks it; `--version` 0.1.0, `help`, `run … -- <args>`
  (an argument with a newline refused, status 2). The fixed point holds.
  v0.1.0 moves from 159bd75 to this commit.
- Standard error (spec 2026-12-12-elya-stderr): `io.eprintln` in both
  front ends, the evaluator (`RunOutcome.errors`), both of Rust's emitters,
  the back end in Elya and the runtime; the driver in Elya writes its
  diagnostics there. golden.sh compares stdout and stderr apart: stage 2
  agrees on 1,826 (6 listed); controls: the previous driver fails `check`,
  a runtime writing eprintln to stdout fails the three stderr programs.
  The Rust side went to CI untested locally (the maintainer's batch way).
- Driver parity (spec 2026-12-12-elya-driver-parity): the passes' dumps
  agree with Rust's binary on all 1,835 golden programs for all ten commands
  (but the three stderr programs, which that binary predates, and six core
  dumps refused by name); `run --record`/`--replay` through a new
  `io.set_env`, the trace the same as Rust's evaluator's. CI found one
  clippy finding in the stderr commit (fixed here).
- Board targets (spec 2026-12-12-elya-board-targets): `build --target
  cortex-m3|riscv32` in the driver in Elya; the eleven board programs agree
  on both boards in QEMU (22 of 22); controls: no ARM padding hard-faults
  three, no RISC-V rewrite stops clang, no nounwind fails the link.
- The switch test's module reader lacked `board` (ec5b57c; CI's gates
  would have failed on a4f7ffe).
- Test inventory (spec 2026-12-12-elya-rust-test-inventory): 610 golden,
  84 gaps, 324 internal. CLI tests (spec 2026-12-12-elya-cli-tests): 26
  scripts, any `elya`; found and fixed three driver bugs (stray arguments,
  `run --record p.elya p.elya` overwriting the program; `run` leaving files;
  no `io.remove_file`, now added). Against Rust's CLI the 13 that differ
  differ only where Rust's `run` is the evaluator (no `0` after a Unit main;
  `io.exe_path` is `elya` itself) and in the help text's wording.
- A `Unit` main prints nothing (spec 2026-12-12-elya-unit-main): hello
  printed a stray `0`; 198 golden expectations lost it. `build`'s default
  output is `.exe` on Windows (the CLI tests on the Windows runner).
- Bare metal B1 (spec 2026-12-12-elya-bare-metal): `--board-io uart`; the
  board programs agree both ways on both boards (44 of 44); control: a
  semihosting build prints nothing on the serial port.
- Bare metal B2: `mmio.*`; boards 52 of 52 (a register program per board,
  and an address outside 32 bits failing by name on each); the Rust suite
  passes; two golden expectations name `elya/mmio` among the standard
  modules now (E0600's help).
- `main` -> 68d5c6d after Windows, Linux and the release passed; the
  maintainer has the tag commands for v0.1.0 there.
- Scale (spec 2026-12-12-elya-scale): `scripts/scale.sh`; S1, the phantom
  close in proportion to the group (callgrind: 54% of checking 300
  functions); golden 1,829 agree, the checker parity tests pass, the fixed
  point holds. S2 (inclusion flush) listed KNOWN.
- Bare metal B4: `irq.*`, interrupts by polling; boards 56 of 56; control:
  a handler that sets no flag, "no tick" and "no alarm". The two E0600
  golden expectations now list `elya/irq` too.
- `main` -> 54ec051, then cbe8b69 (all three workflows each).
- `float.sqrt`: golden 1,830 (a new program), boards 60 of 60 (the same
  program on both boards), the runtime's root bit-exact with the hardware's
  on 20 million doubles. f36dc60's Linux release run: one golden program
  gave no answer, unnamed (Windows and local passed); golden.sh names them
  now.
- elya/math's sin, cos, tan, exp, log, atan, atan2 (fdlibm, in Elya):
  within one ulp of glibc on 21,108 inputs; golden 1,831 (a new program:
  native and the evaluator give the same bits), boards 64 of 64 (the same
  program on soft floats); the whole Rust suite passes.
- The long reduction (F3): golden 1,832, boards 68 of 68.
- F5-F7 (asin ... cbrt, fpow, scalbn): each within one ulp of the truth
  (glibc off on cbrt, and near sinh/cosh's overflow); F8: C calls `notail`
  on ARM (fpow's sqrt path hard-faulted on the Cortex-M3); boards 76 of 76.
  dc737b0's release run failed on scale.sh's KNOWN closures measuring
  inside the bound: KNOWN no longer fails.

## 2026-11-28 14:10 UTC — IN PROGRESS

- **Landed:** effects in the back end in Elya, E1+E2 (9428122, 67a9b89):
  one-shot handlers and direct `handle`s; gate 1718 / 223 as predicted;
  Windows green (the first push was red: the driver past mono.rs's clone
  budget, fixed by monomorphic helpers). Controls X1-X12, ten killed, two
  unobservable in E2; an independent review's four defects fixed.
- The container restarted once mid-gate (the gate rerun from scratch; the
  work had been committed first since).
- ChatGPT: Codex is out of usage until 2026-12-03 (F6 waits); three small
  jobs went to ChatGPT chat at High (`elya/math`, an effects guide page,
  `elya help`): chat cannot run code, so Claude builds, tests and commits
  their files on `codex/*` branches.

## 2026-11-27 21:30 UTC — IN PROGRESS

- **Landed:** 4c (c28986e: the resolver in Elya, its review's pins), then
  self-hosting parts 5 and 6: Core in Elya, monomorphization and the back
  end in Elya (B1-B8), `io.run`, the driver in Elya and the fixed point
  (stages 2 and 3 write the same IR). Gates 1677 / 205 and 1690 / 213 as
  predicted; Windows green before `main` moved.
- The back end's review: four defects fixed with controls R1-R5 (all
  killed); 93 mutants run, the survivors pinned or argued equivalent.
- The PC is linked again: Codex's desktop app could not start its
  app-server, so F6 went to Codex through chatgpt.com/codex in Chrome.

## 2026-11-27 02:45 UTC — IN PROGRESS

- **Landed:** 4e (e8731cd: the affine pass in Elya), 4d (c523903:
  exhaustiveness in Elya), F5 (the checker's duplicability stage, with its
  review's fix). Gates 1669 / 199, 1672 / 202, 1672 / 202 as predicted;
  Windows green for each before `main` moved. The 4d gate's first run failed
  once on `examples/08_timers.elya`'s real-clock order (the machine loaded by
  review agents); rerun clean.
- **Part 5 begun** on the working branch: spec and plan for the back end in
  Elya; Core in Elya and stages B1-B6 built and controlled, not yet landed
  (they wait for their review and gate).
- Usage limits stopped the session twice (the 5-hour one on the 24th at
  15:40, the weekly one until the 26th at 15:00); the scheduled check resumed
  it. The PC is still not linked: Codex jobs and the E: copy wait for it.

## 2026-11-22 03:00 UTC — IN PROGRESS

- **Done: the checker in Elya, stage F1** (plan 2026-11-15-elya-checker-in-elya,
  step 4): `selfhost/check.elya` agrees byte for byte with `elya check --dump` on
  49 first-order corpus programs and 20 focused ones with errors, in the evaluator
  and natively. Review: classifier holes fixed, five behaviours pinned. Gate 1666 /
  196 as predicted.
- **Done: stage F2a** (declared types, constructors, `match`, the pure builtins,
  annotations naming types): 32 corpus and 32 focused programs agree. Review found
  one defect (a `let` quantifying the function's annotation variables), fixed.
  Gate 1666 / 196 as predicted.
- **Done: stage F2b** (higher order, with the effect rows' tails and E0436):
  36 corpus and 35 focused programs agree; controls K8-K13. Review (2,200 random
  programs) found one defect (a `let` quantifying a deferred lambda's row), fixed.
- **Done: Codex's 4b** (75d65d9, 2026-11-24: the parser in Elya's diagnostics and
  recovery; checked here: gate 1666 / 196, Windows green, the checker's suites agree
  with it). PR #29 closed as landed.
- **Done: stages F4b, F4c, F4d** (44effe6 and the commit after it, 2026-11-24): each
  reviewed (about 21,100, 15,500 and 12,200 programs); four defects found by the
  F4c and F4d reviews, fixed with focused programs. Gates 1666 / 196 as predicted.
- Usage limit hit at 05:26 UTC on the 24th (reset 09:10); the session resumed at
  14:20 on the maintainer's message. The PC is not linked now: Codex and the E:
  copy wait for it.
- **Done: stage F4a** (2026-11-23; effects: labels, performs, handlers, `resume`,
  declared and written rows, the host's builtins, `main`'s discharge): 232 corpus and
  58 focused programs agree; controls K14-K28. Review (about 5,350 programs, 39
  mutants): no defect, six unpinned behaviours now pinned. Gate 1666 / 196 as
  predicted. Disk filled once (old review build directories, 19 GB, removed).
- Codex out of usage until 13:56 local on 2026-11-23; its 4b still not on GitHub.
- Codex's part 4b never reached GitHub (its task was last seen resuming at 15:41 on
  the 15th; Chrome on the PC unreachable tonight, so its state is unknown).

## 2026-11-15 15:05 UTC — IN PROGRESS (interactive session, at the maintainer's "Continue"; started 2026-10-31 01:22, re-dated at each checkpoint)

- The 2026-10-24 09:48 entry never marked DONE; its last commit is 2778bc1 (09:59, the
  spec and plan for HANDOFF step 1, strings to read a trace). Taken over from there.
- At the maintainer's "Commit in the main tho" (16:21), `auto/elya` was merged into
  `main` (731ce70, its tree identical to the gated 68fdc9f; PR #25 merged by it), and
  work continues on `main`.
- At the maintainer's "continue when the limit resets, no stops", this session keeps
  two resumes armed into itself, pushed forward at every checkpoint: "Elya: auto-resume
  after the usage limit (primary)" about 5 h ahead (trig_01WyXi2uvHFnTw3TEU4FtMAY) and
  "(backup)" about 9 h ahead (trig_01KNPbPDMoaxidd8dxj5qTVQ).
- **Done: `elya exhaust --dump`, `elya affine --dump`** (spec
  2026-11-15-elya-checker-in-elya, the checker split into 4d, 4e for Codex and 4f
  for Claude; messages compared too, D3): gate 1663 / 193 as predicted. A warning
  now prints as `warning` in every dump. The roadmap now keeps both ways of
  running, interpreted and native through LLVM (the maintainer, 2026-11-15).
- **Done: `elya resolve --dump`** (spec 2026-11-15-elya-resolution-in-elya D1):
  the Rust side of self-hosting part 4c; `elya::resolved` now holds the front end's
  first two passes. Gate 1661 / 193, as predicted. The Elya side goes to Codex
  after 4b.
- **Done: `&&` and `||` short-circuit** (spec 2026-11-15-elya-short-circuit):
  found by Codex's 4b work; both evaluators and Core, the affine checker
  unchanged (its verdicts already the `if`'s); the review's rooting finding
  fixed. Gate 1659 / 193 over every configuration, as predicted. The maintainer's
  bar for 1.0, "as simple to write as Python", written into docs/ROADMAP.md.
  Codex 4b paused at its usage limit (resets 15:37 UTC).
- **Done: the parser in Elya (part 4a)**, Codex's PR #28: 831 inputs agree
  with src/parse.rs; also the tokens as an array (ChatGPT), fewer native roots
  (map 4.5 s to 3.0 s), `elya parse --dump` and `elya check --dump`, and the
  array timing test made robust (Codex saw it fail under load).
- **Done: `elya/map`** (spec D7; ChatGPT wrote it, Codex was out of usage).
  Gate 1614 / 180 (predicted). Controls K1-K3. Also: round three of the borrow
  review as tests, and `native_boards`' runner given empty input (the no-world
  program hung a gate whose input stayed open).
- **Done: self-hosting part 2b, arrays read by borrowing** (spec
  2026-11-14-elya-arrays-and-borrowing). Gate 1602 / 177, configuration C 8 / 2
  (predicted). Controls K1-K7. ChatGPT's second adversarial review found an
  escaping continuation running a pending borrow late (it printed 99 here),
  fixed before landing.
- **Done: self-hosting part 2a, a linear Buffer** (spec 2026-11-14-elya-buffer;
  c4cfaa7). Gate 1579 / 174, configuration C 8 / 2 (predicted). ChatGPT's
  review found a forged-`Buffer` defect (a declared type of that name), fixed.
- **Done: the lexer in Elya** (b004e29; Codex's, checked). Gate 1570 / 171.
- The cloud disk filled once (two 10 GB target directories): one gate run was
  void (a linker bus error, no test failed); keep one target directory.
- **Done: self-hosting part 1, files, standard input and arguments** (spec
  2026-11-14-elya-files-and-arguments; b4dc3b3). Gate 1564 / 169, configuration C
  8 / 2 (predicted). Controls K1-K4. ChatGPT drafted `elya/files` (two changes)
  and the Windows platform hooks, and reviewed the change; Codex now has the
  repository (the maintainer connected it, 2026-11-14) and a cloud environment
  with Rust, LLVM 18 and both QEMU boards.
- **Self-hosting is now HANDOFF step 1** (the maintainer, 2026-11-14 02:27:
  "I want self-hosting to be the priority"); the road is spec
  2026-11-14-elya-self-hosting. The collector is step 2, reading text (old
  step 3) is self-hosting's part 1.
- **Done: `elya build --target cortex-m3|riscv32`** (spec
  2026-11-14-elya-build-target; a3bcca7). Gate 1536 / 166, configuration C 7 / 2
  (predicted). The board's link is the library's (`link_for`); the board test
  uses it. ChatGPT designed it (checked; two choices changed).
- **Done: Elya on a RISC-V board** (spec 2026-11-14-elya-riscv-board; 6620efb).
  Gate 1533 / 164, and configuration C 5 / 1 (predicted).
  - LLVM 18 has no `tailcc` on RISC-V: every function one `fastcc` type of
    twelve 32-bit words, so every `musttail` is valid and a tail call.
  - Every board test and the ten examples run on both boards at O2 and O0.
  - **Decisions (mine; please review):** one function type rather than a
    dispatch loop or a global argument area; QEMU's `virt` with a locked PMP
    guard; `check.sh` fails without the boards' tools (`ELYA_BOARDS=skip`).
  - ChatGPT: the board's files (checked, run here), the review of 52bf757 (three
    findings, all real, fixed), and research confirming the ARM bug.
- **Done: the Windows gate** (fad7056): red since fe2639d, where `sum`'s optimised
  object is the larger (COFF's unwind tables); the passes are now seen in the
  IR (`emit_ir_for`). Named changed expectation.
- **Done: Elya on a Cortex-M3 board** (HANDOFF step 1, part 3; spec
  2026-11-13-elya-boards; 52bf757). Gate 1531 / 164, and configuration C 4 / 1
  (predicted).
  - Nine programs and every call shape write on QEMU's `mps2-an385` what they
    write hosted, at O2 and O0.
  - Found: LLVM 18's ARM back end pops a `tailcc` callee's stacked arguments
    rounded to 8 and has its caller expect 16 (still on LLVM main); padded
    around after the optimiser (`arm_tail.rs`). An eleven-line reproducer is in
    the spec.
  - Found: with the stack above the heap, a recursion past it wrote over the
    heap; now the stack sits above an MPU guard and overflows by name.
  - **Decisions (mine; please review):** the board is `mps2-an385` (64 KiB of
    RAM did not hold a merge sort of 2,000); RISC-V refused by name until a
    calling convention of its own (LLVM 18 has no `tailcc` there); the ARM back
    end only with the `boards` feature (the maintainer's LLVM has x86 only).
  - ChatGPT: the board files (checked, changed here), and research on LLVM's
    bare-metal support, which missed the bug and was wrong about RISC-V, and
    found the pointer-word sign extension (HANDOFF step 1, next).
- **Done: optimised native code** (fe2639d; spec 2026-11-13-elya-optimised-code).
  `default<O2>`; a function over 10,000 instructions built as written (the
  instruction combiner took 117 s on one). Gate 1530 / 163.
- **Done: the collector after ChatGPT's review** (467a22e): chunk growth, values
  over 64 words, size classes, scratch counting, small pages.
- **Done: the front end's frames** (12f91bd; spec 2026-11-13-elya-front-end-frames).
  The Windows gate had been red since cf3f028, unseen: fixed (a checker frame of
  16 KiB), with a test of the stack itself. Gate 1516 / 161.
- **Done: the platform layer's review** (6caabff): on a board, freed working
  memory was garbage (250 `==` filled 256 KiB) and 1024 roots were all there
  were; both fixed test-first, eight controls. Gate 1520 / 161 (predicted 1520).
- **Done: the runtime behind a platform layer** (HANDOFF step 1, part 2; spec
  2026-11-13-elya-platform-layer; 8d08c11). Gate 1510 / 159 (predicted 1510).
  - `runtime.c` freestanding; `platform_hosted.c`; a board gives `write` and `exit`.
  - Programs with a board and no C library write what the hosted build writes.
  - Float text and parsing written by ChatGPT to Claude's briefs, checked here
    (20M and 3M cases against Rust); 57 times faster than the `strtod` loop.
  - **Decisions (mine; please review):** working memory from the collector's heap
    on a board, never collecting; hosted keeps `realloc`; ChatGPT's work goes in
    only after an independent check here, and its files say who wrote them.
  - ChatGPT also: two QEMU boards (run here, land with part 3); a review of the
    whole project and a fuzzing job were started and stopped at its usage limit.
- **Done: strings by byte, one trace line format, `replay.parse`** (HANDOFF step 1;
  spec 2026-10-24-elya-trace-text, the scheduled run's spec and plan; implementation
  20a4804).
  - `string.length/byte_at/slice` on both back ends.
  - Both host readers split at the first unquoted ` = `.
  - `replay.parse` is in Elya.
  - Gate 1310 / 135 (predicted 1308; +2 for the review's test).
  - **Decisions (mine; please review):**
    - bytes, not characters;
    - failures by name, not an `Option`;
    - the host keeps `str::trim` (the spec's first draft moved it to ASCII, which
      would have broken a native review test);
    - the evaluator's strings are `Rc<str>`.
  - The review found two issues, both fixed first:
    - `parse` split the trimmed line (21 of 1 041 short traces read differently);
    - the evaluator was quadratic on byte loops (89 s, now 27 s, linear).
  - Found: no `else if` in the language (HANDOFF's open list).
- **Done: what `main` is worth, for every data type** (HANDOFF step 1, the sweep's
  last native refusals; spec 2026-10-30-elya-main-values; fa24c18).
  - `--value` and native binaries write main's value as its literal; a function in
    it fails by name; a generic `main` builds at its defaults.
  - Gate 1315 / 136 (predicted 1315; 1312 before the review's fixes, as predicted).
  - **Decisions (mine; please review):** `Unit` stays `0`; the instance budget's two
    refusals stay (non-regular types).
  - The review found five issues, all fixed first. The worst: the evaluator wrote a
    constructor used as a function (`Some`) as data, in `op.encode` too.
  - Seen under load: `08_timers`'s real-clock snapshot can reorder (HANDOFF's open
    list); the re-run, alone, passed.
- **Done: a block's length is not a stack bound** (HANDOFF step 1; spec
  2026-10-30-elya-long-blocks; 17869d4).
  - Every codegen pass loops over a block's `let`s; Core and the evaluator's
    environment drop iteratively. `elya build` of 100 000 statements: 18.6 s (was a
    stack overflow).
  - Gate 1319 / 139 (predicted 1319).
  - **Decisions (mine; please review):** loops over the spine, not a flatter Core
    block node; no `stacker` (its `psm` needs Rust 1.88); nesting depth stays
    bounded (the parser's E0102 at 1024 levels).
  - The review found a miscompile, fixed first: `spill` had kept a `let`'s type
    unspilled. Its tests now run on 512 KiB threads.
  - Measured on the way: the evaluator's name lookup is quadratic on a long block
    (77 s for 20 000 statements): HANDOFF's new step 5.
- **Done: a name clash is reported once, where it was made** (HANDOFF step 1; spec
  2026-10-30-elya-name-clashes; d868904).
  - No diagnostics inside a module because of a root's clash; E0605 never for a
    name the file or an import declares. Gate 1331 / 141 (predicted 1331).
  - **Decision (mine; please review):** types, constructors, effects and operations
    stay one name space (their names are data in traces and `op.show`).
- PR #24 had been merged (2026-10-24), and nothing carried `auto/elya` after it, so
  the maintainer saw no new commits: opened draft PR #25.
- **Done: the occurs checks look inside effect rows** (2736024; spec
  2026-10-30-elya-occurs-in-rows). Found measuring step 1: three-line programs
  crashed `elya check` (a stack overflow). The review found the first fix turned some
  into a hang, fixed first. Gate 1337 / 143.
- At the maintainer's request (2026-10-30), HANDOFF's steps 3-5 are now their three
  priorities: compiler scalability, the affine guarantee across functions, native
  compilation without its limits.
- **Done: row variables you can write in a signature** (HANDOFF step 1, part 1; spec
  2026-10-30-elya-row-variables; 394a0b8). `/ {e}` and `/ {Log | e}`, one row per name
  per function. The review found three serious bugs, all fixed first, the worst an
  older row-unification bug that names made writable (a clean-checking program
  failed at run time). Gate 1355 / 145.
  - **Decisions (mine; please review):** the printer's syntax (`{Log | e}`);
    flexible names, not rigid; a lowercase name spelled like an effect is a typo.
- **Done: row parameters on declarations** (HANDOFF step 1, part 2; spec
  2026-10-30-elya-row-variables section 3; 499c048, on `main`). `type Task(e)`,
  `effect Async(e)`, row arguments written as rows (`Task({Log})`); a label's
  written arguments are now checked. A task that spawns has a finite type, on
  both back ends; 04's round robin written once for any other effects. Gate
  1385 / 148 (predicted 1385; 1372 and 1374 at the earlier checkpoints, each as
  predicted).
  - The review found one high (a lost label: checked clean, crashed natively),
    two medium (correct programs refused) and one low; all fixed first, and
    checking F3's fix found a fifth (a duplicate label dropped), fixed with a
    control. One existing expectation changed: `occurs_in_rows.rs`'s
    `fn g(k) { op(k)  k() }` checks now (a finite type).
  - **Decisions (mine; please review):** kinds by use, not marked; a row
    argument is a phantom function type; a label's arguments, once written, are
    checked.
- **Windows:** the gate on main (2ab5833) ran 1165 tests, 3 failed (native
  failure lines read "\r" on Windows: stderr was text mode); ba8b629 puts
  stderr in binary mode like stdout. The run was then cancelled from the
  maintainer's account.
- Windows: the gate on 5e3bb5c passed (1381, 0 failed): 20a4804, fa24c18, 499c048
  and ba8b629 are clear.
- **Done: `elya/async`, part 1, the module** (HANDOFF step 1; spec
  2026-10-31-elya-async-module; faeec2a, on `main`). `Async(a, e)`, `async.scope`
  (a virtual clock), `async.schedule` (a clock as two functions),
  `elya/async_host` (the machine's clock). Gate 1407 / 151 (predicted 1407; 1402
  before the review's fixes, as predicted).
  - The review found one high (nested scopes refused natively: older, recorded in
    HANDOFF's native-limits step), three medium (the host module reserving
    `Async*` names; a quadratic scheduler: fib(14) over 60 s, now 1.7 s; ids
    across scopes, written down) and two low. All fixed first or written down.
  - **Decisions (mine; please review):** a scope answers `AsyncEnded` (a deadlock
    by name); time is virtual by default; the clock is two functions, not an
    effect (measured: an effect leaked into the tasks' row and needed a grant).
- (The 07:30 heartbeat above was written at 05:25 by mistake.) The container
  restarted near 15:10; the scratchpad and the uncommitted part 2 survived.
- Windows: the gate on 4e66899 passed (1403, 0 failed).
- **Done: `elya/async`, part 2, the examples on it** (HANDOFF step 1, now Done;
  a6f782a, on `main`). 06 and 08 run on the module with their outputs as before
  (08's deadlock ids ascending); 04 stays the scheduler written out. Three test
  expectations changed, each named (08's deadlock line twice, and
  `modules.rs`'s single-file guard from 10 examples to 8). The review found no
  blocking defect; its order finding was fixed test-first (a scope's deadlock
  ids sorted). Gate 1409 / 151 (predicted 1409).
- (2026-10-31 23:31) The usage limit stopped the review; the session resumed
  on 2026-11-05 (the resumes of 11-01 arrived then).
- At the maintainer's "move everything of this project into E:" and "keep
  working on the project in E: from now on" (2026-11-05): a full clone (every
  branch, the work in progress on two local branches) and the working notes
  went to `E:\Elya`; see HANDOFF's State for how it is kept in sync. The
  maintainer asked for the tests on that PC too: a runner,
  `E:\Elya\elya-test.bat`, logs to `E:\Elya\elya-test.log` (computer use on
  the PC still read as off, so it was not started from here).
- **Done: scalability parts 1 and 2** (HANDOFF step 1; spec
  2026-10-31-elya-scalability; 033ee61): inference costs in proportion to the
  program plus its types, the evaluators to their steps. Gate 1431 / 153
  (predicted 1429, +2 for the review's test). Twelve controls each fail their
  tests. The review (a differential run over 1259 programs) found one blocking
  defect, fixed test-first: a clause's `resume` types generalized by a `let`
  in it. **Decisions (mine; please review):** the environment's open entries
  (D2) rather than levels; a quantified variable never bound, asserted in
  debug builds; inference measured with the zonk.
- **Done: scalability part 3a** (HANDOFF step 1; dfe9c10): the native passes
  find a name without searching. Gate 1436 / 154 (predicted 1435, +1 for the
  review's test). The review (IR byte-identical over 405 suite modules, 3200
  random programs) found nothing blocking; its two test gaps closed
  test-first (an `Env` unit test, a shadowing row; control K22 fails both).
- **Done: scalability part 3b** (HANDOFF step 1; c604eac): a block's binding
  is a root until its last reader (D13), and the `ELYA_GC_STRESS` mode. Gate
  1443 / 155 (predicted). The review (2400 programs under stress, base and
  change alike; 600 modules' IR) found nothing unsound; its findings fixed
  test-first (the CPS value-position loop untested: controls K28, K29; the
  stress check widened to everything grayed; fmt; figures).
- **Done: scalability part 4** (HANDOFF step 1; 60c108b): a `let`
  generalizes by level, not by reading the environment (D14-D16). Closures
  over a function parameter were cubic in the front end (4000: killed at
  78 s, now 0.07 s). Gate 1463 / 157 (predicted 1457, +6 for the review's
  tests). The review (1000 generated programs, mutants) found 42 programs
  generalized differently: a kept variable left above its `let`'s level, and,
  older than levels, an annotation variable's rows quantifiable (D2 broke its
  own assertion there); both fixed test-first. Behavior change: three
  programs that checked clean are refused (E0420), as "an annotation
  variable is one type for the function" says.
- **HANDOFF step 1 (scalability) moved to Done**; what it left is the new
  step 5. Now: the new step 1, the affine guarantee across functions;
  measured again wider: 17 double uses accepted, 3 sound programs refused.
  Spec 2026-11-06-elya-affine-across-functions (D1-D8: duplicable types as
  marks on type variables, counting by arm and by a closure's calls, holds on
  row variables for multi-shot points; new E0437) and its plan committed.
  **Done: the affine guarantee across functions** (cf3f028, 2026-11-12): all 17
  refused, the 3 sound ones accepted; the review's two holes and one false
  refusal fixed test-first; gate 1497 / 157 (predicted 1497). The worktree and
  the first red tests were lost to a container restart (2026-11-06 to 11-12)
  and rebuilt from the session's record. Now: the new step 1, at the
  maintainer's request (2026-11-12): one collector for bare metal and for large
  programs alike.
  **Done: part 1 of it** (3ad459a): the paged, freestanding collector; the
  review's eight findings fixed test-first; gate 1504 / 158 (predicted 1504).
  Now: part 2, the platform layer for the rest of the runtime.
  (Pauses from 17:40 to 21:30, 02:41 to 04:18 and 07:40 to 09:30: the usage
  limit and a restart.)
- The E: clone's working files are at b08164a (written 2026-11-06); its
  history waits on
  `E:\Elya\elya-sync.bat`.
- Windows-gate debt: 20a4804, fa24c18, and since then 499c048 and ba8b629
  (the next Windows run on `main` covers them).

## 2026-10-24 09:48 UTC — IN PROGRESS (scheduled run, FULL mode)

- The 05:53 entry is DONE (07:58). Next: HANDOFF step 1, strings to read a trace.

## 2026-10-24 05:53 UTC — DONE at 07:58 (scheduled run, FULL mode: three tasks)

- The 21:55 entry started eight hours ago (over the three-hour lock); its last commit
  is 8757408 (00:33). Taken over.
- LLVM 18 headers were missing again; installed (`llvm-18-dev`, `libpolly-18-dev`,
  `libzstd-dev`). Baseline 1241 / 125.
- **Done: diagnostics at the edges** (HANDOFF step 1). Spec+plan 863e7c5,
  implementation 0f8da88.
  - Byte offsets in the renderer (labels after non-ASCII text were shifted);
    E0209/E0202 label the first declaration too (in its own file); the end of
    the file is reported once; expressions nest at most 1024 levels, E0102
    (chains counted by height), recovery at the next declaration; the CLI
    compiles on a 1 GiB thread (measured: a 700-line `main` overflowed a debug
    `elya build`; 1600 `+` terms or ~900 nested blocks overflowed `check`).
  - Gate 1264 / 127 (predicted 1260; the review added two tests). K1-K4 distinct.
    Review: 686 programs + examples on both builds, no valid program changed;
    F1 (a real second missing token dropped), F2 (recovery inside an `effect`),
    F3 (the CLI refused under `ulimit -v`) fixed test-first; F4 recorded.
  - **Decisions (mine; please review):** a language-level nesting limit of
    1024 (not an explicit stack); the CLI's 1 GiB thread (block length stays
    unbounded, so iterative Core passes are new HANDOFF step 5); D3 narrowed to
    the end of the file.
- **Done: capabilities part 3, attenuation in the standard library** (HANDOFF
  step 1). Spec+plan 931b898, implementation b70707f.
  - `elya/console` (`Console`) and `elya/clock` (`WallClock`), written in Elya,
    with attenuating handlers; `elya/host` turns them into `IO` and needs
    `/ {IO}`. A dependency can now be given lines or a fixed clock, not the host.
  - Gate 1275 / 130 as predicted; K1-K2 distinct. Review: no soundness defect
    (no route from a `Console`-only grant to `IO`), evaluator = native for every
    handler; the generic names (`Out`, `Clock`, `Counted`) renamed on its advice.
  - **Decisions (mine; please review):** the host handlers in a module of their
    own; grants apply to the standard Elya modules unchanged (so
    `import elya/console / {Console}`); builtins stay importless in modules
    (D5: a file's own import adds no authority; requiring it would change eight
    tests' expectations).
- New HANDOFF step 5: name clashes across files (diagnostics in the user's file).
- **Done: block tails and float exponents** (HANDOFF step 1). Spec, plan and
  implementation 3ccab88.
  - A block ending in `let`, or empty, is E0103 (was `Unit` in the evaluator,
    refused natively). `1.0e19`-style literals; `1e19` E0003; out of range E0002.
  - Gate 1284 / 132 as predicted; K1-K2 distinct. Review: nothing changed
    meaning; F1-F2 (two help/diagnostic gaps) fixed test-first.
  - **Decisions (mine; please review):** a front-end error rather than lowering
    a missing tail as `Unit`; the `.` stays required (`1e19` refused, not a
    float); `float.to_string` keeps positional text (the trace format).
- New HANDOFF step 5: async as a standard module, `elya/async`.
- Stopped near the three-hour lock so a later run can take over cleanly. Next:
  HANDOFF step 1 (strings to read a trace). Gate at the tip: 1284 / 132.
- Windows gate (`scripts/check.ps1`) still owed for this run's commits (listed
  below) and the earlier ones.
- Windows-gate debt: 3ccab88 (lexer only; low risk), b70707f (new std
  sources; no runtime change), 0f8da88 (the CLI's thread; a
  `#[cfg(target_os = "linux")]` test), with the earlier list (dce886a, 670c842, dfb8a5c, e78ace6, ...).
- `graphify` is not installed here, so `graphify update .` was not run.

## 2026-10-23 21:55 UTC — ended without a DONE mark (last commit 8757408, 00:33), taken over 2026-10-24 05:53 (scheduled run, FULL mode)

- The 17:53 entry started four hours ago (over the three-hour lock); its last commit
  is daed520 (20:48). Taken over; if that run is still pushing, I merge, never force.
- LLVM 18 headers were missing again; installed (`llvm-18-dev`, `libpolly-18-dev`,
  `libzstd-dev`).
- Baseline 1193 / 116.
- **Done: upcasts through data, natively** (HANDOFF step 1). Spec 27696a2, plan
  4d6b1e9 (the 17:53 run), implementation 09d8681, HANDOFF 1b0c7f8. A pure closure
  inside data used at an effectful type: natively a pointer or "match failed"
  before. The wrapper binds its own result's free row variables from the use (D1);
  the data is rebuilt by a generated `$coerce.T.k` (D2); the guard compares data
  names (D3); a non-regular type is refused by name (D4, the review's F1: the first
  version overflowed the compiler's stack). Gate 1198 / 117 (predicted 1197; the
  review added one test). K1-K3 distinct. Review sweep: 886 programs, no change.
  - **Decisions (mine; please review):** rebuild data (a copy per upcast) rather
    than refuse or make data invariant in the checker; D4's size rule.
  - Found (older): the wrapper still prints a pointer when the own result's row
    variable is also a parameter's (the review's F2): new HANDOFF step 1.
- **Done: a wrapped function's row shared with a parameter** (HANDOFF step 1).
  Spec+plan ddbfbe8, fix 4a0aeb1. The wrapper binds a parameter's row variables
  from the use's parameters (D1), and walks the result's own parameters first
  (D2, the review's older finding). Gate 1199 / 117 as predicted; K4 distinct;
  review sweep 916 programs, 0 differ, no class changed.
  - **Decision (mine; please review):** bind rather than refuse.
- New HANDOFF step 5: aliases that rebind their target (rename, not keep).
- **Done: parser error recovery inside a body** (HANDOFF step 1). Spec+plan 9a08e3a,
  implementation f4777d0. A failed statement is `Expr::Error` (new AST node) and
  parsing resumes at the next statement; a header failure keeps a stub; the end of
  the file is an error (p6 used to pass `check`). Gate 1209 / 119 (predicted 1207;
  the review added one test). Review: 1083 valid programs unchanged, ~10 000
  mutants, no hang or panic, nothing newly accepted.
  - **Decisions (mine; please review):** statement-level recovery with an error
    node; `fn` is a declaration only before a name (column 0 was tried first and
    broke a test whose source loses its indentation); a stricter `}` check on
    handlers and effect rows (they were unchecked).
- New HANDOFF step 5: diagnostics at the edges (non-ASCII labels, E0209 across
  files, deep nesting overflow, a double report).
- **Done: modules part 2, the effect allow-list at the import** (HANDOFF step 1).
  Spec+plan a291b15, implementation 48d5c8f. An import grants exactly its
  list; none grants nothing; E0606/E0607/E0608. Gate 1221 / 119 (predicted 1217;
  the review added two tests). K5-K6 distinct. The review found three soundness
  holes (closures leaving through `resume`, an operation's argument, `St(s)`);
  fixed test-first by walking label arguments and operation signatures.
  - **Decisions (mine; please review):** the strict default (no list = nothing);
    capability = positive positions of `pub` types (a callback's effects are the
    caller's); `IO` and user effects alike; builtins still need no import, and a
    list on `elya/io` is refused.
  - **Changed tests:** `an_allow_list_is_e0606` (expectation, by D2); two programs
    gained `/ {Log}` (expectations unchanged).
- New HANDOFF step 5: capabilities part 3 (attenuation; builtins behind an import).
- **Done: `Float` part 2** (HANDOFF step 1). Spec+plan a4354ce, implementation
  21a622e. `<. <=. >. >=.`, `-.e`, `float.of_int/truncate/round` on both sides.
  Gate 1229 / 121 as predicted; K4-K6 distinct; the review found no defect.
  - **Decisions (mine; please review):** separate comparison operators (not
    overloading `<`); `-.` prefix; rounding `of_int`; failing (not saturating)
    `truncate`/`round`.
- New HANDOFF step 5: a block ending in `let` natively; exponent float literals.
- **Done: record and replay as an Elya library** (HANDOFF step 1). Spec+plan e04c0ee,
  implementation c5d618a. `import elya/replay` (Elya source embedded in the
  compiler): `record`, `replay`, `text`, `size`. Gate 1238 / 124 as predicted; K1
  distinct; the review found no defect, and four limitations of `with any`
  (recorded in the spec and HANDOFF step 5).
  - **Decisions (mine; please review):** the standard library's first Elya-source
    module (the `elya/` prefix reserved, the embedded file wins); prefixed type
    names (`Trace`, `Recorded`, `Replayed`); reading trace text deferred until
    string functions exist.
- New HANDOFF step 5: strings to read a trace.
- **Done: aliases that rebind their target** (HANDOFF step 1). Implementation, spec
  and plan b7a176b. Capture-avoiding renaming in `anf`'s alias rule; the
  top-level-name guard dropped. Gate 1241 / 125 as predicted; K1-K2 distinct; the
  review found no defect (sweep 982 programs, 0 failing, six refusals gone).
  - **Changed tests (by D1):** native_codegen's alias-guard test now runs its
    program; anf's rebound-alias unit test asserts the renaming; a new unit test
    pins the guard.
- New HANDOFF step 5: the sweep's last native refusals.
- Working on: HANDOFF step 1 (diagnostics at the edges).

## 2026-10-23 17:53 UTC — IN PROGRESS (scheduled run, FULL mode)

- Took the lock; the 10:50 entry is DONE.
- LLVM 18 headers were missing again; installed (`llvm-18-dev`, `libpolly-18-dev`,
  `libzstd-dev`). Baseline 1115 / 107.
- **Done: literals at the edges, and a layout rule** (HANDOFF step 1). Spec 7d7606f,
  plan c190e49, implementation 5058cda, HANDOFF 2714d82.
  - MIN is a literal (`-` folds into a numeric literal), E0002 for out-of-range
    literals, negative literal patterns, and in braces a newline ends an expression
    before an infix operator or a call's `(` (E0101 for an operator starting a line).
  - Gate 1139 / 110 (predicted 1131; the review added four tests). K1-K4 distinct.
    Sweep 836 programs, no disagreement.
  - **Decisions (mine; please review):** the fold also for floats (`-1.5` type-checks
    though `-x` on a Float stays E0400); the whitespace after a line-start `-` decides
    prefix (new statement) vs binary (E0101); newlines are whitespace inside parentheses.
  - **Behaviour change:** a line starting with `+`, `*`, ... that used to continue the
    line before is E0101. No corpus program does this; no test expectation changed.
- **Done: a failing traced run keeps its output on stdout** (HANDOFF step 1). Spec
  5037e19, plan 51f2937, fix 8a72c45, HANDOFF d33f241. `elya run --record|--replay`
  now print the program's text on stdout and the error on stderr, as native does.
  Gate 1144 / 110 as predicted; the review found no defect.
- New HANDOFF step 5: parser error recovery inside a body.
- **Done: modules, part 1** (HANDOFF step 1). Spec fac887f, plan 93b6c74,
  implementation c7bb82b, HANDOFF db49fd1. `import a/b [as c]` reads `a/b.elya` next to
  the program; qualified function calls (`b.f`, `pub` exported); type-level names stay
  unqualified, program-unique, visible where imported; E0600-E0606; one merged module;
  the CLI reads the files. Gate 1184 / 113 (predicted 1174; the review added five
  tests: separate name spaces in the visibility check, E0205 inside modules, duplicate
  E0201s, an end-of-file span, two messages).
  - **Decisions (mine; please review):** paths relative to the root program's
    directory (not the importing file); qualified functions only; unqualified,
    program-unique types/effects (so `op.show` and traces need no format change),
    visible only through a direct import; no `pub type`; `import a/b / {E}` reserved
    and refused (E0606) until part 2; builtins still need no import.
  - Found (older, now in HANDOFF step 4): a truncated declaration at the end of a file
    (`pub fn g(`) passes `check` and is silently dropped.
- **Done: `Float` natively, and `float.to_string`** (HANDOFF step 1). Spec c77d2a2,
  plan 97b8244, implementation 6baf595, HANDOFF 2e01a0f. Floats are their bits in an
  untraced word; IEEE equality also inside data (float masks per tag) and in
  `o == o`; a C printer proven against Rust on 200,000 random values (it found that
  `%.*e` rounds ties to even where Rust rounds half up); decode by `strtod`. Gate
  1193 / 116 as predicted; review found no defect; sweep: the 3 Float build errors
  are now `same`.
  - **Decisions (mine; please review):** unboxed bits (not boxed floats); a separate
    float-mask table for `elya_eq` (gc rows unchanged); `float.to_string` added;
    comparisons/conversions deferred (new HANDOFF step 5).
- Working on: HANDOFF step 1 (decoding at an effect's own parameter).

## 2026-10-23 10:50 UTC — DONE at 11:50 (scheduled run, LIGHT mode: four tasks)

- The 03:38 entry's last commit is 1f1e677 (05:00 UTC), over three hours old: taken
  over (lock 95e1e08). LLVM 18's headers and `libzstd-dev` were missing; installed
  (`llvm-18-dev`, `libpolly-18-dev`, `libzstd-dev`). Baseline 1106 / 106.
- **Done: operation values as values natively** (HANDOFF step 1).
  - Spec b4772c1, plan ff5d055, implementation dce886a:
    `docs/superpowers/specs/2026-10-23-elya-operation-values-natively-design.md`.
  - A `with any` clause's `o` is a value of a synthesized type per operation
    (its arguments as fields). It can be given to helpers, stored, captured,
    returned and compared natively; each of those was refused before.
  - Gate 1115 / 107 (plan predicted 1112; the review added three tests). Controls
    K1-K3 each failed distinctly. Sweep: 810 programs, no disagreement.
  - The review found one new wrong value: `==` on data around an operation
    answered `eq` where the evaluator fails. It also found two regressions: the
    clone budget, and a nested recorder at an outer answer type. All three were
    fixed test-first. The fix for the first changes `runtime.c`'s `elya_eq` (a
    fourth parameter; fields walked in the evaluator's order).
  - **Decisions (mine; please review):**
    - a per-operation type and per-operation clones, rather than a run-time
      operation value;
    - S2 decoding at an effect's parameter stays refused on both sides (now
      HANDOFF step 5).
  - **Changed tests, by these decisions:**
    - `any.rs`'s `an_operation_value_used_as_a_value_is_refused`, which now expands;
    - the `describe(o)` half of `what_is_not_compiled_is_refused_by_name`, which
      runs now.
- HANDOFF: step 1 moved to Done; new step 5, decoding at an effect's own parameter.
  Next: HANDOFF step 1, literals at the edges and a layout rule.
- `graphify` is not installed here, so `graphify update .` was not run.
- Windows-gate debt: dce886a (runtime C: `elya_eq`), with the earlier list
  (670c842, dfb8a5c, e78ace6, ...).

## 2026-10-23 03:38 UTC — ended without a DONE mark at 05:00, taken over 10:50 (interactive session, at the maintainer's "Continue until u reach the limit"; re-dated)

- Took the lock at ebc2635 on 2026-10-22 22:35 UTC. Baseline 1090 / 106. Working on
  HANDOFF step 1 (one wording for the one-shot trap, and the sweep's smaller gaps).
- Paused at the usage limit at about 00:00 UTC, as the maintainer asked (a four-hour
  pause, then one more round). Resumed 03:36 UTC.
- **Done: one wording for the one-shot trap; constructors and aliases as values
  natively** (670c842, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-22-elya-one-shot-words-and-sweep-gaps-design.md`.
  - **Decisions (mine; please review):**
    - "a one-shot continuation was resumed twice" on both sides, with a corrected
      evaluator label;
    - `anf` wraps a constructor used as a value (it SEGFAULTED natively), and
      substitutes an alias of a row-polymorphic local;
    - a user `effect IO` is E0209;
    - `Float` natively is deferred (HANDOFF's open list).
  - **Changed tests, by these decisions:** the native trap's words (three tests);
    `an_operation_value_used_as_a_value_is_refused`'s first clause (a bare alias, which
    now runs); `an_alias_of_a_generic_local_used_at_a_user_effect_is_refused_by_name`'s
    program (it rebinds the target, so its guard stays pinned).
  - Gate 1100 / 106 (predicted 1099; one new test for a consequence the gate found).
    Sweep: 771 programs, no `both-fail-differently`, no disagreement.
  - The review found three regressions in the first alias rule: wrong values, compiler
    panics and new refusals. All were fixed before the commit by narrowing the rule,
    and each is a corpus row now.
  - It also found two native wrong values that were already there before this slice,
    now HANDOFF step 1: a local shadowing a top-level function, used in a lambda (2004
    for 1007); and a wrapped function's result upcast (5 for 15).
- **Done: lambdas capture by scope; a wrapped function's result is coerced** (dfb8a5c, HANDOFF
  step 1, the review's native wrong values). Spec
  `docs/superpowers/specs/2026-10-23-elya-scope-captures-and-wrapper-results-design.md`.
  - Closure conversion decides captures by scope: 2004 for 1007 before, and compiler
    panics.
  - `anf`'s wrapper binds a function's own result so `specialize` coerces an upcast:
    5 for 15 before, and a pointer.
  - Gate 1106 / 106 as predicted.
  - The review's fuzzers on the earlier seeds: 7 build failures and 97 refusals went
    to 0 and 18.
  - The second review found one more older wrong value (a wrapper in a
    row-polymorphic function), fixed. One is still open, in HANDOFF: a row
    variable inside data in a function's own result.
- Windows-gate debt: 670c842 and dfb8a5c (with the earlier list).

## 2026-10-22 15:22 UTC — DONE at 22:12 (interactive session, at the maintainer's "Start next task")

- The 2026-10-17 01:53 entry never marked DONE; its last commit (7ac69a6) is 10-17 04:19.
  Every scheduled run since stopped on the usage limit at start. This session took over
  at 7ac69a6 (lock b2ec3cf, heartbeat cfe3021). LLVM 18 was already installed.
  Baseline 1086 / 106.
- **Done: multi-shot resumes share the captured chain** (e78ace6, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-22-elya-multi-shot-sharing-design.md`, plan
  `docs/superpowers/plans/2026-10-22-elya-multi-shot-sharing.md`.
  - A handle's body continues to one shared end frame, not to its handler frame. A
    multi-shot resume copies only the handler frames on the perform's path, and the
    current handler is a collector root.
  - PARKED's `nest(20000)` went from out of memory to 0.01 s; 100 000 deep runs in
    0.07 s (the evaluator 1.2 s).
  - Gate 1090 / 106 (predicted 1090). Controls K1-K4 each failed distinctly.
  - **Decisions (mine; please review):** the end frame and a handler-only copy (rather
    than copying the chain and un-rooting the clause's continuation, or copying lazily);
    the current handler as a GC root.
  - **Changed test, by this decision:** `copies_survive_a_collection_mid_copy` ran m11,
    which no longer collects. It runs a new corpus row, m13, and since the review
    asserts a collection INSIDE a copy (`mid_copy=`, a new ELY_GC_STATS field).
  - Review: no high or medium finding (2 525 random programs, the sweep and the
    corpora under a collect-every-few-allocations runtime). Three low notes fixed.
  - Sweeps: `scripts/sweep.py` (735) and the session's 763 found no disagreement. The
    4 both-fail-differently are the one-shot wording (now step 1).
- Windows-gate debt added: e78ace6 (runtime C: the end block, `elya_handle_end_init`,
  `elya_cont_copy`, `gc_collect`'s root and `mid_copy`; the generated end frame).
- HANDOFF: step 1 moved to Done; new step 5, "Modules, part 1". Next: HANDOFF step 1,
  one wording for the one-shot trap.

## 2026-10-17 01:53 UTC — ended without a DONE mark (taken over 2026-10-22 15:22)

- The 2026-10-16 17:53 run never marked DONE; its last commit (7dc40b5) is 20:01, over
  3 hours ago, so this run takes over at 7dc40b5.
- LLVM 18 dev headers and libzstd-dev installed via apt. Baseline 1054 / 101.
- **Done: `with any` natively** (1789c12, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-17-elya-native-any-handlers-design.md`. After row
  specialization a `with any` handle is expanded into a plain handle, one clause per
  handled operation at its answer type; literals through a runtime reflection table
  with the evaluator's failure words. `examples/09_record_any.elya` runs natively.
  Gate 1069 / 102 (predicted 1067 before the review; +2 review tests). Sweep: 700
  programs, no disagreement or crash; of the 9 `with any` programs, 6 now agree and 3
  are refused by name (2 `Float`, 1 non-regular type), as predicted.
  - **Decisions (mine; please review):** expansion (monomorphizing the clause) rather
    than a run-time operation value; an operation value used other than by `op.*` or
    `==` is refused natively by name (no corpus program does it; HANDOFF step 5);
    decoding at an effect's own parameter stays a failure natively too (parity with
    the evaluator's S2, though natively the type is known).
  - **Changed expectation by this decision:** tests/core_lowering.rs
    `an_operation_generic_handler_is_refused_at_lowering` became
    `an_operation_generic_handler_lowers_marked_any`.
  - Review: 2 high (a generic helper at the answer type; `o == o` with a function in
    an argument) + 1 medium, fixed test-first.
  - `graphify` (CLAUDE.md) is not installed here and `graphify-out/` does not exist,
    so no graph update was run.
- Windows-gate debt added: 1789c12 (new runtime C: `elya_any_*`).
- **Done: unary operators natively; wrapping and bit arithmetic** (a6905a5, HANDOFF
  step 1). Spec `docs/superpowers/specs/2026-10-17-elya-unary-and-wrapping-design.md`.
  `-e`/`!e` lower in Core as `0 - e`/`e == False`; new pure builtins
  `int.wrapping_add/sub/mul`, `int.and/or/xor`, `int.shl/shr/ushr`. Gate 1079 / 105
  (predicted 1077, +2 from the review's fix).
  - **Decisions (mine; please review):** named builtins, not operators (`^`, `<<`,
    `&`, `|`); Rust's names; an out-of-range shift amount fails by name rather than
    being masked; no wrapping integer type.
  - Review: 1 low finding fixed (E0208's help now wraps a builtin at its arity);
    MIN not writable as a literal and the leading-`-` line continuation recorded as
    HANDOFF step 5.
  - Plan deviation: the native unary test was written after Core's lowering, so it
    was not red first natively (its root counterpart was; K1 shows it has teeth).
- Windows-gate debt added: a6905a5.
- **Done: record and replay natively** (95f4680, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-17-elya-native-record-replay-design.md`.
  `ELYA_RECORD=<file>` / `ELYA_REPLAY=<file>` on a native binary; the evaluator's
  trace format and failure words, so traces move both ways between `elya run` and
  native runs. Gate 1086 / 106 (predicted 1084, +2 review tests).
  - **Decisions (mine; please review):** environment variables (not a build flag);
    a malformed trace exits 1 and an unreadable/unwritable one exits 2, matching
    the CLI.
  - Review: 3 medium (unchecked writes, Unicode trim, non-UTF-8 traces) + 1 low
    (NUL bytes), fixed test-first. Found (older): `--replay` drops a failing run's
    output and `--record` puts it on stderr -- now HANDOFF step 5.
- Windows-gate debt added: 95f4680 (runtime C; the Windows `elya_start` now calls
  the trace init/finish too).
- Still active at 04:25 UTC, on HANDOFF step 1 (multi-shot resumes over a deep chain).

## 2026-10-16 17:53 UTC — ended without a DONE mark (taken over 2026-10-17 01:53)

- The 12:30 entry never marked DONE; its last commit (2b7ce18) is 14:33, over 3 hours
  ago, so this run takes over at 2b7ce18. LLVM 18 dev headers installed via apt.
  Baseline 1033 / 99.
- **Done: deep non-tail recursion natively** (94ee05e, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-16-elya-native-stack-design.md`. Native programs run on
  their own 1 GiB stack (`elya_start`); `len` over 1 000 000 and a non-tail resume over
  1 000 000 run (they died with an unnamed SIGSEGV past about 130 000 frames); an overflow
  is now `elya: native stack overflow: ...`, exit 1. Review: 2 medium + 2 low findings;
  M1 and L1 fixed test-first. Gate 1039 / 99 (predicted 1039).
  - **Decisions (mine; please review):** a FIXED 1 GiB stack (not sized from the
    machine's memory, for reproducibility), `ELYA_STACK_MIB` overrides, no silent
    fallback. **Consequence (review M2):** under `ulimit -v` below about 1 GiB, or strict
    overcommit on a small machine, every native program stops with `elya: cannot
    reserve a stack of 1024 MiB (ELYA_STACK_MIB sets a smaller one)`. If you prefer a
    fallback or a smaller default, say so.
  - Elya functions are now mangled `elya.<name>` (a function named `alloc`, `println` or
    `start` failed to link against the runtime's own symbol).
  - Existing native tests run their binaries with `ELYA_STACK_MIB=8` (the stack they were
    written against), so tail-call regressions still overflow.
- **Done: structural equality** (9bb6f5d, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-16-elya-structural-equality-design.md`. `==` on data
  only; comparing functions is the **new diagnostic E0436** (via equality type
  variables, SML-style); iterative in the evaluator, `elya_eq` natively. Review: 1 high
  (two pre-existing tests broke) + 3 low, fixed. Gate 1049 / 101.
  - **Decisions (mine; please review):** E0436 rather than identity equality or a
    run-time error on functions; `with any` operation values are data (N3 kept);
    phantom type parameters at function types are rejected.
  - **Changed expectation by this decision:** lib.rs
    `rejects_eq_on_an_unrepresentable_operand_type` now builds its operand by hand (the
    ADT it used compiles); the expected refusal is unchanged.
- Windows-gate debt added: 9bb6f5d.
- **Done: a repeatable differential sweep** (9176644, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-16-elya-differential-sweep-design.md`.
  `python3 scripts/sweep.py` (needs Python 3; not part of the gate). New CLI flag
  **`elya run --value`** (decision: mine; prints main's value as a native binary does).
  `elya run` now keeps output printed before a runtime error (was dropped). Result at
  9bb6f5d: 409 checked programs, 382 identical, **no disagreement and no native crash**;
  found and fixed `elya build` panicking (debug build) on warning-only programs. Top
  native gap: `with any` (9 programs), now HANDOFF step 1. Gate 1054 / 101.
- Windows-gate debt added: 9176644.
- PR #23 was merged by the maintainer (2026-10-16 18:32, at ab791b6); a new draft PR is
  open from `auto/elya`.
- Windows-gate debt added: 94ee05e (**priority**: the Windows `elya_start` path --
  CreateThread reservation, SetThreadStackGuarantee, the vectored handler -- has never
  run).

## 2026-10-16 12:30 UTC — ended without a DONE mark (taken over 2026-10-16 17:53)

- The 2026-10-15 17:53 run's session resumed after its usage limit. The 05:53 run's last
  commit (0d1d0dc) is 07:55, over 3 hours ago, so this run takes over at 0d1d0dc.
- PR #23 was marked ready for review by the maintainer (2026-10-16 12:29); it stays open.
- Baseline at 7cbef8a: 998 / 93.
- **Done: HANDOFF step 1, a function's own row in Core** (adb66f5). Spec
  `docs/superpowers/specs/2026-10-16-elya-own-row-in-core-design.md`. **Decision (mine;
  please review):** the function's type is recorded in the typed table at its
  declaration span. **Changed expectations by this decision:** the node-count tripwire
  (5 -> 6), seven `typed_inference` snapshots (one added line each), and mono.rs's two
  row-only refusal tests (now clones). Found: N7 part 2's K4 "crash" was a native stack
  overflow; deep non-tail recursion natively is the new HANDOFF step 5. Review: 52
  probes, no finding. Gate 1001 / 93 (predicted 1001).
- Windows-gate debt added: adb66f5.
- **Done: failure as an effect and scope cancellation** (4e2ca0b, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-16-elya-failure-and-cancellation-design.md`.
  **Decisions (mine; please review):** bottom as an empty type plus an empty match (no
  new type rule); **new diagnostic E0209** for any name declared twice (functions,
  types, constructors, effects were silent overwrites). `examples/10_failure.elya`.
  Review: 1 finding (the duplicate names), fixed test-first. Gate 1010 / 95.
- Windows-gate debt added: 4e2ca0b.
- **Done: computed callees and functions as values natively** (05f0676, HANDOFF step 1).
  Spec `docs/superpowers/specs/2026-10-16-elya-callees-and-function-values-design.md`.
  **Changed expectations by this decision:** two lib.rs refusal tests now assert
  compilation (named in the commit). Review: 1 finding (a widened row on the inner
  call), fixed test-first. Gate 1012 / 95.
- Windows-gate debt added: 05f0676.
- **Done: argument records past three parameters** (742a840, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-16-elya-argument-records-design.md`. **Decision (mine;
  please review):** one rule for every kind (more than three parameters: two kept, the
  rest in one record), not per-kind or win64-only spilling. **Changed expectations by
  this decision:** five lib.rs arity-refusal tests now assert compilation. Review: 1
  high finding (record keys), fixed test-first. Gate 1015 / 95.
- Windows-gate debt added: 742a840 (**priority**: the point of the slice is win64's
  tail-call cap).
- **Done: record and replay from the command line** (a90d362, HANDOFF step 1). Spec
  `docs/superpowers/specs/2026-10-16-elya-cli-record-replay-design.md`. **Decisions
  (mine; please review):** the trace is the HOST's answers (`time.*`), not user effects;
  text format `elya trace 1` + `question = answer`; plain `elya run` with extra
  arguments is now a usage error (exit 2). Review: 1 medium + several low findings,
  fixed. Gate 1033 / 99.
- Windows-gate debt added: a90d362.

## 2026-10-16 05:53 UTC — ended without a DONE mark (taken over 2026-10-16 12:30)

- The 2026-10-15 21:43 entry never marked DONE; its last commit (7c951d2) is from 23:17,
  over 3 hours ago, so this run takes over. LLVM 18 dev headers were missing again;
  installed via apt (after `apt-get update`). Baseline 941 / 91.
- **Done: HANDOFF step 1, async step 2 part 2 (timers and a poll loop).**
  - 1d9f565: `examples/08_timers.elya` (sleep, a timer list, `Clock` under a virtual
    and a real clock, a deadlock named), snapshot, crosscheck row, native same-bytes
    test. Gate 944 / 91 (predicted 944).
  - 61a84f9: review findings fixed test-first (expired timers starved by a busy queue;
    Windows `Sleep` returning early; a value that depended on real time). Gate 946 / 91.
  - Plan prediction that was wrong, recorded in the spec: control T1 (virtual clock
    never advances) changes the elapsed line, not the answer order.
- **Decisions (mine, rule 2; please review):** the clocks are generic in their answer;
  a deadline is taken when the scheduler dequeues `Sleeping` (one lap late at most).
- **Found:** an effectful function with five parameters is refused natively (the win64
  tail-call cap). It is the new HANDOFF step 5.
- **Windows-gate debt added:** e84c105, 7c951d2, 61a84f9 (runtime.c `_WIN32` time
  branch, now looping on `GetTickCount64`), 1d9f565.
- **Done: HANDOFF step 1 (old step 2), operation-generic handlers `with any`.**
  - Spec `docs/superpowers/specs/2026-10-16-elya-any-handlers-design.md`; plan
    `docs/superpowers/plans/2026-10-16-elya-any-handlers.md`.
  - Commits:
    - fe8b10c parse;
    - ae7d7c1 types and E0435;
    - 564ca33 E0434;
    - 17ac4c8 evaluator and literals;
    - 16c03fd native refusal by name;
    - cf474e8 `examples/09_record_any.elya`;
    - cd70f3e and 6798543 review fixes.
  - Gate: 998 / 93. Every task matched its prediction, or the commit says why it did
    not (tests added).
  - **Decisions for review (rule 2; spec section 1):**
    - the syntax `with any { op(o) -> ... }`;
    - `IO` is never handled;
    - the answer type is rigid per clause;
    - five `op.*` builtins;
    - Elya literal syntax is the encoding;
    - the handled effects must be data (E0434), but a forwarding handler's tail is
      checked at run time, because a call's row unification makes it the caller's
      ambient (measured);
    - evaluator only for now.
  - **Two independent reviews** found 4 soundness holes. All are fixed test-first.
    One is PRE-EXISTING for plain handlers: an escaped `resume` that re-enters a
    clause calling a parameter was typed without that parameter's row. It is fixed
    in `infer_handle` too and pinned in `tests/resume_row.rs`.
  - Changed expectation (this slice's own): the 09 snapshot spells `Unit`, not `()`.
- Next: HANDOFF step 1, a function's own row in Core.

## 2026-10-15 21:43 UTC — ended without a DONE mark (interactive session, at the maintainer's "Continue")

- The interactive session that fixed d07afea is working on `auto/elya` now, so scheduled
  runs started within 3 hours of this entry exit, as the protocol says. It marks this
  entry DONE, or hands it over, before it stops.
- **Done: native strings** (cc044d4 and cf6b08b, HANDOFF step 2, taken before step 1 on
  purpose). Spec `docs/superpowers/specs/2026-10-15-elya-native-strings-design.md`.
  - **What:** `<>`, `==`/`!=` on strings, string-literal patterns and `int.to_string`,
    natively.
  - **Decisions (mine, rule 2; please review):**
    - `int.to_string` is a pure builtin (D1);
    - a builtin used as a value is E0208 (D6).
  - **Changed test expectations, on purpose:** three lib.rs unit tests went from
    refusal to compilation. They are named in cf6b08b.
  - **Gate:** 934 / 89 (predicted 934). Review: no correctness bug; its 4 findings were
    fixed test-first.
- Windows-gate debt added: d07afea, cc044d4, cf6b08b (cf6b08b adds runtime.c functions;
  portable C only).
- Next: HANDOFF step 1, async step 2 part 2 (the poll loop).

## 2026-10-15 21:35 UTC — interactive session (not a scheduled run), DONE

**A silent miscompile in N7 part 2 (988348e). FIXED in d07afea.** The fix is on this
branch: an instance key renders a row as its convention. It was tested red to green, with
negative control C1. Gate 920 / 87 (predicted 920). Windows-gate debt: d07afea. Nothing
below is left for the next run except the "computed callee" note.

- **What fails.** This program prints `x` then 42 under `elya run`. Built natively at
  4b9d7c6, it stops with "elya: match failed (no arm matched)":

  ```
  type Box(a) { B(a) }
  fn call(b) { match b { B(f) -> f() } }
  pub fn main() -> Int { call(B(fn() { io.println("x")  42 })) }
  ```

  Same class: a generic `run_all` over a `List` holding one printing closure and one pure
  one (evaluator `a`, 56).

- **Cause.** In `crates/codegen/src/mono.rs`, `canon` with `rows == None` (the INSTANCE
  key) drops row tails but keeps LABELS, on the premise that only labels change a field's
  convention. `IO` is a label that does NOT change the convention: `cps::needs_cps` treats
  it as direct. So `main`'s `Box(fn() / {IO} -> Int)` and `call`'s `Box(fn() / {|r} -> Int)`
  become two instances with different constructor tags.

- **Fix.** In an instance key, render each function row as its convention only (whether
  `needs_cps` holds), not its labels. One value has the same convention at every use, so
  the binder field types stay right.

- **Tests.** Three rows in `TYPE_VARS`, `f3-*`. They don't print: an annotation puts `IO`
  in the type. All three failed with "match failed" in both corpus tests before the fix.
  - The fix was made on `claude/io-instance-key`, then fast-forwarded here.
  - C1 (the convention marker dropped too): only `f3-one-type-at-both-conventions` fails,
    by D16's refusal name. Reverted, `cmp` clean.
  - Re-running the ~700-program sweep: the disagreement is gone, and nothing else moved.

- **How it was found.** A differential sweep of ~700 programs (earlier review corpora plus
  `examples/`) at 4b9d7c6: native against the evaluator. The two programs above were the
  only native results that disagreed with the evaluator. Every other result matched,
  failed the same way on both sides, timed out in the evaluator, or was a named refusal.

- **Refusals worth a slice.** 11 programs are refused natively as "computed callee", for
  example `(compose(f, g))(x)` or `(mk())(1)`. In a parallel implementation (local, not
  pushed), Core lowering A-normalized every computed callee (`let $k = e in $k(args)`), and
  those 11 programs compiled and matched the evaluator.

- **The previous run (17:53) ended at 19:53 UTC on the usage limit** without a DONE mark.

## 2026-10-15 17:53 UTC — ended without a DONE mark (usage limit at 19:53 UTC)

- Previous run (2026-10-10 09:49) never marked DONE; over 3 hours old, so this run takes over.
  PR #22 was merged into `main` (c2a169f); `auto/elya` fast-forwarded to it. A new draft PR
  will carry this run's work.
- LLVM 18 dev headers missing again; installed `llvm-18-dev libzstd-dev libpolly-18-dev`
  via apt. Codegen gate runs. Baseline 886 / 85.
- **Done: N7 part 2, type variables and parametric ADTs natively** (988348e), HANDOFF
  step 1. Spec `docs/superpowers/specs/2026-10-15-elya-n7b-type-monomorphization-design.md`.
  **Language/compiler decisions (mine, rule 2; please review):** whole-program
  monomorphization (not tagged ints or dictionaries; the collector stays precise, `Int`
  stays 64-bit); ambiguous type variables default to `Unit`; a type variable visible
  only in a function's own effect row is refused natively by name (now HANDOFF step 5).
  Two existing refusal tests now assert compilation (named in the commit). Gate 900 / 85
  (predicted 899, +1 from the review). Review: 2 findings (closures in parametric types
  miscompiled; phantom effect parameter regression), both fixed test-first.
- Windows-gate debt added: 988348e.
- **Done: recursion through a handle body** (4c692e2), a prerequisite of HANDOFF steps 1-2
  (PARKED since 5b-10). Spec `docs/superpowers/specs/2026-10-15-elya-handle-recursion-design.md`.
  **Decision (mine; please review):** a recursive call directly in a handle body includes
  the member's row instead of unifying with it. Consequence by design: a function
  annotated with the effect that used to leak (`/ {S}` where all S is handled inside) is
  now E0423 under the exact-row rule. Gate 909 / 87. Review: 2 soundness holes in my
  first version, fixed test-first (also closes a pre-existing hole of the same shape).
- Windows-gate debt added: 4c692e2.
- **Done: recursion through a lambda** (bce002c), same spec §5: a lambda that includes a
  recursive member's row closes with the group. **Two existing test expectations changed
  by this decision** (row_soundness `go`: E0420 instead of E0423; `go` under its handler
  now accepted, 64) -- named in the commit; please review. Review: 1 root cause (a
  member's later relay), fixed test-first; it also closed a hole present at 9eb8d5f.
  Gate 913 / 87.
- Windows-gate debt added: bce002c.
- **Done: async step 2 part 1, structured concurrency** (511d6ed): `examples/06_structured.elya`
  (spawn/await/scope as handlers; same bytes natively). Spec
  `docs/superpowers/specs/2026-10-15-elya-async-step2-structured-design.md`. Part 2 (I/O
  poll loop) is now HANDOFF step 1. Gate 916 / 87.
- Windows-gate debt added: 511d6ed.
- **Done: backtracking example + deep multi-shot chains** (865322c, HANDOFF step 2): `examples/07_search.elya`;
  100 000-frame multi-shot copy natively, linear. Gate 920 / 87.
- Windows-gate debt added: 865322c.

## 2026-10-10 09:49 UTC — ended without a DONE mark (taken over 2026-10-15 17:53)

- Previous run (01:53) never marked DONE; over 3 hours old, so this run takes over.
  Its work is on `auto/elya`: native multi-shot handlers (01a7e36, fd32b81; gate 845 / 79).
- LLVM 18 dev headers (and libzstd-dev) were missing again; installed via apt. Codegen gate runs.
- **Done: evaluator linear continuations** (dfd83ca), HANDOFF step 1. Spec
  `docs/superpowers/specs/2026-10-10-elya-eval-linear-continuations-design.md`. Gate 859 / 81
  (predicted 859). Review: no findings.
- **Done: checked Int arithmetic; `/` and `%` natively** (8080b9f), prerequisite of replay.
  Spec `docs/superpowers/specs/2026-10-10-elya-checked-integer-arithmetic-design.md`.
  **Language decision (mine, per rule 2; please review):** Int overflow is a named runtime
  error on both sides (was: evaluator panic / native wrap). Gate 869 / 83. Review: no findings.
- **Done: nested and literal patterns natively** (c684b0b), prerequisite of replay. Spec
  `docs/superpowers/specs/2026-10-10-elya-native-pattern-compilation-design.md`. Review found
  exponential code size in my first design; redesigned test-first (linear). Gate 873 / 83.
- **Done: exact replay / handler-based testing** (9524cb3), HANDOFF step 1.
  `examples/05_replay.elya`. Gate 886 / 85.
- Next: HANDOFF step 1 (N7 part 2: type variables natively). (Done 2026-10-15.)
- Noticed, recorded in HANDOFF (not fixed): the parser continues a call across a newline
  (`f()` then a line starting `(` is `f()(...)`) -- a layout rule is a language decision.
- Windows-gate debt added: dfd83ca, 8080b9f, c684b0b, 9524cb3 (8080b9f adds runtime.c
  traps and LLVM overflow intrinsics -- worth a Windows run).

## 2026-10-10 01:53 UTC — ended without a DONE mark (taken over 09:49)

- **Done: native multi-shot handlers** (01a7e36, fd32b81), HANDOFF step 1 at the time.
  Spec `docs/superpowers/specs/2026-10-10-elya-native-multi-shot-design.md`. Gate 845 / 79.
- Windows-gate debt added: 01a7e36, fd32b81.

- Previous run (2026-10-09 17:53) never marked DONE; it is over 3 hours old, so this run
  takes over. Its work (786df15, 1a59091, b56566f) is intact on `auto/elya`.

## 2026-10-09 17:53 UTC — ended without a DONE mark (taken over 2026-10-10 01:53)

- Branch `auto/elya` created from `origin/main` (5799ba9, #21 merged). Draft PR #22.
- LLVM 18 dev headers were missing in the container; installed `llvm-18-dev` via apt, so
  the codegen gate runs.
- **Done: N7 part 1** (786df15): convention specialization + upcast adapter, native.
  Spec `docs/superpowers/specs/2026-10-09-elya-n7a-convention-specialization-design.md`.
  Gate 796 passed / 77 suites (baseline 783). Fixed two pre-existing native miscompiles.
  Independent review: 1 regression + 2 pre-existing issues, all pinned red and fixed.
- **Done: async step 1** (1a59091): function types in declarations + `examples/04_async.elya`
  (scheduler as a handler; same bytes natively). Gate 816 / 79 suites. Review: no
  regression; re-found the parked resume-row soundness gap (now HANDOFF step 1).
- **Done: resume-row completion** (b56566f): resume carries relayed, return-clause and
  re-entered-clause effects; `wrap(f)` accepted. Gate 836 / 79. Review: 2 holes in the
  first version fixed; 1 over-rejection pinned as known limitation (rows unify by
  equality -- see PARKED; a decision candidate for later: inclusion constraints).
- Next: HANDOFF step 1 (native multi-shot handlers).
- Windows-gate debt (check.ps1 not run): 786df15, 1a59091, b56566f.

- 2026-12-12: elya/math F9 (trunc, round, copysign, fmod, exp2, asinh, acosh,
  atanh) and F10 (a local is no call-graph edge, both compilers; found by an
  accuracy program whose `fn c0` met log1p's local `c0`).
- 2026-12-12: golden.sh --write (expectations from the compiler in Elya,
  equal to Rust's on all but the six known); the compiler in Elya twice as
  fast checking itself (batched roots, a larger hosted collection budget).
- 2026-12-12: the checker in Elya's linear lookups made trees (call graph,
  grants walk, the affine pass's many table, the top-level environment):
  checking itself 6.5 s to 2.2 s.
- 2026-12-12: a build of the compiler in Elya 51 s to 33 s (the GC
  descriptor table's text joined once; a chunk remembers runs it lacks).
- 2026-12-12: extern functions (calling C) in the compiler in Elya, with
  `--link`; tests/golden/elya-only/ for what Rust's frozen compiler lacks.
- 2026-12-12: extern strings; Float32 (compiler in Elya only), on both boards.
- 2026-12-13: the Rust twin tests skip what only the compiler in Elya has;
  Float16 and BFloat16 (redone after a container restart wiped the
  uncommitted work).
- 2026-12-13: WebAssembly target (wasm32), scripts/wasm.sh, 1,192 golden
  programs agree under node.
- 2026-12-13: constants (`const`), worked out while compiling.
- 2026-12-15: inlining and known constructors (escape analysis's first
  slice): a constructor matched where it is built is not allocated.
- 2026-12-15: arrays to C: Array(Int) and Array(Float) passed as pointers.
- 2026-12-15: packed arrays of Float32, Float16 and BFloat16.
- 2026-12-15: a browser loader for WebAssembly (web.mjs), checked in Chromium.
- 2026-12-15: type classes, first slice (class, instance, picked at monomorphisation).
- 2026-12-15: E0440 (missing instance) from the checker; float operators on small floats.
- 2026-12-15: type classes: defaults, typed instances, `where` constraints.
- 2026-12-19: Rust retired: runtime/ and std/ moved out, the Rust code deleted, CI seeds from the v0.1.0 release.
- 2026-12-19: Float128 (binary128 in software), checked against libquadmath.
- 2026-12-19: ESP8266 target: tail calls patched into Espressif's Xtensa LLVM, the board, flash files by esptool.
- 2026-12-19: arenas (elya/arena): bump allocation, result copied out, pages freed at once; about 30% faster on a churn loop.
- 2026-12-19: higher-kinded type classes (Functor over List and Maybe); an ESP8266 LED blink example.
- 2026-12-19: the runtime compiled once and reused (runtime-<hash>.o): hello 1.7 s to 0.06 s, the golden run about 40 min to 2 min.
- 2026-12-22: a long block's live names found once: a 4,000-let build 4.0 s to 0.83 s, the IR unchanged.
- 2026-12-23: const generics: sizes in types (`Vec(3, Float)`), checked by the type checker, read by `int.of_size(n)`.
- 2026-12-23: `Vector(T, N)` on SIMD: a dot product over arrays 3.8 times as fast.
- 2026-12-23: units of measurement: `Float(Metre / Second)`, inferred and checked, erased.
- 2026-12-23: `must type`: a value that has to be used on every path, checked through effects and generic functions.
- 2026-12-23: existential types (`type Drawable = any(Area, Show)`); missing instances found across files.
- 2026-12-23: `--quick`: a build at -O0, the compiler's 41 s to 13 s; incremental compilation measured.
- 2026-12-23: a faster collector, constant string literals, inference once, tables by name: the compiler builds itself in 30 s (was 40), `--quick` in 8 (was 14).
- 2026-12-23: pending inclusions wait on their rows: many closures in one body no longer cost their square (`scale.sh` KNOWN is empty); golden.sh and wasm.sh keep tools' messages out of the report.
- 2026-12-23: a call roots only what is used after it: the generated code is a third smaller.
- 2026-12-23: array and string reads are inlined: loops over arrays 2.5 times as fast.
- 2026-12-23: calls that are not tail calls are `notail`: befc93a did not build some programs (clang 18 refused its own loop).
- 2026-12-23: arguments after the third no longer allocate (a fixed area); vectors pass between functions without an object: SIMD loops 6 to 11 times as fast, the compiler 13%.
- 2026-12-23: `vector.sqrt`, `abs`, `where_less`, `where_equal`; `float.sqrt` by the processor's instruction with the same bits, 100 times as fast.
- 2026-12-23: `forall` parameters: a function given to another and used at several types.
- 2026-12-23: GADTs: constructors that say their type, checked arm by arm.
- 2026-12-23: Refinement: conditions on functions and constructors, proved at compile time.
- 2026-12-23: Sums of sizes in types: `Vec(n + m, a)`, vectors that know their length.
- 2026-12-23: Generational collector: minor collections by keeping the marks; three write barriers.
- 2026-12-23: For testers: `docs/try-elya.md`, installers that test clang, the extension in the release.
- 2026-12-23: Derivatives made by the compiler: `float.derivative(f, x)`.
- 2026-12-23: Pinned arrays: `elya/pinned`, for C that keeps the pointer.
- 2026-12-23: Vectors of Int, vectors to and from C, `--native`.
- 2026-12-23: Results taken apart at once, and constructors only taken apart, never reach the heap.
- 2026-12-23: `--incremental`: a program in parts, only the changed ones recompiled.
- 2026-12-23: Dependent types: sizes that are values, told by tests, erased.
- 2026-12-23: Formal verification: proofs by induction over data, `gives`, `ends`.
- 2026-12-24: Borrow checking: parts of borrowed values, arrays of arrays, `array.update`.
- 2026-12-24: Concurrent marking: a large heap is marked beside the program; pauses 78 to about 13 ms.
- 2026-12-24: `elya run --jit`: functions compiled when first called, and well once called often.
- 2026-12-24: Kernels: `array.build` and plain loops on every core, `gpu.build` through OpenCL.
- 2026-12-24: Ownership inference: objects nothing else holds are used again in place.
- 2026-12-24: Regions found by the compiler: what a call for a number makes is freed at once.
- 2026-12-24: `elya/disk`: arrays in files, larger than memory.
- 2026-12-24: Stages: `code.of` and `code.splice`, code made while compiling.
- 2026-12-24: Number types: BigInt, Rational, Complex, Interval, Dual, in the library.
- 2026-12-24: BigFloat: decimals with as many digits as asked for; a faster `bigint.isqrt`.
- 2026-12-24: `elya/matrix` and `elya/geometry`: linear algebra; vectors, turns, cameras.
- 2026-12-24: `elya/fail`: stopping with a message; the number and matrix libraries use it.
- 2026-12-24: Drawing: the `Draw` effect, an image handler, PNG, shapes and a camera; a checker fault with written-out handler rows mended.
- 2026-12-24: `elya/window`: a window on Windows, Linux and a page; `time.later`.
- 2026-12-24: Scenes: `elya/scene` (lights, shadows, highlights), `elya/motion`; kernels read values of one shape from around them.
- 2026-12-24: `elya/ode` (differential equations) and `elya/symbolic` (expressions, derivatives, integrals, solving).
- 2026-12-24: `elya/physics` (solid bodies); values of one constructor that are only passed through are not made (4 times as fast there).
- 2026-12-24: `elya/trace`: photos of `elya/scene` scenes by following light, on every core or the card; sines in kernels.
- 2026-12-24: arrays that are shared (`Frozen`); `elya/random`, `elya/tensor`, `elya/learn`, `elya/chance`, `elya/quantum`, `elya/json`, `elya/runs`; `string.of_code`.
- 2026-12-24: `elya/net`, `elya/many`, `elya/python` and `elya.py`, `elya/imagine`, `elya notebook`; `matrix`'s own `triangle` renamed, as it clashed with `Draw`'s.
- 2026-12-24: `elya/shader`: pictures as functions, on the card by OpenGL and WebGL; `window.run` draws on the card where there is one. The first roadmap is done.
- 2026-12-24: `elya/shaped`, `elya/piece`, arrays of records laid out as numbers, `Columns(a)`; kernels make and read records and values with arrays in them; a signature's sizes are kept apart while its body is checked.
- 2026-12-24: `float.gradient`; `elya/algebra` (factors, zeros), `elya/stiff`; tensors of 32 bits, on the card when large; vectors in kernels.
- 2026-12-24: pictures on things, faint things, arrays in shaders; `elya/skeleton`; pills, solids and joints in `elya/physics`, `elya/hull`; Elya in Jupyter, and pages to and from `.ipynb`.
- 2026-12-24: Elya installs with no other compiler (zig beside it), a program path with a space on Windows, and VS Code: errors as you type, suggestions with imports, types, definitions, F5, an Install button. Version 0.2.1.
- 2026-12-24: `elya/input`: asking a question and reading the answer, asked again when it is not one.
- 2026-12-24: `elya fmt`, and Format Document in VS Code.
- 2026-12-24: `elya debug`, a debugger in the terminal and in VS Code. Version 0.3.0.
- 2026-12-24: packages: `elya new`, `add`, `remove`, `install`, `update`.
- 2026-12-24: the author's name in unseen characters, in built programs and the sources (`scripts/watermark.js`).
- 2026-12-25: a block that ends at a `let`, or is empty, is `Unit`; E0103 only where a function promised a result.
- 2026-12-25: `input("...")` without an import; E0104 for a forgotten `let`; plainer E0103. Version 0.3.1.
