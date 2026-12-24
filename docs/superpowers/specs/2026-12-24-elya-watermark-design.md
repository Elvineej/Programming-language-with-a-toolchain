# The author's name, unseen (design)

Date: 2026-12-24. Status: done. The maintainer, of invisible characters: "can u add it with my name".

- **W1**: "Elvin Elakkattu" in characters without width: U+200C for 1, U+200B for 0, eight to a letter, between two U+2060.
- **W2, in every program** that Elya builds, behind the line that can be seen (`elya_watermark`, `runtime/runtime.c`), and never printed. Not on a board, which
  has no room to spare; the visible line is there.
- **W3, in every source file** of the compiler, the library and the runtime, at the end of the last remark with a line of its own, away from the copyright line at the top.
  `node scripts/watermark.js add` puts it into new files, `check` (in CI) says which have none, `find <file>` reads it back.
- **W4, not in examples, the guide or a user's own source**: they are copied into other programs, where characters that nobody sees would only confuse.

It says where something came from. It keeps nobody from taking it out.
