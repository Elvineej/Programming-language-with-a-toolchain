# `elya fmt`: programs in one regular form (design)

Date: 2026-12-24. Status: done. The maintainer: "Add package manager, a debugger, a formatter".

- **F1, lines are the writer's, the rest is the formatter's.** Which words stand on a line is left alone; the blanks between
  them, the indents, empty lines (one at most, none at the ends of a block) and the end of the file are made regular. So there
  is no width to argue about, and a program written with care hardly changes: of the library's own files, only indents that
  were wrong.
- **F2, it works on words and remarks**, `lex`'s tokens with what stands between them (`selfhost/format.elya`), so a program with an
  error in it can be formatted as long as its brackets match and each word is one.
- **F3, a program never changes.** The result is read again; if its words and remarks, or which of them begin a line, are not the
  same, the file is left as it was and that is said. (Elya's grammar minds only words, but a reader minds lines.)
- **F4, two blanks part two things on one line**: statements, and the cases of a `match`. One stands around what is between two values,
  none before `(` of a call.
- **F5, indents** are two for a block, four for a list that goes on after `f(a,`, and two more for a line that goes on with
  what the last began. What is after a list's end stands to the line the list began on.
- **F6, `-` reads standard input**, for editors: VS Code's Format Document and format on save.

`elya fmt [--check] [<file or folder>...]` takes every `.elya` under a folder but those in folders whose name begins with a dot.
`runtime/platform_hosted.c` has what that needs, `elya_list_dir`; it is not a builtin, since what a program may see of a folder is a
question of its own.

Checks: every program in the repository (2,197) formatted: 1,780 were in the form already, all others parse to the same tree, and a
second time changes nothing. `tests/cli/fmt.sh`.

Not here: breaking long lines, sorting imports.
