# Notebooks (design)

Date: 2026-12-24. Status: done (phase 7, notebooks).

- **B1. The file is Markdown.** `elya` blocks are cells; an `output` block or `![output](…)` right after one is what it gave.
  Reading and writing a file changes nothing else in it but blank lines at a text's ends.
- **B2. A run is one program**: the imports, declarations and statements of cells 1 to k, each statement in its order, with a line before each
  cell's that says so. So nothing is kept between runs: a page always shows what it as it stands gives.
- **B3.** What a cell ends with goes to `shown.show`. When its type has no `Shown`, the compiler says so, and that cell is built
  again without it.
- **B4.** An error's line is the cell's and the line in it. The cells before are then run without the wrong one.
- **B5, `elya notebook`** builds a program of the library's once and keeps it beside the runtime, as `--jit` does its own. It serves the page
  (`std/notebook.html`, which fetches nothing from elsewhere) on this computer, at an address with a key in it, and starts the
  compiler and the programs beside it, so that they can be stopped.
- A run of a small page takes a second, most of it the compiler (`--quick`).

Later, perhaps: cells that are kept when nothing before them changed.
