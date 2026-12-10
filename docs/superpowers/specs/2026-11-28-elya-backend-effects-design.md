# Effects and handlers in the back end in Elya

2026-11-28. Status: decided, not built. Step (5) of spec
`2026-11-28-elya-retiring-rust-design.md` T1, the largest. Design choices are
Claude's (rule 2).

## 0. Measured first

The back end in Elya (`selfhost/emit.elya`) refuses by name every `handle`,
`resume`, operation and effectful call ("a handler", "an effectful call").
The Rust back end implements them with *selective CPS* (slices 5b-8 to 5b-10
and their sequels): about 7,700 lines over `cps.rs` (the partition: which
functions and calls need their continuation), `anf.rs` (naming what a
continuation saves), `cps_emit.rs` (frames, handler frames, perform, resume),
`specialize.rs` (effect-polymorphic functions cloned per effect) and `any.rs`
(`with any`). The runtime half (`runtime.c`: continuation objects, handler
frames, `elya_current_handler`, one-shot and multi-shot resumption, the frame
copy) is shared by both back ends already: the back end in Elya writes calls to
it, as it writes calls to the collector.

## 1. Decisions

**E0. The same convention, word for word.** The back end in Elya emits the
Rust back end's runtime protocol (frame layouts `[tag][code][next][saved..]`,
handler frames `[tag][code][next][table][parent][saved..]`, every effectful
function, frame code and handler code answering `i64`), so the runtime is
unchanged and a program's behaviour can be compared with the Rust-built one's,
as stages B1-B8 were. No design is invented here that the Rust back end does
not already have; where the Rust code is shaped by inkwell rather than by the
convention, the Elya port is free to differ.

