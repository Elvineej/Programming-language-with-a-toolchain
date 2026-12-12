# Elya

An effects-first, statically-typed, natively-compiled language (in progress).
Elya is a **Hindley–Milner type-checked** language with **row-polymorphic
algebraic effects**, running on a **CEK abstract machine**. Tail calls execute
in **bounded continuation depth** (a measured guarantee). An **affine resource**
discipline turns "don't use this twice" from a best-effort lint into a
type-checked guarantee. The current frontier is the **native back end**, grown
to meet the evaluator feature by feature under a differential test that runs
every program both ways and compares them.

The language is grown in reviewed vertical slices: brainstorm → spec → plan →
implement. Design specs and implementation plans live under
`docs/superpowers/specs/` and `docs/superpowers/plans/` — start with the
language design (`.../2026-08-05-elya-language-design.md`).

## Install (no Rust needed)

Each release ships the compiler written in Elya, built from the previous
release's compiler by `scripts/bootstrap.sh`. Elya compiles to native code
through clang, so install LLVM first (`winget install LLVM.LLVM` on Windows,
`apt install clang` on Debian/Ubuntu), then:

```sh
# Linux x86_64: installs to ~/.elya
curl -fsSL https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.sh | sh
```

```powershell
# Windows x86_64: installs to %LOCALAPPDATA%\elya and adds it to your PATH
irm https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.ps1 | iex
```

Both download the latest release, check its SHA-256 and unpack it;
`ELYA_VERSION=v0.1.0` picks a given release. Then `elya run hello.elya`.
Or download the archive from the Releases page and unzip it yourself.

## Build & run (from source, with Rust)

The repository is a Cargo workspace: `elya` (the front end, deliberately
LLVM-free), `elya-codegen` (Core → LLVM → native object; the only crate that
links `llvm_sys`), and `elya-cli` (the `elya` binary).

```sh
cargo build -p elya-cli                                 # the compiler; no LLVM in this graph
cargo run -p elya-cli -- run examples/01_hello.elya     # prints: Hello, Elya!
cargo run -p elya-cli -- check examples/02_arith.elya   # front-end only (parse + resolve + type-check)
cargo run -p elya-cli -- run prog.elya -- a "b c"       # the program's arguments follow `--`
```

A program writes lines on stdout with `io.println(text)` and on stderr with
`io.eprintln(text)`; it reads and writes files, reads standard input and its
command line:
`io.read_file(path)`, `io.file_exists(path)`, `io.write_file(path, text)`,
`io.read_stdin()`, `io.arg_count()` and `io.arg(i)` perform `IO`, and a failure
stops the run by name (`elya: cannot read `a.txt`: no such file or directory`),
the same words natively. A compiled binary takes its own arguments and input.
`io.run(command)` runs a program (the command's lines are the program and its
arguments) and answers its exit status; `io.exit(status)` ends the program
with a status of its own, 0 to 255; `io.os()` names the platform (`linux`,
`macos`, `windows`, `unix`) and `io.exe_path()` the running executable. A
dependency is written against `elya/files` (a `Files` effect) and granted that,
never `IO`; `elya/host`'s `files` gives it the host's files, and `elya/files`
has handlers in memory, read-only and under a directory.

Native compilation is opt-in behind `--features codegen`, so a default build
needs no LLVM at all. With it, `elya build` compiles a program to a real native
executable (LLVM object + `clang` link):

```sh
cargo run -p elya-cli --features codegen -- build prog.elya   # -> prog(.exe)
./prog                                                        # runs natively
```

