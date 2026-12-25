# Elya

An effects-first, statically-typed, natively-compiled language (in progress).
Elya is **Hindley–Milner type-checked**, with **row-polymorphic algebraic
effects**, an **affine resource** discipline, **type classes**, guaranteed
**tail calls**, and native code through LLVM: for Linux, Windows and macOS,
for microcontrollers (Cortex-M3, RISC-V) and for WebAssembly.

Elya is **self-hosting**: its compiler is written in Elya
([`selfhost/`](selfhost/)) and builds itself. Each release is built by the
previous release's compiler; nothing else is needed.

The language is grown in reviewed vertical slices: brainstorm → spec → plan →
implement. Design specs and implementation plans live under
`docs/superpowers/specs/` and `docs/superpowers/plans/`; the
[guide](docs/guide/README.md) explains the language and its libraries: numbers of
every kind, matrices and tensors, learning from data, drawing, windows, shaders and
physics, notebooks (Jupyter too), Python, and work on many computers. This picture is an Elya
program's, drawn with its own library ([drawing](docs/guide/drawing.md)):

![Five shapes on a floor](docs/guide/drawing.png)

## Install

New here? [Try Elya](docs/try-elya.md) goes from nothing to your own program.

In VS Code, install the extension ([below](#in-vs-code)), open a `.elya` file and press **Install**. Or in a terminal:

```sh
# Linux x86_64: installs to ~/.elya
curl -fsSL https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.sh | sh
```

```powershell
# Windows x86_64: installs to %LOCALAPPDATA%\elya and adds it to your PATH
irm https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.ps1 | iex
```

Both download the latest release, check its SHA-256 and unpack it;
`ELYA_VERSION=v0.1.0` picks a given release. Or download the archive from the
Releases page and unzip it yourself.

Nothing else is needed: where there is no working clang, the script brings a C compiler of its own
([zig](https://ziglang.org), about 100 MB, once), kept in Elya's folder.

### In VS Code

![Suggestions, types and errors in VS Code](docs/guide/editor.png)

Download [elya-vscode.vsix](https://github.com/Elvineej/Programming-language-with-a-toolchain/releases/latest/download/elya-vscode.vsix)
and install it from Extensions → … → Install from VSIX. It installs Elya when it is not there, shows errors
as you type, suggests what could come next and imports it, tells the type of what you point at, goes to where a name
is made (Ctrl+click), and runs programs with ▷ or F5 ([more](editors/vscode/README.md)).

## Use

```sh
elya run examples/01_hello.elya          # build and run: prints Hello, Elya!
elya run prog.elya -- a "b c"            # the program's arguments follow `--`
elya check prog.elya                     # parse, resolve and type-check only
elya build prog.elya                     # -> prog(.exe), a native executable
elya run prog.elya --quick               # compile faster, not optimised
elya run prog.elya --jit                 # start soonest: compile each function when called
elya build prog.elya --incremental       # a large program: recompile only what changed
elya debug prog.elya                     # a line at a time, with its values (docs/guide/debugging.md)
elya add ann/shapes                      # a package from GitHub, and what it may do (docs/guide/packages.md)
elya fmt                                 # every program here, spaces and indents made regular
elya build prog.elya --target wasm32     # -> prog.wasm (docs/guide/webassembly.md)
elya notebook notes.md                   # text and code that runs, in the browser (docs/guide/notebooks.md)
elya build prog.elya --target cortex-m3  # -> an ELF for the board (docs/boards.md)
elya run --record trace prog.elya        # record its effects; --replay trace replays them
elya help
```

A program writes lines on stdout with `io.println(text)` and on stderr with
`io.eprintln(text)`; it reads and writes files, reads standard input and its
command line:
`io.read_file(path)`, `io.file_exists(path)`, `io.write_file(path, text)`,
`io.read_stdin()`, `io.arg_count()` and `io.arg(i)` perform `IO`, and a failure
stops the run by name (`elya: cannot read `a.txt`: no such file or directory`).
`io.read_line()` reads one line of input at a time, as Python's `input`
does but with its newline kept, and answers `""` at the end of the input, so
a program can prompt and answer interactively. `input("Name?")` does both and
gives the line without its end; `input.whole("Age?")` gives an `Int`, and asks
again until there is one.
`io.run(command)` runs a program (the command's lines are the program and its
arguments) and answers its exit status; `io.exit(status)` ends the program
with a status of its own, 0 to 255; `io.os()` names the platform (`linux`,
`macos`, `windows`, `unix`) and `io.exe_path()` the running executable. A
dependency is written against `elya/files` (a `Files` effect) and granted that,
never `IO`; `elya/host`'s `files` gives it the host's files, and `elya/files`
has handlers in memory, read-only and under a directory. C functions are
called through `extern fn` ([guide](docs/guide/c.md)).

## Build from source

The repository is Elya: the compiler ([`selfhost/`](selfhost/)), its runtime
in C ([`runtime/`](runtime/), with the boards' files in `runtime/boards/`)
and the standard library ([`std/`](std/)). Building it needs an `elya` to
start from (a release, installed as above):

```sh
sh scripts/bootstrap.sh ~/.elya out   # three stages, then checks the fixed point
out/elya/bin/elya run examples/01_hello.elya
```

The seed builds the compiler (stage 1), which builds it again (stage 2), and
once more (stage 3); stages 2 and 3 must write the same code byte for byte.
Stage 2 is laid out as a release in `out/elya`. On Windows, run it from Git
Bash; the seed is `%LOCALAPPDATA%\elya`.

## Checks

Every check runs with an `elya` alone; CI (`.github/workflows/release.yml`)
runs them all on Linux and Windows on every push.

```sh
sh scripts/golden.sh out/elya/bin/elya   # every golden program: status, output, diagnostics
sh scripts/cli.sh out/elya/bin/elya      # the command line
sh scripts/boards.sh out/elya/bin/elya   # the boards on QEMU (Linux)
sh scripts/wasm.sh out/elya/bin/elya     # WebAssembly under node
sh scripts/scale.sh out/elya/bin/elya    # the compiler's cost in proportion to the program
node scripts/web.mjs out/elya/bin/elya   # WebAssembly in Chromium (Playwright)
```

A golden program is `tests/golden/<name>.elya` with `<name>.expect` beside
it; a new language test is a new pair (`sh scripts/golden.sh --write <elya>`
records a new program's expectation).

## Status

How Elya was built up, slice by slice (the early slices ran on a CEK
evaluator written in Rust, retired with the Rust compiler in December 2026;
the file names below are of that time):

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
