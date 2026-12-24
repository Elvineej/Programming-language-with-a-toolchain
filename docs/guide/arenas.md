# Arenas: memory freed all at once

Elya's collector frees what a program no longer uses, and the compiler uses an object again at once
where it can see that nothing else holds it (`add(3, upto(1000, Nil))` makes one list, not two).
A call that only gives a number back, such as `sum(add(3, upto(100000, Nil)), 0)`, has what it made
freed all at once where that pays. An arena is for the rest: a step that makes much and keeps little.

`elya/arena` runs a pure function with everything it allocates in an arena
of its own (spec `2026-12-19-elya-arenas`). When the function returns, its
result is copied out and the whole arena is given back at once: what the
function made and dropped never waits for the collector.

```elya
import elya/arena

type L { Nil, Cons(Int, L) }
fn build(n: Int, acc: L) -> L { if n == 0 { acc } else { build(n - 1, Cons(n, acc)) } }
fn sum(xs: L, acc: Int) -> Int { match xs { Nil -> acc  Cons(x, rest) -> sum(rest, acc + x) } }

pub fn main() / {IO} {
  // 1,000 lists of 2,000 made and dropped, none of them collected
  let total = steps(1000, 0)
  io.println(int.to_string(total))
}
fn steps(k: Int, t: Int) -> Int {
  if k == 0 { t } else { steps(k - 1, t + arena.run(fn() { sum(build(2000, Nil), 0) })) }
}
```

- **The function must be pure** (`/ {}`). It may handle effects inside
  itself, but nothing it made can be kept anywhere but in its result; an
  effectful function is a type error.
- **The result is copied out**, whatever it is: a list, a string, an array,
  a closure, a Float128. Shared parts stay shared in the copy. A number or a
  Bool is returned as it is.
- **Arenas nest**: an inner arena's result is copied into the outer arena,
  and from there out when the outer one ends.
- **The collector still runs** while an arena is open, if the heap runs
  out: it marks through the arena's values but frees none of them.

When it helps: a step of a simulation, a request, a parse whose
intermediate data are thrown away. A loop of 20,000 such steps on lists of
2,000 ran in about 300 ms with arenas and about 440 ms without.
