# The golden programs: the tests' oracle without Rust

2026-12-08. Status: O1 built 2026-12-08: 570 programs (220 run, 350
rejected), each agreeing with the evaluator, the Rust back end (all but
the two `NOT_NATIVE`) and stage 2. It follows spec
`2026-11-28-elya-retiring-rust-design.md` T1 (6) and T2. The maintainer
decided on 2026-12-06 that `elya run` is build and execute, so the
evaluator's one remaining role is to be the tests' oracle. Design choices
are Claude's (rule 2).

## 0. Measured first

Measured on `main` at 64d7af6:
- The gate runs 901 test functions in `tests/` and `crates/*/tests/`, plus
  190 unit tests inside the crates.
- 10 test files (188 functions, all in `crates/codegen/tests/native_*.rs`)
  use the evaluator as the oracle: the native program must print what the
  evaluator prints.
- Another 25 files (135 functions) run programs through the evaluator alone
  and assert its output.
- The 16 `selfhost_*` files compare each pass in Elya with its Rust twin.

The corpus (`tests/support/selfhost_parse.rs`) holds every program found
in the tests' string literals and `.elya` files: 872 programs.
- 454 are rejected by the front end.
- 164 have no `main` (modules, or programs only checked).
- 254 run. In the evaluator, 219 end normally, 32 fail at run time and 3
  end with `io.exit`.

The 250 programs that run and come from the tests' Rust sources or files
were built with the Rust back end and run. On 248 of them, stdout and the
exit status agree with `elya run --value`. That includes every run-time
failure (stdout so far, status 1) and every `io.exit`. The other 2 do not
build natively: `tests/any_handler.rs` byte 18276 has too many type
instances, and `tests/levels_agree.rs` byte 10553 has a type variable only
in an effect row.

So the evaluator and the native back end already agree wherever both run.
What keeps Rust in the loop is that the expected answer is computed live,
by Rust, on every run.

## 1. Decisions

**O1. The answers become files.** `tests/golden/` holds a snapshot of the
corpus's programs that come from the tests' Rust sources. These are the
programs that would disappear with Rust; the `.elya` files in `examples/`,
`selfhost/` and `src/std/` stay where they are.
- Each program is `tests/golden/<file>-<byte>.elya`, named after where it
  was found, for example `adt-1234.elya` for `tests/adt.rs` at byte 1234.
- Beside it, `<file>-<byte>.expect` holds what the driver in Elya's
  `elya run` gives:
  - a header line: `status <n> stdout <bytes> diagnostics <bytes>`;
  - then the program's stdout, with `main`'s value line as native programs
    print it;
  - then its rendered diagnostics.
- A rejected program has status 1, an empty stdout and its errors. A
  program that runs has its status, its stdout and any warnings.
- Lengths rather than separators, so any bytes can appear in the output,
  and the file can be read with `head -c` as easily as from Rust.
- Stderr is not recorded. A run-time failure's message differs between
  the evaluator and the runtime, and the status already says it failed.

**O2. While Rust lives, Rust checks the files.**
- `tests/golden.rs` checks every expectation against the evaluator: its
  stdout and value line, its status, and Rust's rendering of the
  diagnostics.
- `crates/codegen/tests/` checks them against the Rust back end's
  programs.
- The switch test checks them against stage 2: the compiler in Elya,
  built by itself, running `build` and `run`.
- The two programs the Rust back end cannot build are listed and checked
  against the evaluator only. That list only shrinks.
- `ELYA_WRITE_GOLDEN=1` writes the expectations of new programs. Changing
  an existing expectation is rule 8's: a maintainer's decision, called out
  in the commit.

**O3. A new program goes in as a file.** From O1 on, a test of the
language's behaviour adds a golden program rather than an assertion in
Rust, so the set only grows. The Rust tests whose programs are in the set
may then be dropped one file at a time, each a slice of its own, with the
same programs still checked.

**O4. Later, the runner without Rust.** `scripts/golden.sh <elya>` runs
every golden program through a given compiler and compares. With the
compiler in Elya as `<elya>`, it is the test suite that survives Rust. It
is built after O1, once the files exist.

## 2. O1's plan and predictions

- The snapshot: the corpus's programs from `.rs` sources whose front end
  says something or that have a `main`. That is the 454 rejected programs,
  less those from `.elya` files, plus the runnable ones from `.rs`
  sources. The count will be measured when the files are written.
- `tests/golden.rs` adds one test function, which runs in both of the
  gate's passes. The codegen check and the switch check go into existing
  functions. The gate is predicted to rise from 1,771 by 2.
