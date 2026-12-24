# Arrays larger than memory

`elya/disk` keeps an array in a file. The file can be far larger than the memory of the computer:
the system brings in the parts you use and puts them back.

```elya
import elya/disk / {IO}

fn roots(at: Int, xs: Array(Float)) -> Array(Float) {
  array.build(array.length(xs), fn(i) { float.sqrt(array.get(xs, i) +. float.of_int(at + i)) })
}
fn total(borrow xs: Array(Float), i: Int, t: Float) -> Float {
  if i == array.length(xs) { t } else { total(xs, i + 1, t +. array.get(xs, i)) }
}

pub fn main() / {IO} {
  let d = disk.create("big.f64", 375000000)          // 3 GB, every element 0
  disk.change(d, roots)
  io.println(float.to_string(disk.fold(d, 0.0, fn(t: Float, xs: Array(Float)) { total(xs, 0, t) })))
  disk.close(d)
}
```

With 256 MB of memory allowed, this takes about 8 seconds.

| | |
|---|---|
| `disk.create(path, n)` | a new file of `n` elements, each 0 (a file that is there is replaced) |
| `disk.open(path)` | the file as it is |
| `disk.close(d)` | what you wrote is in the file; you must do this once (E0442 otherwise) |
| `disk.length(d)`, `disk.get(d, i)`, `disk.set(d, i, x)` | one element at a time |
| `disk.load(d, at, n)` | `n` elements from `at` on, as an array |
| `disk.store(d, at, xs)` | an array put there; it gives the array back |
| `disk.change(d, f)` | a part at a time: `f(at, xs)` gives what goes back, as long as `xs` |
| `disk.fold(d, start, f)` | a value taken through the parts in order: `f(value, xs)` |

- An element is an `Int`, a `Float` (8 bytes each) or a `Float32` (4). When nothing else says which,
  write it: `let d: Disk(Float32) = disk.open("a.f32")`.
- The file is the elements and nothing else, so other programs can read it: in Python,
  `numpy.fromfile("big.f64")`, or `numpy.memmap` for one that is too large.
- `change` and `fold` give parts of a million elements. Inside one, `array.build` uses
  [every core](parallel.md), and `gpu.build` the graphics card.
- Going through a file in order is quick. Jumping about in one that does not fit in memory waits for
  the disk each time.
- An index the file does not have stops the program, as an array's does.
- There are no files on a board or in a browser, so `elya/disk` is not for those.
