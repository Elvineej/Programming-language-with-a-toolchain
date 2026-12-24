# Ownership, found by the compiler (design)

Date: 2026-12-24. Status: done (phase 6, ownership inference).

Elya's values do not change, so `add(k, xs)` makes a new list and leaves the
old one to the collector, even where `xs` was made for it alone. Now the new
list is made in the old one's objects there.

- **O1, owned.** A value of a declared type is owned when no object of its own
  type in it, itself and through fields of that same type, is held by anything
  else. Its other fields say nothing: a list's elements may be shared.
- **O2, found** (`selfhost/own.elya`, on Core, after the results that never
  reach the heap). A constructor whose parts of its own type are owned is
  owned. A name read where it is used again later is not, from then on, nor is
  one a closure takes. What a function returns is taken to be owned until a
  round over the program shows otherwise, then again with that known.
- **O3, looked at.** A parameter that a function only takes apart or compares,
  no part of its own type kept, leaves the caller's value owned. A `match` on
  a value used again after is the same.
- **O4, copies.** `f` called with owned arguments is a copy, `f$o01`, that
  knows it. A copy stays only when its loop uses objects again, or it calls
  one whose loop does, and only of functions of 70 terms or fewer; the pass
  leaves functions of more than 300 as they are.
- **O5, using it again.** Taken apart where nothing uses it later, an owned
  value's object is free for the next constructor of the same name and type in
  that arm: `$own.C(object, ..)`, the runtime's `elya_own`. The object is used
  if it is young. An old one would have to be scanned again, and a second
  thread may be reading it (spec 2026-12-24-elya-concurrent-marking): then a
  new one is made. The same constructor, so the collector sees the same fields.
- **O6, not where a value can be used twice behind its back.** A function that
  performs or handles an effect is left as it is: a `multi` effect may resume
  it twice. `--quick` builds go without the pass.

Measured: 300,000 insertions in a tree, 590 ms before and 290 now, 2,162
collections and 470; sorting a list by insertion 175 and 155; short lists made
and dropped, no difference (a new object costs what the test does). The
compiler checks itself about 5% sooner. Its own code grows by 8%.

Checked by a fuzzer of functions that share parts in every way it knows,
against the compiler before this, with a collection at every, every seventh
and no allocation; with O3's rule off it finds the difference.