- Negative controls:
  - change one byte of an expectation's stdout, of its status and of its
    diagnostics, and each check must fail;
  - drop a program from the list of unbuildable ones, and the codegen
    check must fail;
  - make the writer write the evaluator's stderr into stdout, and
    `golden.rs` must fail.
- The review (2026-12-08):
  - A program the front end accepts that reaches the host is left out
    (`host_bound`): files, `io.run` and `io.os`. Its outcome depends on the
    working directory, on files other programs left behind, and on the
    platform. The Rust templates' `@D@` stood for a temporary directory
    and was never substituted.
  - Those programs stay tested where they are (tests/files_and_arguments.rs,
    tests/programs/), so the gap is stated rather than hidden.
  - The evaluator is given no input and no arguments, as the native
    runners are.
  - The corpus reads only `tests/`, so the programs inside
    `crates/codegen/tests/native_*.rs` are not in the set yet. They go in as
    O3 moves those tests over.
  - `.gitattributes` keeps `tests/golden/` byte for byte.
  - `io.exit(0)` with warnings: the driver prints them, the expectation does
    not. No program does this today; if one does, the switch check will
    flag it.
- O4 built 2026-12-08: `scripts/golden.sh <elya> [arguments for run]` runs
  every golden program through the given compiler's `run`, from a scratch
  copy, with no input. It compares the output with the bytes after the
  `.expect`'s header and the status with the header's.
  - `tests/golden/NOT_NATIVE` is the list of programs the back ends cannot
    build yet; the script and the Rust checks read the same file.
  - On Unix the switch test runs the script with stage 2, so the check that
    needs no Rust is the one that runs. Windows keeps the loop in Rust,
    since its runner may have no `sh`.
  - Negative controls: a wrong status and a wrong byte of diagnostics are
    each reported, and the runner fails.
