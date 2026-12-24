# The network and programs beside this one (design)

Date: 2026-12-24. Status: done (phase 7, distributed computing's floor).

- **N1, `runtime/net.c`**: TCP with a wait on everything, bytes, lines and `Float`s as they are, programs started and left to run,
  a secret from the system. Windows' functions are looked up when first used, so no program links ws2_32 for nothing.
  Boards and pages have none of it.
- **N2.** Every wait writes out what was printed first: the other side may be waiting for it.
- **N3, `elya/net`**: a `Link` is a number that may be shared, not linear: a closed one refuses. `tell`/`hear` put a length before
  a text.
- **N4, the web server** is for a tool's page: one at a time, 100 MB at most, and `serve` answers only when the address asked
  for is this computer's own name, so no other site's page can reach it by a name of its own.
- **N5, `ELYA_LINES`** set: a line is written out as it is printed, though not to a terminal.
