# Calling C

An Elya program can call functions written in C: the system's math library,
a library you link, or a C file of your own. This is the compiler in Elya's
(`elya` from a release, or `scripts/bootstrap.sh`); Rust's compiler, which
is being retired, does not have it.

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
keeps its own. Other types (arrays, data) are refused when the program is
built, for now. Mind C's own integer types: `int` and `long` are not 64 bits on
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