- O3's first slice (2026-12-08): the snapshot also takes the programs in
  `crates/codegen/tests/*.rs`, each string literal that parses into
  declarations with a `main`, once by text; a literal that is a
  `format!`'s template is not a program (its placeholders are Rust's) and is
  left out, in either source. The set grows to 1,017 programs.
  - Two more programs are left out as not deterministic: an elapsed time
    printed, and a recursion without end (where it stops is the machine's).
  - Two more are `NOT_NATIVE`; the Rust back end refuses them too.
  - Each runner now has a limit: 60 seconds a program in the script, which
    runs 4 at once.
- What it found: the back end in Elya got 8 of the new programs wrong where
  Rust's does not. `tests/golden/NOT_SELFHOSTED` lists those still wrong.
  Each must still differ under stage 2, so the list only shrinks.
  - Fixed: mono.elya's alias rule. `let f2 = f` is eta-expanded, so it is
    cloned per use, when its function type has an open row anywhere: its
    own row, its labels' arguments, its parameters, or its result, including
    inside a constructor's arguments there. This is Rust's `has_open_row`.
    It now applies to an alias of a top-level function too, which Rust
    wraps at the binding (rule 2), the same eta-expansion. Not covered
    yet: an alias of an operation, or of data holding effectful functions,
    which only a function type is eta-expanded for (Rust renames both). Before, only the
    function's own row counted and only locals, so `let mk2 = mk`, with `mk`
    returning an effect-polymorphic function, ran its effectful callback as
    pure. Six programs spun for ever, and two aliases of the top-level
    `twice` did too.
  - Listed: an `if` joining a pure function with an effectful one (an
    upcast at a join; the back end in Elya gives 4 for 304), and
    polymorphic recursion (`Nest(List(a))`, refused as too many type
    instances).
  - Mutants of the fix, 5: killed 3. These include the constructor case,
    caught by the hand-written golden program `alias_returning_data.elya`.
    Two are equivalent today: labels have no arguments yet (F4b), and a
    parameter whose row is open can only leave the function through its
    result, which the result's check covers.
- The review (2026-12-08):
  - 26 `format!` templates were left out of the snapshot.
  - The runner keeps the shell's word on a killed program out of its report,
    and counts only its workers' own lines. Every program must answer, or
    the run fails. It uses `gtimeout` where there is no `timeout`, and warns
    when there is neither.
  - On Windows the Rust loop stops a program after 60 seconds too.
  - Each listed name must be a golden program the front end accepts, and
    no name is in both lists.
- `NOT_SELFHOSTED` shrinks (2026-12-09): the upcast at an `if`'s join is
  fixed in rows.elya.
  - The adapter left every binder of a declared field holding a function
    untyped. Core in Elya drops a row parameter's row from a declaration's
    fields, so for a parametric type the field's convention is not known.
  - A ground type cannot write a row variable: a declaration's row names
    only the variables it declares (`E0432`). So a ground type's fields are
    exact as declared, and their binders are now tracked, as Rust's
    `pat_binder_types` tracks them. `let k = if c { g } else { effectful }`,
    with `g` a pure function from a constructor's field, is coerced; it gave
    4 for 304.
  - A parametric type's function fields stay untyped.
  - Mutants, 2, both killed:
    - typing a parametric type's fields breaks `examples/08_timers.elya` and
      `std_async-3320` (status 139);
    - the old rule brings back 4 for 304.
  - Examples' output is unchanged, and the runner agrees on 1,012.
  - The review: a function reached through a type argument
    (`Opt(fn(Int) -> Int)`, `Some(g)`) stays untracked, which is
    conservative, and it already gives 304. The golden program
    `upcast_of_a_generic_field.elya` keeps it so.
- `NOT_SELFHOSTED` is empty (2026-12-09): polymorphic recursion builds.
  - emit.elya made a generic type's instances through each instance's
    constructors' fields. So `Nest(a)`, holding a `Nest(List(a))`, never
    ended, and the module was refused as having too many type instances.
  - Instances now follow use alone: the ground types' fields, and every
    expression's and parameter's type. After mono, every value's type is
    some expression's, so the constructors of every value that exists have
    an instance. Rust's instances are lazy too.
  - The review found two places where a value's type appears on no
    expression. Rust demands an instance for each, and so now does the
    back end in Elya:
    - a value `any.decode` builds. A decode target takes its whole closure
      through fields, as do the ground types' fields, since a ground decode
      target reaches its parts through them. This is Rust's
      `demand_closure`, D5. Before, `op.decode` failed with "a type with no
      instance".
    - a nested pattern, `NCons(_, NCons(xs, _))`. Each pattern is walked
      against the type it matches, as Rust's `pat` demands. Before, the
      branch's IR was invalid (`ret ptr` of an i64).
  - Three golden programs keep these:
    - `instance_of_a_decoded_field.elya`
    - `instance_of_a_decoded_ground_field.elya`
    - `instance_of_a_nested_pattern.elya`
  - Each of the three parts, taken out, fails its program. The examples'
    output is unchanged, and the runner agrees on all 1,016.
- O3's second slice (2026-12-09): the programs the tests build at run time.
  - With the `golden-capture` feature, off in every other build, the front
    end writes each program it reads to `ELYA_GOLDEN_CAPTURE`, named by its
    text's hash. The tests outside the self-hosting ones ran with it on and
    gave 1,695 programs.
  - Each was screened outside: run twice by the evaluator, within 10
    seconds and the same both times. 4 were dropped for running too long.
  - The snapshot (`ELYA_GOLDEN_CAPTURED`) takes the rest: under 20 KB, new
    by text, not needing a module its test supplied (E0600), with the same
    rules as before. The set grows to 1,817 programs: 1,189 run and 628 are
    rejected.
  - The clock is the host's now (`host_bound`): every program reading
    `time.now_ms` is left out. Two of them printed an elapsed time that
    differed between runners, and the evaluator's clock is not the native
    runtime's.
  - Four programs the back end in Elya took minutes to build were left out
    at first (`TOO_SLOW`). Each is a block of hundreds of `let`s, and its IR
    grew with their square: 23 MB for 600 lines. The next item fixes that,
    and they are back in.
  - The Rust back end refuses 4 more (`NOT_NATIVE`, now 8).
  - The back end in Elya refuses 23 by name, all the stage's known limits
    (`NOT_SELFHOSTED`):
    - a frame of more than 60 saved values;
    - a constructor of more than 62 fields;
    - a closure of more than 61 captures;
    - `main` of a type it does not print yet;
    - a string with a character `plain` does not accept;
    - the builtin `$generic`.
  - On everything else the runner agrees: 1,786 programs, in 11 minutes.
- Long blocks in the back end in Elya (2026-12-10).
  - The cause: before each allocation, emit.elya rooted every value bound
    so far, shadowed or dead ones too, so a block's IR grew with the square
    of its `let`s.
  - A `let` in a tail's place (a function's body, a handler clause's body,
    a CPS tail) now keeps only what the rest still uses (`live_env`: the
    newest binding of each name its body reads, and the emitter's own
    `$`-names, which no expression names). While its value is computed,
    what the body will read stays rooted as pending (`env_vals(after)`).
  - A `let` in an operand's place (a call's argument, `<>`'s left side, an
    `if`'s condition, a `match`'s subject) is not narrowed: the values
    around it are rooted only by its env. The first version narrowed it
    too, and the review found the hole; five golden programs keep it shut,
    `rooted_after_a_let_in_{arg,concat,cond,scrut,a_clause}.elya`, each
    collecting about 30,000 times mid-expression.
  - A 100-`let` block's IR: 680 KB before, 55 KB now; the four long blocks
    build in 1 to 2 seconds and join the set (1,826).
  - Mutants 7: 5 killed (operand lets narrowed, CPS and clause lets with
    no pending, own names dropped, the CPS site's env narrowed to nothing);
    the clause one was killed only once `rooted_after_a_let_in_a_clause`
    was written for it.
  - The runner agrees on 1,795; NOT_SELFHOSTED is still the 23 limits.
- Wide rows in the back end in Elya (2026-12-10).
  - Three of NOT_SELFHOSTED's six limits had one cause: a descriptor row's
    pointer mask was one Int, so a constructor of more than 62 fields, a
    closure of more than 61 captures and a frame of more than 60 saved
    values (a handler's, 58) were refused.
  - A row of more than 64 words now carries, in its mask's place, where its
    mask words begin, after the table's rows; the float masks `elya_eq`
    reads likewise. This is Rust's `push_row`, read by gc.c's
    `gc_field_is_heap` and runtime.c's `elya_eq`. Masks are built a bit at
    a time (`MB`); bit 63, the sign bit, is added as the least Int.
  - The 14 programs off NOT_SELFHOSTED (9 left: `plain`, `main`'s types,
    `$generic`). Four golden programs keep it, each collecting about 30,000
    times while the value lives: a constructor of 70 words (strings past
    the 64th, and a negative zero only equal through its wide float mask),
    a closure of 70 captures, a frame of 70 saved values, and a pointer at
    bit 63.
  - tests/selfhost_backend.rs's three refusals (#97, #98, the wider
    constructor and closure) are compared now, with 70 of each (a rule-8
    change: the expected refusals were the test's).
  - Mutants 6, all killed; the bit-63 one only once
    `wide_constructor_pointer_at_bit_63` was written for it.

- The last limits (2026-12-10).
  - `main` of a generic type (`pub fn main() { None }`): the Elya
    monomorphizer left a generic `main` out, as it leaves every generic
    function nothing calls, so the stage saw no `main`. It now builds `main`
    at its own type with every variable at `Unit` and registers that
    instance first, so `main`'s own calls at that type are to itself
    (`mono.rs`'s `run`, spec 2026-10-30-elya-main-values D3). 5 programs.
  - `$generic`: a `let` whose type keeps a variable was marked whatever its
    value. The checker generalizes only a value (`is_value`), so a `let` of
    another expression (`let r = id(fn(y) { y })`) has one type, and a
    variable left in it is at `Unit` in the value and every use alike. Only
    a variable or a constructor is still marked. 1 program.
  - `plain`: the back end needs a literal's bytes, not Rust's `{:?}` of it,
    so Core's lowering refuses a literal `pretty` cannot write only for
    `pretty` (`lower`); the back end lowers with `lower_built`. 3 programs.
  - NOT_SELFHOSTED is empty: the back end in Elya agrees with Rust's on
    every golden program but the eight NOT_NATIVE ones Rust's cannot build.
    Two golden programs keep the first two fixes: a `main` of a generic
    type that calls itself, and `let`s of non-values left at the default.

- Every program under stage 2 (2026-12-11). NOT_NATIVE was the Rust back
  end's list, but the runner and the switch test left its eight out for
  stage 2 as well. Measured: stage 2 builds two of them and agrees with
  their `.expect` (`levels_agree-10553`, `captured-23a1de2f70488aef`); it
  refuses the other six by name, as Rust's back end does ("too many type
  instances" twice, after about 150 seconds each, so the runner's limit
  ends them first; "a calling convention that disagrees with the callee"
  three times; "upcast through a non-regular data type" once). So each
  list is now its back end's own: stage 2 runs every program, NOT_SELFHOSTED
  holds the six, and a program both back ends refuse is in both lists (the
  rule that kept them apart is gone). Those six are limits both back ends
  share, the next to lift in the one that stays.
