# Tries kept, and JSON (design)

Date: 2026-12-24. Status: done (phase 7, experiment tracking).

- **R1.** `effect Runs { note(String, Int, Float) }`; `keep`, `printed` and `noted` handle it. A file has one JSON object a line.
- **R2, `page`** is one HTML text with its own styles and SVG, no script and nothing fetched; every name and text in it is escaped.
- **J1, `elya/json`**: a value type, `read` that says what is wrong and at which byte, one line written. An infinite number or none is `null`.
  Compared with Python's on 5,924 texts, right and broken.
- **`string.of_code(n)`**, a builtin: the character with that number, for `\u` in a text.
