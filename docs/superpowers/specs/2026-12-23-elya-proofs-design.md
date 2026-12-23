# Proofs: conditions about data, and functions that finish

Builds on 2026-12-24-elya-refinement. Status: built.

- P1. `where a, b gives c, d`: what follows `gives` is promised, as a
  condition naming `result` is. `ends` and `ends(count)` are also written
  there. Both words are names elsewhere.
- P2. A declared type's unknown value has a tag and fields, themselves
  unknowns (`.tag(v)`, `.Cons.1(v)`); a match arm knows the tag. `==` in a
  condition is that two values are the same; run, it is that only for types
  with nothing in them that a Float or a type to come could be.
- P3. A call in a condition is also what its body gives, for functions *sure
  to finish*: performing nothing, without needs, calling only such ones, and
  each call of itself on a part of one parameter, always the same one, or on
  it less a constant under a test against a number. Without this
  `fn f(x) { f(x) + 1 }` would prove anything.
- P4. A body that first matches on a value of unknown tag is *held*. At a
  question that does not follow, the held calls are looked at again with what
  is now known to be the same (congruence), then one undecided test or tag is
  taken each way, up to 8 deep and 60,000 steps in all.
- P5. The function looked at uses its own promise only of calls it makes
  (induction on the run). A promise about a call only mentioned is used when
  that function finishes and does not rest on the one looked at.
- P6. `ends`: a part of what was given, or a count shown to be at least 0 and
  less at each call that comes back, through others too. No calls of function
  values, handlers or effect operations.
- P7. A call of a `Unit` function that performs nothing, stops nothing and is
  sure to finish, with arguments that do nothing, is dropped after checking.

Numbers in conditions are the whole numbers: a sum that would stop the program
has the value it would have had. Checked by a fuzzer that makes definitions
and claims at random and tries every accepted claim on small values; one case
left out on purpose is found at once.

Not yet: seeing into functions that count with `ends(count)`; leaving out
index checks that are proved; proofs over arrays' items.