Output defaults to the input stem plus the platform executable suffix; `-o <out>`
overrides it. As of Slice 5b-7 the backend covers arithmetic, control flow,
top-level functions, algebraic data types with `match`, closures, and text
(`Int`, `Bool`, `String` and `Unit`; `let`, `+ - *`, unary `-` and `!`, the six comparisons, strict
`&&`/`||`, `if`/`else`, calls to named functions of up to five parameters,
monomorphic ADTs constructed then matched to extract an `Int`, non-recursive
lambdas of up to four parameters that capture their enclosing locals, and string
literals written to stdout by `io.println`), so anything outside it is rejected by
name rather than mis-compiled — the tree-walking `elya run` remains the full
language. Strings are native too: `<>` concatenates, `==` and `!=` compare bytes,
string literals can be matched, and `int.to_string(n)` turns a number into text, so
a compiled program can print what it computes. `Int` arithmetic is checked (overflow
fails by name); `int.wrapping_add`/`wrapping_sub`/`wrapping_mul`, `int.and`/`or`/`xor`
and `int.shl`/`shr`/`ushr` are the explicit wrapping and bit operations, for hashes
and generators.
Tail calls are eliminated under a guarantee the LLVM verifier enforces, so
mutually recursive functions recur to any depth in a compiled binary just as
they do under `elya run` — and that holds through a closure call, which jumps
through a loaded code pointer rather than degrading to an ordinary call. ADT
values, closures and strings are heap-allocated (tag + fields; tag + code
pointer + captures; tag + length + bytes) and reclaimed by a
threshold-triggered mark-sweep collector backed by a shadow stack, so a
compiled binary that allocates unboundedly in a loop runs in bounded memory
rather than exhausting it; a closure is described to the collector by a
synthetic constructor descriptor row, so it is traced by exactly the code that
traces an ADT, and a string carries a row of its own that traces nothing — so
a `String` held in an ADT field or captured by a closure survives collection
by that same one mechanism. The evaluator refcounts instead, and reclaim
timing is unobservable in this acyclic subset — the collector reports its live
word level so the day that stops being true, the divergence is measured rather
than argued. A failed match traps with a defined error rather than undefined
behaviour. Every compiled program in the test corpus is additionally checked
against what the evaluator computes — both the value `main` returns and the
exact text `io.println` wrote, compared byte for byte — so the two never drift
apart silently.

Run `sh scripts/bench.sh` for the checksum-checked native/evaluator benchmark suite (five runs per program), or `sh scripts/bench.sh --runs 3` to change the sample count. It builds the release compiler with `codegen`, prints a Markdown table, and saves timings under `benches/results/`; `sh scripts/bench.sh --compare <old.json>` measures a new run and reports ratios, marking slowdowns above 10%. Evaluator samples exceeding 30 seconds are explicitly skipped. See [benches/README.md](benches/README.md) for workloads, timing methods and result details.

## Local CI

```sh
sh scripts/check.sh         # fmt + clippy + tests, both feature configurations, and the boards on QEMU (POSIX / Git Bash)
pwsh scripts/check.ps1      # fmt + clippy + tests, both feature configurations (PowerShell)
sh scripts/setup-hooks.sh   # install a pre-push hook that runs check.sh (optional)
```

## Status

Elya is a typed language on a CEK machine, built up through these slices:

- **Hindley–Milner inference** (Algorithm J): unification with occurs-check,
  let-polymorphism, and SCC-ordered generalization of top-level functions
  (`id : forall a. fn(a) -> a`), with zonked, letter-named type errors
  (`E0400`–`E0403`).
- **CEK abstract machine** — an iterative step loop with a persistent
  continuation; cross-checked to produce identical output to the retained
  tree-walker oracle on every program.
- **Guaranteed tail-call elimination** — 1,000,000-deep self- and
  mutual-tail-recursion run at a pinned constant continuation depth
  (`tests/tce.rs`), and it holds through pattern matches, closures, and
  effect handlers.
- **Algebraic effects & handlers** with **row-polymorphic** effect inference:
  ambient effect rows, `perform`/`handle`/`resume`, and one-shot continuation
  capture on the CEK machine. Effects are discharged statically — unhandled
  effects (`E0420`), purity violations (`E0421`), and row mismatches (`E0423`)
  are compile errors.
- **Parametric ADTs & pattern matching** with an **exhaustiveness** checker
  (`E0430`–`E0433`), including nested and literal patterns.
- **Generic (parametric) effects** and a parameter-passing **`State`** effect
  that runs in bounded continuation depth.
- **Effect resumption discipline** — an effect declared `multi` may resume its
  continuation more than once; a handler that resumes a one-shot effect
  multiply is rejected (`E0427`).
