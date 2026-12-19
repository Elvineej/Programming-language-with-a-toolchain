# io.read_line (design)

Date: 2026-12-19. Status: done. The maintainer: "Elya doesn't have stdin,
fix that". It had `io.read_stdin()`, the whole input at once; it had no way
to read a line, answer it, and read the next, so no interactive program.

- `io.read_line() -> String`, performing `IO`: the bytes of standard input
  through the next newline, the newline kept (as Python's `readline`), `""`
  at the end. So a blank line (`"\n"`) and the end differ, and a last line
  without a newline is still a line.
- A line ending `\r\n` (a Windows console's Enter) ends `\n`, so a
  program reads the same line on every platform.
- Before reading, what the program has written is flushed, so a prompt
  shows before the program waits.
- Not UTF-8: the program stops by name, as `io.read_stdin` does.
- Recorded and replayed like `io.read_stdin` (`io.read_line()` in the trace).
- `io.read_line` and `io.read_stdin` share the input: after some lines,
  `io.read_stdin()` gives the rest.
- Boards: `elya_platform_stdin_read`; the QEMU boards have no input (`""`);
  the ESP8266 reads UART0 RX, waiting for a byte, a terminal's Enter (CR)
  read as a newline, each byte echoed.

Checks: tests/cli/read_line.sh (lines, a blank line, a last line without a
newline, the rest by read_stdin, no input, a recorded run replayed);
tests/golden/elya-only/read_line_end.elya.
