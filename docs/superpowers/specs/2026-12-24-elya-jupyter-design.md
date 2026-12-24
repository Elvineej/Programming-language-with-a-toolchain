# Elya in Jupyter (design)

Date: 2026-12-24. Status: done (phase 7). After `-notebook`.

- **Y1, the kernel is a small Python program** (`std/elya_kernel.py`, on ipykernel's base class), as every Jupyter has
  Python. It speaks Jupyter's language; Elya does the rest. `elya notebook --jupyter` has it put itself there with
  the path of this compiler.
- **Y2, a cell is run by `elya notebook <file> --run`** on a page of the cells before it and itself, so the rules of a
  notebook are the same in both. What is shown is what the last cell gave, as it comes, and its pictures.
- **Y3, which cells are before it**: those that ran well, in the order they first ran. A cell with the same id
  takes its old place; one that declares a name of an earlier cell replaces that cell.
- **Y4, stopping** ends the program and the compiler, all that was started (their own process group).
- **Y5, names** for Tab and Shift+Tab are read from the library's files.
- **Y6, `--to`** turns a page into an `.ipynb` of format 4.5 or back, pictures too. Only Elya's part of the work, no Python.

Checks: Jupyter's client over fifteen cells (order, run again, replaced, wrong in both ways, a picture, slow, stopped);
nbformat's check of the file; nbclient runs it; there and back gives the same page and pictures.

Not here: input typed in a cell, widgets, Elya's own colours in JupyterLab (it uses Rust's).
