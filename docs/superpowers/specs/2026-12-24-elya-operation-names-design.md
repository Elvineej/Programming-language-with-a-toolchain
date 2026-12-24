# A module's function named as an operation it cannot see (design)

Date: 2026-12-24. Status: done. Changes R2 of the module rules (E0205).

An operation's name was taken in the whole program, so `elya/bytes` (`write_file`) and `elya/files` (whose effect
has a `write_file`) could not be used together, nor `elya/mesh` and `elya/chance` (`draw`). Now:

- **E0205 in a module only for an operation that it can see**: one declared there, or in a file it imports. There a bare call
  would be unclear. In the program's own file nothing changes.
- Elsewhere the module's own function is meant, which is what the merge did already: it gives a module's
  functions the module's name.

`tests/cli/library.sh` imports every module of the library, so a type or a constructor named
twice (they are one space for the whole program) is found when it is made. A new module is added there.

Checking all of them at once took 13 s, and now 3: three lists that were looked through for every use or every group
(what a point holds, the uses in a group, the markers of classes) are now sorted once, looked at to where the last group ended, or
kept apart.