- **Affine resources** — a type declared `linear` makes its values usable at
  most once (`E0428`), and an affine value may not be captured into a
  multiply-resuming continuation (`E0429`) — the double-free that a tracing
  collector cannot catch.
- **Name rules for effects** — operation names are unique per module (`E0202`); a
  handler clause must name a declared operation of the effect it names, with the
  right arity (`E0203`), at most once per handler (`E0204`), and a handler covers
  every operation of its effect (`E0207`); a top-level function
  may not share an operation's name (`E0205`); an operation may only be called,
  never used as a value (`E0206`); and a local binding shadows an operation of the
  same name, lexically. A bare clause (`ask() -> …`) means its operation's effect.

### Native compiler

`elya build` compiles through a typed Core IR to native code with LLVM 18:

- integers, booleans and control flow; **integer arithmetic is exact or fails by
  name** (overflow and a zero divisor stop the program, the same words as the
  evaluator); functions with **guaranteed tail calls** (`tailcc` + `musttail`, run
  1,000,000 deep);
- ADTs and pattern matching, nested and literal patterns included (compiled to flat
  matches; a failed match traps); closures, including indirect
  tail calls; strings and `io.println`;
- Elya's **own precise garbage collector**: pages of one size class each, a mark
  bitmap per page, lazy sweeping and a bounded worklist; non-moving, with a shadow
  stack and compiler-generated descriptor tables; the whole runtime needs no C
  library (a board gives it bytes out and a way to stop);
- **one-shot effect handlers** (selective CPS): `handle`/`resume` anywhere in a
  clause, deep re-installation, O(1) handler lookup, one-shot enforced by a named
  trap, and a state-passing handler loop bounded at N = 1,000,000; effectful
  lambdas and closure calls, and handles nested in handlers or effectful code;
- **effect-polymorphic functions**: a function generic in its effect row is
  specialized per calling convention at the rows it is used with, and a pure
  closure used where an effectful one is expected gets an adapter;
- **multi-shot handlers** (`with multi`): each resume re-enters a copy of the
  captured frames, so backtracking and search handlers run natively;
- **bare metal**: `elya build prog.elya --target cortex-m3` (or `riscv32`; an
  `elya` built with `--features boards`) makes an ELF that runs on QEMU's
  `mps2-an385` or `virt` with no C library, a guard below its stack, and writes
  what the hosted build writes (`docs/boards.md`).

Every native program is checked against the reference evaluator, for both the
value and the exact bytes printed. CI runs the full gate on Windows too.

Not yet native (refused by name): code polymorphic in a type variable (`Ty::Var`).

### Async without function colouring

Suspension is an effect, so a scheduler is just a handler. In
[`examples/04_async.elya`](examples/04_async.elya) tasks call `yld()` and `fork(f)`;
the handler `task` turns a computation into a value that holds the rest of it (its
`resume`, stored in a constructor field), and `run` is a round-robin queue written in
plain Elya. The same `each` loops in ordinary code and, inside the tasks, over a body
that yields at every step: there is no async copy of it and no `await`. It runs in the
evaluator and natively, printing the same interleaving:

```
main: start
  ping
main
    pong
  ping
...
```

Function types can be written in `type` and `effect` declarations for this
(`Paused(fn() / {Log} -> Task)`); a declaration's rows are exactly what is written.
In a function's own annotations a row may end in a named row variable, written as
the checker prints one: `fn run(f: fn() / {e} -> Int) / {e} -> Int` says `run`'s
row is `f`'s, and `/ {Log | e}` adds `Log` to it. One name is one row across the
whole function, its signature and the annotations in its body; like a lowercase
type name it is flexible, so what the body performs beyond the named labels joins
the row.

A declaration takes a row the same way: a parameter it uses where a row goes is a
row parameter. So a scheduler is written once, for whatever else its tasks perform:

```elya
effect Async(e) { fn spawn(f: fn() / {Async | e} -> Int) -> Int }
type Task(e) { Paused(fn() / {e} -> Task(e)), Done }

fn sched(body: fn() / {Async(e) | e} -> Int) / {e} -> Int {
  handle { body() } with { Async.spawn(f) -> resume(sched(f)) }
}
```

