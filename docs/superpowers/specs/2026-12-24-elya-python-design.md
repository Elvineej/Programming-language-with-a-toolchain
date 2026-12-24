# Python (design)

Date: 2026-12-24. Status: done (phase 7, Python interoperability).

- **P1. Beside, not inside.** Linking libpython would tie a program to one version of it and make its lock and its memory
  ours. A Python of its own, spoken to on this computer with a key, costs 60 µs a call and works with any version and any
  virtual environment. Arrays go as they are.
- **P2, `elya/python`**: `run`, `give`, `numbers`, `text`, `json`. An error there stops the program with Python's message.
- **P3, `std/elya.py`**: the types of a file's `pub fn`s are read from its text, and a small program is written that
  answers by name (`python.offer`), built once for each text of the file and what it imports. What stops the program is an exception,
  and the next call starts it again.
