# Incremental builds (design)

Date: 2026-12-23. Status: done (incremental compilation). After the
measurements of spec 2026-12-23-elya-quick-build Q2 to Q4.

`elya build prog.elya --incremental` (and `run`), for the host.

- **N1, parts.** The IR is split into modules (`selfhost/parts.elya`, over the
  text the back end writes): one of the entry and the tables, and a power of two
  of the functions, each by its name's hash, a megabyte or so each. A part
  declares what it uses of the others.
- **N2, kept.** Each is compiled to `<out>.part-<hash>.o`, the hash that of its
  text, the flags and the platform; one already there is taken as it is.
  `<out>.parts` lists those in use; the rest are removed. The link is always
  done: `<out>` may be another build's.
- **N3, so that an edit moves nothing else.** Only here, so that a plain build's
  IR is as before: the tags after the constructors' start from bounds rounded
  up; a string constant is named by its text; temporaries are counted from
  the function's first.
- **N4, not kept.** The front end and the back end run in full: 6 s for the
  compiler. A new type or a new instance of one renumbers the constructors
  after it, and recompiles most parts; a new closure or handler, those after it.

## Results

The compiler itself (23 files, 23 MB of IR, 33 parts), optimised:

| | s | parts |
|---|---|---|
| plain | 40 | |
| first | 30 | 33 |
| nothing changed | 6.7 | 0 |
| a message changed | 6.8 | 1 |
| a new function | 7.9 | 2 |
| one more `let` in a function inlined in two others | 9.6 | 3 |
| a new closure | 9.9 | 4 |
| a new type | 29.7 | 33 |

The compiler built so is as fast as one built whole, and writes the same code.

## Checks

CLI `incremental`; golden programs built both ways (see the commit).
