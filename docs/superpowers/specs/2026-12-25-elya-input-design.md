# `input` without an import, and errors for a first day

**Status:** done (2026-12-25), for v0.3.1. The first tester took minutes over the first program and
read E0103 aloud as "the block's last statement blah blah blah, another expression or `Unit`".

## Decisions

- **I1.** `input("Name?")` is `input.line("Name?")`, and `input.whole`, `input.number`, `input.yes`
  need no import either. The resolver adds `import elya/input / {IO}` to a file that writes
  `input` before a `(` or a `.` outside comments and strings (`asking`), unless the file imports
  something under that name or declares a function `input`. A local name `input` shadows it.
- **I2.** Nothing is granted by it that `io.println` does not already have: it is `IO` in the
  function's row, so a module that asks is refused (E0606) until its importer grants `IO`.
  `tests/cli/input_plain.sh` holds that.
- **I3.** No new builtin: the library's module does the work, on every platform it did before. The
  library's own files are not looked at, and import `elya/input` in full if they need it.
- **I4.** E0104: `x = e` as a statement is reported once, with the `let` to write, and read as that
  `let`, so what uses `x` is not reported too. VS Code has a quick fix for it.
- **I5.** `let` outside a function (E0100) is told where code goes. E0103 says "the function has to
  give a value, but ends without one".