**E1. The partition** (`cps.rs`'s `needs_cps`, `contains_effect`, the sites):
a function is CPS when its region performs or makes an effectful call; a row
whose only label is `IO`, or that is open, is direct (D16). Ported first,
LLVM-free, and checked by dumping both partitions for every corpus program
(a new `elya cps --dump`, the house's usual oracle).

**E2. One-shot handlers, direct `handle`s**: frames, the handler frame and
its return clause, `perform` through `elya_current_handler`, `resume` once,
tail and non-tail. The corpus's handler programs that need only this compare
natively, under the collector's stress as before.

**E3. CPS `handle`s (a handler that leaks an effect), effectful lambdas and
effectful `match`** (slices 5b-9a, 5b-9b, 5b-10).

**E4. Multi-shot** (`with multi`, the frame copy on resume).

**E5. Effect-polymorphic functions** (`specialize.rs`'s clones per effect,
and its guard), then **`with any`** (`any.rs`).

**E6. B8 again**: the self-hosted sources keep compiling to the same IR (none
of them uses a handler), and the whole corpus is compared with no refusal
left but those Rust's back end makes itself.

Each stage: red tests first (corpus programs it should now compare, focused
programs at its edges), negative controls, an independent review, the gate at
its predicted count, Windows green, then `main`.

## 2. Not decided here

Whether the Elya port keeps `anf.rs` as a separate pass or names saved values
while emitting (the Rust split exists for inkwell's sake); decided in E2's
plan, measured on the corpus's largest handler programs.

## 3. E1 and E2 as built (2026-11-28)

**E1 is checked by behaviour, with E2** (no `elya cps --dump`): the two
partitions' names and passes differ (Rust keys sites by node address, after
`anf`/`specialize`), so a dump would compare conventions of naming, not the
partition. A partition that disagreed with Rust's shows as a program that
does not build, or behaves differently, or is refused where Rust builds it.

**Naming what a continuation saves: a small pre-pass, not `anf.rs`.** In a
function with a region of its own (a site, or a handle), an operand that holds
a site, and every operand evaluated before it, is bound by a `let` first
(`$o<i>`; a condition `$c`, a scrutinee `$s`); evaluation order is kept. A
site is then always the value of a `let` or in tail position, and the frame
of `let x = V in rest` saves the free names of `rest` and resumes into it
(`@elya$k.N`). A `let` whose value is an `if` or `match` holding sites needs
no join point: the frame is made before the value, and each branch ends at it
(a site's continuation, or a value returned to it).

**E2's fragment**, refused by name past it: a multi-shot handler, `with any`,
a handle that leaks an effect (its body performs one it does not handle for
every operation the module performs, or a clause or the return clause
performs one), an effectful lambda, an effectful call of a closure, an
effectful function as a value, a calling convention that disagrees with the
callee (Rust's own refusal), a resume inside a lambda, an operation of more
than two parameters (a clause's code takes the continuation and the frame
too, and win64's tail calls stop at five), a frame whose pointer mask needs a
second word (a site frame of more than 60 saved values, a handler frame of
more than 58; built since 2026-12-10, as Rust's wide rows), and `main`
performing an effect.

Evidence: 24 new focused programs (17 compared, 7 refusals pinned at the
stage's edges) and three former refusals now compared, the corpus again, and two programs on a one-MiB stack (a
million tail resumes; a million effectful calls deep).

## 4. E3 as built (2026-11-28)

**Leaking handles by marking.** Before naming operands, a pass marks each
handle that leaks an effect (its body performs one it does not handle for
every operation the module performs, or a clause or the return clause performs
one) as `$cps(handle)`, and each `resume` its clauses own as `$resume(v)`:
names no source can write, so Core in Elya needs no new constructor. Both are
sites. A CPS handle's frame takes the region's continuation as its next, and
its body is jumped to; its clauses and return clause are CPS regions
continuing at the frame's next (read on entry, as Rust's `enter_outside`); a
CPS resume stores its own continuation as the frame's next before jumping, so
the resumed computation's end comes back to it.

**Effectful lambdas by their type** (Rust's `closure.rs`): a lambda whose type
has a label but `IO` takes its continuation after its parameters, so the
largest function is five parameters (three after a record, a closure, a
continuation), Rust's `MAX_PARAMS`. A call of such a closure is a site (`code(clo,
args.., k)`); an effectful function as a value is a closure over a wrapper
that passes the continuation on.

**Refused past E3:** multi-shot handlers (E4); `with any` and
effect-polymorphic functions (E5: the calling convention a function's
reference disagrees with); a resume of a leaking handle in another handle's
body. Evidence: seven new focused programs, the two E2 refusals that leaked
now compared, nineteen more corpus programs compared, the guide's programs
and `examples/05_replay.elya`; the E2 control X9 observable and killed here.

### The review's two defects (2026-11-28), both refused

A review of E3 against Rust's `cps.rs` found two programs the stage built
wrong, without an error; both are now refused by name and kept as focused
programs 106 and 107 (`REFUSED`):

- A resume in an inner handle's return clause belongs to the enclosing
  clause (the return clause is outside its handle's own clauses), but
  `mark` marked it as no clause's, so a leaking handle's resume there was
  emitted direct and the outer handler's return clause ran twice. It is
  now marked with the enclosing clause's ownership, and a CPS resume in a
  handle's return clause is refused as one in its body is (Rust makes the
  inner handle leak through its `region_effects` fixpoint instead).
- A lambda whose row is open is coded direct (D16); bound by a `let` and
  used at an effectful type, it was called with the CPS convention and
  never reached its continuation. A `let` of such a lambda whose name (or a
  `let` of the name) is used at an effectful type is refused: effect
  polymorphism is E5's.

### The continuation's name (2026-12-05)

The back end named a region's continuation `$k` in its scope, but core names
a `let`-bound callee `$k` too (`f(..)(..)` lowers to `let $k = f(..) in
$k(..)`), so in a resumption's frame the callee's binding shadowed the
continuation and a CPS closure call passed the closure as its own
continuation. Linux happened to survive corpus c626; Windows crashed on it.
The continuation is now `$kont` (Rust's `cps_emit` name), and focused program
108 segfaulted on Linux before the rename.

## 5. E4 as built: multi-shot (2026-12-05)

Measured first: the back end in Elya refused every handle over an effect
declared `multi` ("a multi-shot handler"), `with multi` or not, because core
in Elya carried only the declaration's bit. Core's handle now carries both of
Rust's bits as one `Int` (1: an operation declared `multi`, which the dump
prints as ` multi`; 2: the handler's own `with multi`), so its dump is
unchanged. A plain `with` over a `multi` effect is one-shot, as in Rust (the
trap on a second resume).

After the pre-pass, `multi_marks` wraps the argument of every resume whose
owning handle is `with multi` in `$m` (ownership as in `mark`: a handle's
clauses are inside it, its body and return clause are not; lambdas inherit).
Such a resume re-enters a copy: `elya_cont_copy(cont, handler_base,
cont_tag)`, with the live values and the argument rooted across it (Rust's
`take_continuation`), and the original is never marked; the rest of the
resume is E2's and E3's (the copy's handler frame takes the CPS resume's
`next` and the current handler as its parent). Nothing else changes: every
handle's body already ends at the shared end frame (E2), so no site frame
points at a handler frame and the copy shares them.

Corpus: every multi-shot program in the stage compares (the queens, 4 and 92
solutions, among them); `run(fn() {..})` with `multi` (c282) stays refused,
effect polymorphism being E5's. Focused programs 109-113; controls Y1-Y4 in
`crates/codegen/tests/selfhost_backend.rs` (Y4 unobservable, argued there).

## 6. E5's plan (2026-12-05, not built)

Measured after E4, refusals across the corpus by reason (the back end in
Elya, every program): 307 programs that do not resolve alone (multi-file,
outside this harness), 203 `main` of a type outside the stage (mostly no
`main` at all; 24 return a `String`, an `Array` or a `Buffer`), 18 `main`
performing an effect, 17 `$generic` (a `with any` clause's operation), 15
a calling convention that disagrees with the callee (effect polymorphism),
6 each `op.show`, `op.perform`, `op.decode`, 9 the time builtins.

A porting brief of the Rust passes (ChatGPT's, to be checked against the
code before use; chat "Write E5 Porting Brief", 2026-12-05) splits E5:

- **E5a, convention specialization** (`specialize.rs`, run after
  `mono::run` and before `any::run`): a function or let-bound lambda whose
  type has an open row tail is cloned per instantiation that adds a user
  effect (`<name>.spec.<n>`, cached by the substitution, a work queue,
  recursion reusing its own clone, local clones bound *before* the
  original binding); the substitution reaches every type in the clone; then
  `adapt_upcasts` wraps a value whose convention differs from its use's
  (`$adapt.val.N`, `$coerce.<type>.<n>` through data). Refusals to keep:
  "too many convention specializations" (256), "upcast through a data
  constructor", "upcast in a parameter position", "upcast through a
  non-regular data type"; the prepass guard's "effect-polymorphic function
  used at a user effect", "calling convention disagrees with the callee",
  "direct function used where an effectful one is expected". The E3
  refusal of a direct lambda used at an effectful type goes once adapters
  exist. Focused tests: `native_codegen.rs`'s CONVENTIONS rows.
- **E5b, `with any`** (`any.rs`, then `reflect.rs` and the runtime's
  `elya_any_show/decode/check/fail`): the handled row from the clause
  binder's `$Op(t, fn() / H -> t)` type; a plain clause per operation of
  every user label in H (never `IO`), operation values as one-constructor
  types `$Op.<effect>.<op>.<n>`, helpers at the rigid answer cloned
  `<fn>.any.<n>` (per operation when they see the operation, per answer
  otherwise), `op.name/show/perform/encode/decode` and `==` lowered, the
  evaluator's runtime words kept. The reflection table it needs is also
  what a `main` returning a `String`, an `Array` or a type's value needs
  (`main_shows_value`), so it is built first, as its own step.

Order: the reflection table and non-`Int` mains; E5a; E5b; then E6.

### E5 step 1 as built: main's value (2026-12-05)

A `main` whose value is not an `Int`, a `Unit`, a `Bool` or a `Float` now
prints it as Rust's back end does (spec 2026-10-30-elya-main-values D1): a
reflection table for its type (Rust's `reflect.rs` layout: base kinds, a
type's constructors with their tags, source names and field nodes, `[6]` for
a type never built) and, after the run, `elya_trace_finish` and
`elya_any_show` with "main's value is " / ", which is not data" for a
function, a buffer or an array. Built in two passes (offsets in Rust's
order, then the words); a type with a variable is refused ("`with any` at a
type without a literal form", Rust's words for its table; the E5 review
found Rust builds `pub fn main() -> Mb(a) { Nn }` and prints `Nn`, which the
back end in Elya refuses, its mono dropping such a `main`: a gap, not a
match). 13 corpus programs more
compare; focused 114-118; controls Z1, Z2, Z4 in the test's header (a
third, ground constructors not filtered by an empty key, is equivalent:
constructor names are unique across a program).

### E5a as built: convention specialization (2026-12-05)

`selfhost/rows.elya` ports `specialize_rows`: after monomorphization (both
the check and the emission now run on `rows.specialize(mono.mono(m))`), a
reference to a top-level function whose signature (parameters, a pure row,
the body's type) has an open row, or to a `let`-bound lambda whose type has
one, instantiated at a row naming a user effect goes to a clone
`<name>.spec.<n>` with those variables closed over the labels; top-level
clones are cached by (function, key) and rewritten from a queue, newest
first, as Rust pops them; local clones are bound before the original, in its
value's scope. At most 256 ("too many convention specializations").
Its collections are chain types of its own (`ZRS`, `ZLocs`, ...): the
driver was over mono.rs's budget of type instances with `List`s of them.

13 of the 15 corpus programs refused for "a calling convention that
disagrees with the callee" now compare, among them the async examples
(c3, c5, c9, c28, c688); the other two (c209, c368) need the upcast
adapters, E5a's second half, still to port (until then E3's refusal of a
direct lambda used at an effectful type stays). Focused 119-126 (the
porting brief's seven programs, every predicted value held, and one more);
controls V1, V4, V5 killed, V3 argued unobservable (the test's header).

### E5a's second half as built: the upcast adapter (2026-12-05)

`adapt_upcasts` ported into `selfhost/rows.elya`, run after the row pass:
`conv_eq` and `coercible` as Rust's (no tuples in Elya's Core), a value use
of a tracked binder (parameters, `let`s, pattern binders typed through
declared and parametric fields, a handle's return binder) at a type whose
convention differs is eta-expanded (`$adapt.arg.N`, `$adapt.val.N`); a
callee whose result is upcast keeps its convention and the result is
adapted; a parametric type's value is rebuilt by `$coerce.<type>.<n>`,
cached by the pair of types and named before its body (recursion), refused
for a non-regular type, as Rust refuses. Focused 107 (the review's p2,
refused in E3) now builds and compares; so does corpus c209. Focused
127-133; controls W1-W5 in the test's header. One difference from Rust,
found by the gate: a pattern binder is typed through its constructor's
declared fields only when they hold no function, because core in Elya keeps
a declaration's field types for their layout and drops a row parameter's
row (`fn(a) / {e} -> ..` becomes `fn(a) -> ..`), which made the adapter
rebuild `examples/06_structured.elya`'s list of effectful steps as pure ones
(a segfault). Every example but 08 (time) and 09 (`with any`) now compares.

Still refused: a top-level function used as a value at an upcast type (Rust
builds `twice(inc, 3)` with `inc` direct where an effectful parameter is
expected; the back end in Elya refuses the convention mismatch), and c368
(a `resume` inside a lambda stored in data, a lambda of a direct type whose
body has a site).

### The E5 review (2026-12-05)

No program gave another output than Rust's (about 80 tried, main values and
specialization, the clone cap at 256 and 257 included). Noted: ill-typed
programs reach the back end in Elya when it is run alone (the test harness
compares only programs the front end accepts); `$generic` also refuses
let-polymorphic local lambdas used at two types (x1, x5, x6, s8 in the
review's directory), which Rust builds: core in Elya lowers them through
`$generic`, a gap before E5's end; a substitution's key drops rows inside
label arguments' function types (`mono.key_of`), unobserved.

### The time builtins (2026-12-05)

`time.now_ms` and `time.sleep_ms` call the runtime's `elya_time_now_ms` and
`elya_time_sleep_ms`, recorded and replayed there as Rust's back end has
them. `examples/08_timers.elya` and the corpus's time programs now compare
(one prints a measured duration, so its line differs run to run, as two
runs of the Rust-built program do).

### Local let-polymorphism (2026-12-05)

`mono.elya` clones a let-bound lambda whose type keeps a variable once per
use type, as Rust's monomorphizer does: every use of the name in the body is
renamed first (`<n>.mono.local.<offset>.<i>`, the `let`'s offset keeping an inner `let`'s clones apart; shadowing respected), then each clone is
monomorphized at the substitution its use type gives and bound before the
original, which stays as `$generic` for values that are not lambdas. The
review's x1, x6, s8 and t7 and the corpus's c256, c404, c409, c412, c52 and
c653 now compare. An alias of a local generic (`let f2 = f`, x5) is
eta-expanded first, so it is cloned like a lambda (focused #140, #141;
control L4, no expansion: both refused). Controls: L1, uses not renamed: c409, c412 differ (focused #138,
#139). L2, renaming through a shadowing `let`: x6 differs (#136). L3, each
clone monomorphized at the outer substitution: c409, c412 differ.

### E5b: `with any` (2026-12-05)

`selfhost/any.elya` ports Rust's `any.rs` and runs last in `prepared`
(after `rows.specialize`, as `any::run` follows `specialize::run`). Core in
Elya has no effect declarations, so `core.effects(m)` reads them from the
resolved module: each operation's parameter and answer types (an effect
parameter `i` as `TVar(i)`), the answer's annotation as written and the
effect parameter it mentions.

- D1: a handle whose one clause binds `o: $Op('tN, fn() / H -> 'tN)` gets a
  clause per operation of every label of `H` but `IO`, each the generic
  clause with the rigid type at the operation's answer and `o` bound to a
  value of `$Op.<E>.<op>.<n>` (one per operation and label arguments) made
  from the clause's parameters. The handle is marked multi-declared when an
  effect is; the expansion is one-shot.
- D3: `op.name`, `op.show`, `op.perform`, `op.encode`, `op.decode` and
  `==`/`!=` on such a value open it (`match o { C(f1, ..) -> .. }`) and
  become text, a perform, or the runtime's `any.show`, `any.decode`,
  `any.check` and `any.fail`.
- R1: a function `mono` made at a rigid type is cloned per operation (when
  it takes the operation) or per answer type, every reference in a copy or
  a clone redirected; what is left at a rigid type is dropped. Core in Elya
  keeps no function's row, so the functions at a rigid type are read off
  the references' types (and a body mentioning one is dropped); requests
  are served oldest first, so a function at two rigid types is cloned at
  one, then the clone at the other. F3: an operation type made inside such
  a function is made again at the answer. D3 runs once, after every
  expansion (an outer clause's operation can be used in an inner clause).
- Known refusal: a function whose type variable is only in its row
  (`fn poke() / {Hold(a)} -> Int`) reached from a clause at a rigid type.
- The emitter: one reflection table for `main`'s value and every type the
  `any.*` builtins are used at; their texts as zero-ended constants
  (`@.cs.<k>`). A handle's clauses may now name several effects (only an
  expanded `with any` does): each one they cover is handled. Every
  constructor built or matched must be declared (the lookup had a silent
  default). Instances made through fields stop at 512 instances (more than
  Rust's 256: this walk makes more than Rust's demand does) and the module
  is refused: a non-regular type (`Nest(a)` holding `Nest(Opt(a))`)
  looped before, where Rust refuses too many type instances.

`examples/09_record_any.elya` and the corpus's `with any` programs now
compare (c8, c141, c147-c149, c151, c152, c239, c436, c717-c720, c723);
c145 and c146 are refused, as Rust refuses them. Focused #142-#154;
controls A1-A8 in the test's header. A review found six
issues, fixed with focused #155-#159 and controls B1-B3.

## 7. E6: what Rust's back end builds and this one refused

Measured first: every program in the repository's tests (990 extracted
from `tests/*.rs` and `crates/codegen/tests/*.rs`, plus the corpus and the
focused programs) built by the back end in Elya, the refusals kept where
the Rust back end builds the program. 39 such programs: 22 a calling
convention that disagrees with the callee, 5 `$generic`, 4 an operation of
more than two parameters, 4 a resume of a leaking handle inside another
handle's body, 1 too many type instances, and the three limits of focused
#65, #97 and #98.

Part 1 (2026-12-05):

- A local generic that is a value (a lambda, a literal, a variable, a
  constructor of values) is cloned per use type, as a lambda is: cloning
  runs nothing twice. Focused #35 now compares.
- The upcast adapter tracks the top-level functions coded direct (no
  perform, resume, handle or effectful call in the body) at their own pure
  type, so one passed where an effectful function is expected is
  eta-expanded (#160, #161). A wrong guess calls the function at a pure
  type, which the stage refuses by name.
- An alias of a local function whose row is open is eta-expanded too, so
  rows.elya specializes it per use like a lambda (#162, #163).
- An operation of more than two parameters takes them as one value of a
  one-constructor type per operation and argument types
  (`$Args.<E>.<op>.<n>`), which its clauses open (`any.pack_ops`, after
  `with any`'s expansion); the stage's check stays (#164-#166).

Part 2 (2026-12-06): a resume of a leaking handle inside another handle's
body or return clause is built. E3 refused it, after the review's defect
(a resume in an inner return clause emitted direct); that defect was its
marking, fixed then, and the refusal was kept to be safe. Nothing else is
needed: the CPS resume sets the resumed handler frame's next to its own
continuation, which in the inner handle's body is that body's region (the
inner handle's end), so the outer handle's result comes back into the inner
body, and the resumed computation runs with the inner handler as its
frame's parent. Focused #106 compares now (out of `REFUSED`); #167-#171
add non-tail, return-clause and multi-shot cases; control D1. Making the
inner handle leak instead (Rust's `region_effects`) was tried and refused
more: a lambda around it is typed pure.

Part 3 (2026-12-06): a function whose type variable is only in its row.
Core in Elya keeps no function's row, so mono.elya reads one off the body:
the labels of its performs and of its callees' types. A variable in their
arguments makes the function generic; a use's labels of the same name
instantiate it, and an instance's key adds the row's arguments (two
instantiations of the effect are two clones). Focused #172-#175; controls
E1, E2.

Left: a non-regular
type Rust builds by demand (this back end walks instances through fields);
the frame and field limits (#65, #97, #98).
