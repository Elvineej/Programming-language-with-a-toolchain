# Calling C

An Elya program can call functions written in C: the system's math library,
a library you link, or a C file of your own. This is the compiler in Elya's
(`elya` from a release, or `scripts/bootstrap.sh`).

## 1. Declaring a C function

`extern fn` declares a function that C provides. It has no body: its
parameters and result say what C takes and gives.

```elya
extern fn sqrt(x: Float) -> Float
extern fn hypot(x: Float, y: Float) -> Float

pub fn main() {
  io.println(float.to_string(sqrt(2.0)))
  io.println(float.to_string(hypot(3.0, 4.0)))
}
```

```
1.4142135623730951
5.0
```

The math library is linked for every program, so `sqrt`, `sin`, `exp` and
the rest are there to declare.

## 2. The types

An `Int` is C's `int64_t`, a `Float` its `double` and a `String` a
`const char *`. A result may also be left out, for a C function that
returns nothing (`void`):

```elya
extern fn bump(n: Int)
extern fn strlen(s: String) -> Int
extern fn getenv(name: String) -> String
```

A string goes to C as a copy, freed when the call returns; a string C
returns is copied into a new Elya string (a null pointer is `""`), and C
keeps its own. An `Array(Int)` or `Array(Float)` goes as a pointer to its
first element (section 6), and so is an `Array(Float32)`; a
[vector](vectors.md) as a pointer to its elements. Other types (data, closures, other arrays) are
refused when the program is built, for now. Mind C's own integer types: `int` and `long` are not 64 bits on
every system, so declare `llabs` (a `long long`), not `labs`.

## 3. A name of its own

When the C name would clash with one of yours, or reads badly, give the C
name as a string and the Elya name after `fn`:

```elya
extern "llabs" fn magnitude(x: Int) -> Int
```

## 4. Effects

C can do anything, so calling an extern function performs `IO`: a function
declared pure (`/ {}`) cannot call one. Otherwise an extern function is a
function like any other: it can be `pub` and imported, and passed as a
value.

```elya
extern fn sqrt(x: Float) -> Float
fn twice(f: fn(Float) -> Float, x: Float) -> Float { f(f(x)) }

pub fn main() { io.println(float.to_string(twice(sqrt, 16.0))) }
```

```
2.0
```

## 5. Your own C

Compile your C file, then give the object (or a library) to `build` or
`run` with `--link`:

```c
#include <stdint.h>
int64_t add3(int64_t a, int64_t b, int64_t c) { return a + b + c; }
```

```elya
extern fn add3(a: Int, b: Int, c: Int) -> Int
pub fn main() { io.println(int.to_string(add3(1, 2, 3))) }
```

```sh
clang -c mine.c -o mine.o
elya run use.elya --link mine.o
```

```
6
```

`--link` may be given more than once, and takes anything the linker does:
`-lfoo`, `-L/some/dir`, `foo.o`.

## 6. Arrays

An `Array(Float)` is C's `double *`, an `Array(Int)` its `int64_t *` and an
`Array(Float32)` its `float *`,
pointing at the array's own elements: nothing is copied, however long the
array. Give C the length too; it is not passed for you.

A `borrow` array is lent: C may read it, and the caller keeps it. An array
result means C writes into the first array it is given, which must be owned
(no `borrow`), and returns nothing (`void`); that array, written, is the
result:

```c
#include <stdint.h>
double sum(const double *xs, int64_t n) { double s = 0; for (int64_t i = 0; i < n; i++) s += xs[i]; return s; }
void scale(double *xs, int64_t n, double k) { for (int64_t i = 0; i < n; i++) xs[i] *= k; }
```

```elya
extern fn sum(borrow xs: Array(Float), n: Int) -> Float
extern fn scale(xs: Array(Float), n: Int, k: Float) -> Array(Float)

pub fn main() {
  let xs: Array(Float) = array.new()
  let xs = array.push(array.push(array.push(xs, 1.5), 2.0), 4.0)
  io.println(float.to_string(sum(xs, array.length(xs))))
  let xs = scale(xs, array.length(xs), 2.0)
  io.println(float.to_string(sum(xs, array.length(xs))))
}
```

```
7.5
15.0
```

C must not keep the pointer after it returns: the array may be freed then. It
must not write past the length, nor into a `borrow` array.

## 7. Arrays C keeps

Some libraries keep the array: a sound card's buffer, a request still
running. Pin it first (`elya/pinned`). An extern function takes a
`Pinned(Float)` as it takes an `Array(Float)`, and the pointer stays good
until `unpin`:

```elya
import elya/pinned / {IO}

extern fn start(borrow xs: Pinned(Float), n: Int)
extern fn wait()

fn record(xs: Array(Float), n: Int) / {IO} -> Array(Float) {
  let p = pinned.pin(xs)
  start(p, n)
  wait()
  pinned.unpin(p)
}
```

Between the two C may read and write the array and Elya cannot, and a
program that could forget to `unpin` is refused (E0442,
[must types](must_types.md)). Make sure C has finished before `unpin`: the
compiler cannot see that.

