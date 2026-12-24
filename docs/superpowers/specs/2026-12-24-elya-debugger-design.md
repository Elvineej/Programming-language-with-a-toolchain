# `elya debug`: a debugger (design)

Date: 2026-12-24. Status: done. The maintainer: "Add package manager, a debugger, a formatter".

- **D1, no other debugger.** gdb and lldb would have to be installed and would show the machine's words, not Elya's values. So the
  program carries its own: `elya debug` builds it with a question before each statement, "stop here?".
- **D2, the questions are put into Core** (`selfhost/debug.elya`), after monomorphization, where every type is known: before a `let`'s
  value, a branch, a clause and a block's last expression, one a line at most, in the program's own files. A `let _ =` in front keeps
  tail calls what they are.
- **D3, a value shows itself.** For each type that can be seen a function is made that gives its text piece by piece, and stops when the
  runtime has enough (2,000 bytes), so a list of a million costs no more than one of a hundred. Each stop has the nearest 40 names.
- **D4, a value that was used up is not shown**: arrays, buffers and types that hold them, unless what follows still uses them.
- **D5, who called whom is read from the stack** (`runtime/debug.c`): the question is always asked from the same height by one call, and from
  lower by those it makes. Nothing is said when a function ends, so there is nothing to undo in a tail call. A
  function that goes on after `resume` stands elsewhere; its old entry goes.
- **D6, nothing is moved**: `--quick`, without inlining, kernels, ownership or flattening. The runtime has `debug.c` only then.
- **D7, two to talk to**: a person (`n`, `s`, `o`, `c`, `b`, `p`, `w`, `l`), or with `ELYA_DEBUG=<port>` an editor, over a connection to this computer
  only, a line a message. `editors/vscode/debugger.js` puts that into the Debug Adapter Protocol. The program runs in a terminal, so it
  can still ask for things.
- **D8, a failure is a stop**, at the last line begun, with its message.

Checks: every program of `tests/golden` that builds gives the same output while it is debugged, running freely and in 3,000 single steps with
every value shown; `tests/cli/debug.sh`; `debugger.test.js`, the adapter with a real program; by hand in VS Code 1.151 on Linux.

Not here: values of callers, changing a value, conditions on breakpoints, expressions other than a name.
