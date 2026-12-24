# Types that must be used

An open file must be closed and a lock released. Declare such a value's
type with `must`, and the compiler refuses every program that could forget
it (spec `docs/superpowers/specs/2026-12-23-elya-must-types-design.md`):

```elya
must type File { File(String) }

fn open(name: String) -> File { File(name) }
fn close(f: File) / {IO} { match f { File(name) -> io.println("closed " <> name) } }

fn work(ready: Bool) / {IO} {
  let f = open("log")
  if ready { close(f) } else { io.println("not ready") }
}
```

```
[E0442] Error: `f` must be used on every path
```

A `must type` is used exactly once. It is `linear`, so at most once
([types](types.md)); and on every path it is given to a function, returned,
or taken apart with `match`. So is any value that holds one: a `List(File)`,
or a type with a `File` in it.

These do not count as using it, and are errors:

- a `let`, a parameter or a pattern's name that is never used;
- `_` in a pattern, and a statement whose value is dropped;
- giving a new one to a `borrow` parameter, which only reads it;
- giving it to a generic function that drops what it is given
  (E0443, with where it is dropped).

Taking a value apart with `match borrow f { .. }` only reads it: `f` must
still be used. An array cannot hold a `must type` (E0437).

## Effects

An effect's handler may never come back, and whatever was held then is
gone. So a value that must be used cannot be held across one (E0443):

```elya
fn save(f: File) / {IO, Fail} { check()  close(f) }   // check() may fail
```

Close it first, or handle the effect while it is held, so that there is a
way back:

```elya
fn save(f: File) / {IO} {
  let ok = handle { check()  True } with { fail(why) -> False  return(x) -> x }
  close(f)
}
```

`IO` always comes back, and `io.exit` ends the program, so what is held
then need not be used. A function made with `fn` may never be called:
give it the value as an argument rather than use one from outside.

A generic function such as `map(files, close)` is fine when `close`
performs no effect but `IO`.
