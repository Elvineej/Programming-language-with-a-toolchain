# Elya and Python

## Python from Elya

`elya/python` starts the Python on this computer and keeps it beside the program:

```elya
import elya/python / {IO}
import elya/tensor

pub fn main() {
  python.session(fn(p: Python) {
    python.run(p, "import numpy as np")
    python.give(p, "a", tensor.matrix(2, 2, fn(i: Int, j: Int) { float.of_int(i * 2 + j) }))
    io.println(tensor.to_string(python.numbers(p, "np.linalg.inv(a)")))
  })
}
```

| | |
|---|---|
| `python.run(p, code)` | statements; what they print is printed |
| `python.give(p, name, tensor)` | a NumPy array of that name, or a list of lists without NumPy |
| `python.numbers(p, expression)` | an array, a list or a number, as a `Tensor` |
| `python.number`, `python.text`, `python.json` | a `Float`, what `str` gives, a `Json` |

Numbers go over as they are in memory: two million there and back take about 50 ms. An error in Python stops
the program and is printed. `ELYA_PYTHON` says which Python, when it is not the first one found (a virtual
environment's, say).

## Elya from Python

`elya.py`, in the library's folder (`lib/std` beside the compiler), makes an Elya file's functions callable:

```python
import sys; sys.path.insert(0, "/path/to/elya/lib/std")
import elya
shapes = elya.load("shapes.elya")
shapes.area(3.0)
```

- Every `pub fn` whose parameters and result are `Int`, `Float`, `String`, `Bool`, `Array(Float)`, `Array(Int)` or
  `Tensor` is there. Lists and NumPy arrays both do.
- The file is built the first time, and again when it changes; `elya.load(file, elya="path/to/elya")` says which compiler.
- What stops the Elya program, such as a division by zero, is an `elya.ElyaError` in Python, with its message. The next call
  works again.
- A call takes about 60 µs, so give Elya a whole array to work on rather than one number at a time.