Inside its own declaration `Async` is `Async(e)`; elsewhere its argument is written
as a row, `Async({Log})`, or a row variable, `Task(e)`, or left to inference in a
function's annotations. A task can spawn tasks: its type is finite, because `e` is
the other effects, not the task.

The standard module `elya/async` is that scheduler, written once in Elya. A scope
joins every task it started and says how it ended:

```elya
import elya/async

fn fib(n: Int) -> Int {
  if n < 2 { n } else {
    let a = async_spawn(fn() { fib(n - 1) })
    let b = async_spawn(fn() { fib(n - 2) })
    async_await(a) + async_await(b)
  }
}

pub fn main() -> Int {
  match async.scope(fn() { fib(10) }) { AsyncFinished(v) -> v  AsyncDeadlocked(ids) -> 0 - 1 }
}
```

Tasks can also `async_yield()` and `async_sleep(ms)`. `async.scope` keeps time on a
clock of its own, so a run is the same every time; `async.schedule` takes a clock as
two functions, and `elya/async_host`'s `async_host.timed` is the machine's. A task id
names a task of the scope that spawned it. Tasks that await each
other end their scope as `AsyncDeadlocked(ids)`, not in a hang. A dependency that
spawns tasks performs `Async`, so its importer grants it: `import lib/dep / {Async}`.

### Exact replay, and tests without mocks

A program touches the outside world only through effects, so whoever handles them decides
what the world says. In [`examples/05_replay.elya`](examples/05_replay.elya) a dice game
asks a `World` effect for rolls and clock readings. `record` sits between the program and
any world and logs every answer; `replay` feeds a log back with no world at all and stops
by name -- `Diverged(WantRoll(8), ..)` -- the first time the program asks for something the
recording does not hold; `fixed` is a test double. All four are ordinary handlers, the
game is written once, and it runs the same in the evaluator and natively:

```
test: 5 quick sixes score 60
recorded a live run
replay: same score
replay of the changed game: diverged at an 8-sided roll
```

The host's own answers (`time.now_ms`, `time.sleep_ms`, and the files, input and
arguments a program reads) are recorded from outside the program: `elya run --record t.trace prog.elya` writes them, `elya run --replay t.trace
prog.elya` reproduces the run from them, and a compiled binary does the same under
`ELYA_RECORD=t.trace ./prog` and `ELYA_REPLAY=t.trace ./prog`. The trace is the same
text either way, so a run recorded natively replays in the evaluator and the reverse.

### Affine resources

A type declared `linear` makes its values **affine** — usable at most once:

```elya
linear type File { File }

fn read(f) { match f { File -> "contents" } }

pub fn main() {
  let f = File
  let _ = read(f)
  io.println(read(f))   // error: E0428 — affine value `f` used more than once
}
```

The guarantee holds across the whole program (`tests/affine.rs`): a value of a
`linear` type, or one holding it (`Box(File)`), is used at most once on every
run.

- **Within a function** (`E0428`), counting each arm of an `if` or `match`
  apart, a closure as often as it is called, and an operation clause as often
  as it may run (once per perform).
- **Through generic and higher-order functions** (`E0437`): a function that
  uses its argument twice says so in its type, and the call that hands it a
  `linear` value is refused, however many calls deep, and whether the function
  is called, passed, returned or stored.
- **Across multi-shot continuations** (`E0429`, or `E0437` through a generic
  function): a value used after a perform of a `multi` effect, direct or in a
  callee, would be used again by each resume — the double-free that a tracing
  GC cannot catch.

What is refused although sound, by choice: a closure capturing an affine value
can only be called by name (not passed on or aliased); a `multi` effect handled
one-shot still counts as multi-shot; an operation clause counts as running many
times. See the design spec `2026-11-06-elya-affine-across-functions`.

## License

Elya is **source-available, not open source**. It is licensed under the
[PolyForm Strict License 1.0.0](LICENSE.md): you may **read it and use it** for any
**noncommercial** purpose (personal projects, study, research, teaching, charities and
public institutions). You may **not** modify it, make new works based on it, or distribute
it, whether original or modified, and commercial use is not permitted, without the author's
written permission. To ask, get in touch via [GitHub](https://github.com/Elvineej).

Copyright (c) 2026 Elvin Elakkattu.
