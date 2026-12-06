# The diagnostic renderer in Elya

2026-12-06. Status: decided, not built. The last item left before Rust can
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
