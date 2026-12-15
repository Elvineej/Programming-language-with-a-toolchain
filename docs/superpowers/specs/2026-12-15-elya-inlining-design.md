# Elya: inlining and known constructors (escape analysis, first slice)

Date: 2026-12-15. Roadmap: the long roadmap's group 1, "escape analysis"
(values that do not outlive their function are not put on the heap).

## Why this slice first

The compiler in Elya hands LLVM `-O2` IR, and LLVM already inlines small
functions. What LLVM cannot do is remove an allocation: building a
constructor is a call into the runtime's collector, so a pair returned by a
helper and taken apart at once is still allocated, written, read and left
for the collector. The commonest non-escaping value in Elya is exactly that:
a constructor built only to be matched, because the language has no tuples
and several results come back in one constructor.

So the first slice removes those allocations at the Core level, before the
CPS passes, where the constructor and its `match` can meet:

- **I1 inlining.** A call to a small top-level function is replaced by its
  body. Candidates: not `main`, not calling themselves, at most 8 Core nodes,
  and no lambda, `handle`, `resume`, `perform` or internal (`$`) builtin.
  One level deep: an inlined body is not inlined into again. Not when the
  callee's name is a local at the call (a local shadows the function), nor
  when the body reads a name the call's scope rebinds (it would be
  captured).
- **I2 known constructors.** A `match` whose subject is a constructor built
  in place takes the first arm it matches and binds the fields; the
  constructor is never built. Lets around the subject move out first when
  the arms do not read their names (that is how I1's result meets I2). Only
  when every arm up to the chosen one is a wildcard, a variable, or a
  constructor pattern of variables and wildcards, and some arm names the
  constructor; anything else (a literal or nested pattern) is left alone.
- **I3** an `if` on a literal `True` or `False` takes its branch (a
  constant's `if debug { … }`).

## Meaning is kept

- Arguments are evaluated once, in order, before the body, even when the
  parameter is unused: each is bound to a temporary `inl$i` (a name source
  cannot write), then each parameter to its temporary. A literal, or a
  variable that is not one of the names bound after it, needs no temporary.
- Fields the same: a constructor's fields are bound to temporaries in
  order, then the pattern's variables to them.
- The inlined body only reads its parameters and top-level names, so its
  own lets cannot capture the caller's names.
- Runs after specialisation (`mono`, `rows`, `any`), so every function is
  monomorphic and the effect plumbing is already explicit; the CPS passes
  run on the result as on any program a person could have written.

## Results

- A loop that calls `fn step(a, b) -> P { P(b, …) }` and matches the result,
  100 million times: 0.79 s → 0.33 s.
- The compiler's own IR: 28.9 MB → 30.4 MB (+5%); its build time is
  unchanged (LLVM already inlined its calls; few of its constructors meet
  their `match` within one level).
- The fixed point holds; the golden programs agree; a golden program,
  `tests/golden/inline_known_ctor.elya`, holds the edge cases (an unused
  argument with effects, a caller's local named like a callee's function,
  swapped names in a pattern, a nested pattern left alone).

## Later slices

- Inlining across more levels, guided by size.
- Returning several values without a constructor (a function whose every
  return is one constructor, called where it is matched: the values passed
  on, not allocated), which also catches the recursive helpers I1 skips.
- Stack allocation of a constructor that is read but not stored or
  returned.
