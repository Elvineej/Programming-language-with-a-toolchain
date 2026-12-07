# The diagnostic renderer in Elya

2026-12-06. Status: R0 built (every pass carries its labels and helps);
R1 stages (a) to (c) and R4 built 2026-12-07 (`selfhost/render.elya`); R3 built 2026-12-07. The last item left before Rust can
retire besides the evaluator's role as the tests' oracle (spec
`2026-11-28-elya-retiring-rust-design.md` T1 (3); T2 decided: `run` is build
and execute). Design choices are Claude's.

## 0. Measured first

`elya check` renders through ariadne 0.4.1 (`src/diag.rs`): byte offsets
(`IndexType::Byte`), every label red, the default config (Unicode box
characters, colours on, not compact, underlines on, label attached at the
middle, no cross gap). Over the repository's programs (990 taken from the
tests, the corpus: 817 files with a diagnostic, 6,744 diagnostics):

| layout | diagnostics |
|---|---|
| one label on one line | 6,669 |
| two labels | 47 |
| no label (the header and the file's first line) | 23 |
| a label spanning lines (`▶`) | 5 |
| labels in two files (`├─[`) | 10 files |
| a skipped stretch (`┆`) | 4 files |
| a help line | 364 files |

The larger half is not the renderer. The passes in Elya carry one span and
one message per diagnostic (`Diag(severity, code, message, start, end)`,
the dump form's fields): no label message, no second label, no help. Rust's
passes attach about 180 labels and helps (`with_label` / `with_help`, most
in `types.rs`, then `resolve.rs` and `modules.rs`), each with its own text.
Rendering byte for byte needs those first.

## 1. Decisions

R0. First, each pass in Elya carries its diagnostics whole: every label
(span and message) and the help, built where Rust's pass builds them, with
the same texts; `--dump` prints them all (a line per label and help), and a
test compares that with Rust's `--dump` extended the same way, pass by pass.
This is the bulk of the work, and it can be split by pass (a job per pass).

R1. A module `selfhost/render.elya` takes the diagnostics the passes in Elya
already carry (code, message, labels as byte spans with messages, helps,
severity) and the sources, and writes ariadne's bytes, colour escapes
included. It ports `write.rs`'s algorithm as written, not a cleaned-up
version: its quirks are the output.

R2. In stages: (a) inline labels, any number, on one or more lines of one
file, the header, the margin, underlines and arrows, helps (the last only, as
`render` keeps it), warnings; (b) labels in several files; (c) labels
spanning lines and skipped stretches. Each stage compares byte for byte with
`elya check` on every diagnostic of its layout in the set above; a layout
not yet ported falls back to the dump form, counted, never silently wrong.

R3. The driver prints rendered diagnostics instead of the dump form once
stage (a) agrees on all 6,669 + 47 + 23; `--dump` keeps the dump form.

R4. Width: ariadne counts characters, not bytes, for columns and the
underline; tabs widen to the next stop of 4 (`char_width`). Both are ported.

## 2. R0's plan (2026-12-06)

- Rust: `ast_dump::dump_diagnostics_full`, the dump line then one line per
  label after the first (`  label <start> <end> "<message>"`; the first's
  message on its own line too, `  message "<label message>"`) and one per help
  (`  help "<text>"`), behind a new flag (`elya check --dump-full`, likewise
  for `parse`, `resolve`, `exhaust`), so the dump form the switch and the
  existing tests compare is unchanged until every pass carries its labels.
- Elya: `Diag` gains the label messages and helps (`DLab(start, end,
  message)` chains, not lists: mono.rs's budget), each pass's `dump_full`
  prints them, and its `main` takes `--full`.
- A test per pass compares the two over that pass's existing inputs, with a
  list of codes not carried yet that only shrinks (a code leaves it when it
  agrees everywhere; the test fails if a listed code agrees, so the list
  stays honest).
- The trap: a label's text often shows types (`expected `String`, found
  `Int``), displayed as Rust's `display_ty` does at that moment (the current
  substitution, variables named in order of appearance). The checker in Elya
  shows types for its dump already (`show_ty`); the label needs the same at
  the error's point, not after.
- Order: the checker (51 constructions in `types.rs`, E0400 first: most of
  the 6,744), then the resolver and modules (54), the parser (12), the lexer
  (5), exhaustiveness (2).

## 3. R3's plan (2026-12-07)

- The resolver in Elya keeps each file's name beside its text (`RvFiles`,
  oldest first, in `Resolved`), named as Rust's CLI names it: the program's
  path as given, a standard module `elya/<name>.elya`, another module its
  directory joined with `<module>.elya` (`Path::join`: a backslash between
  them on Windows, none after a trailing `/`).
- The checker and exhaustiveness give the driver their parts in the
  `--dump-full` form (`check_parts_full`, `diagnostics_full`); the driver
  concatenates them in Rust's order (`front_end_with`) and the renderer
  renders the whole (`render.render_text`), each diagnostic in turn, or its
  dump line where ariadne would panic. `--dump` keeps the dump form.
- Constructor names are unique across a program: the renderer's `LNo`,
  `LAt`, `RL` and `Cx` clashed with the other passes' and are renamed.
- Tested natively, in the switch test: stage 2 against `elya check`'s
  rendering, byte for byte, on the four rejected programs (and `--dump` on
  each), an error in a module, a warning on a program that builds, and every
  program of the corpus the front end rejects.
- The review (2026-12-07): `run` holds a built program's warnings back and
  shows them after its output when it ends with 0, as Rust's `elya run` does
  (Rust shows none after `io.exit`; a native program's `io.exit(0)` cannot be
  told from an end with 0, so there the two differ). The program's directory
  is Rust's `parent`: trailing `/` and `/.` dropped, a drive's root keeping
  its `/`. Known differences, kept: the driver prints on standard output
  where Rust prints diagnostics on standard error (as before R3); two files
  of one name (a program in a directory `elya/` importing `map` and
  `elya/map`) render correctly here, where ariadne's cache, keyed by name,
  keeps the last text. Not tested: a diagnostic inside a standard module.
- Mutants, 17: killed 14; the survivors are a directory ending in `/` (only a
  program at the root) and the dump line where ariadne would panic, twice
  (no pass puts a label inside a character).
