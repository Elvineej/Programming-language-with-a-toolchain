# Constants

A constant names a value worked out while the program compiles. This is
the compiler in Elya's (`elya` from a release, or `scripts/bootstrap.sh`).

```elya
const width = 640
const height = 480
const pixels = width * height
const tau = 2.0 *. 3.141592653589793
const label: String = if pixels > 100000 { "big" } else { "small" }

pub fn main() {
  io.println(int.to_string(pixels) <> " " <> label)
}
```

```
307200 big
```

Constants go at the top level of a file, in any order. A constant is made
of literals, other constants, operators and `if`; it cannot call a
function. An Int overflow or a division by zero in one is an error when
compiling. Each use of the name becomes the value; a parameter or `let` of
the same name hides it. A constant belongs to its file for now (no
`pub const`).
