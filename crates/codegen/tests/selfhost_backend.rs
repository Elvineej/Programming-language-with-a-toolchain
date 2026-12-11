// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The back end in Elya (self-hosting part 5, spec
//! docs/superpowers/specs/2026-11-27-elya-backend-in-elya-design.md D2):
//! every corpus program in the stage's fragment is built twice, by the Rust
//! back end and from the LLVM IR text `selfhost/emit.elya` writes (linked
//! with the same runtime), and the two programs must print the same standard
//! output and standard error and exit the same way. A program outside the
//! fragment is refused by name (`unsupported ...`) and not compared.
//!
//! Negative controls, each run with `selfhost/emit.elya` changed and then
//! restored byte for byte (named by the first program each fails on):
//! D1, `/` without its zero check: tests/int_arith.rs.
//! D2, `%` by -1 unguarded: focused #12.
//! D3, a tail call not `musttail`: focused #13 (a hundred million deep).
//! D4, an `if`'s phi arms swapped: tests/annotations.rs.
//! D5, orderings unsigned: focused #14.
//! D6, a `Bool` main printed as a number: tests/eval_value.rs.
//! D7, `*` unchecked: focused #15.
//! D8, a quote in a string constant unescaped: focused #10 (the IR does
//! not build).
//! D9, `MIN / -1` unchecked: focused #6.
//! E1, the arguments computed before a call's next one not rooted:
//! focused #16 (collecting at every allocation).
//! E2, the scope's heap values not rooted: tests/string_bytes.rs.
//! E4, `==` on strings inverted: focused #17.
//! E5, a shift's range unchecked: focused #21.
//! E6, `int.shr` logical: focused #20.
//! E7, a binary operator's left operand not rooted: tests/crosscheck.rs.
//! F1, a constructor's tag compared unequal: examples/03_cek.elya.
//! F2, fields stored from word 0, over the tag: examples/03_cek.elya.
//! F3, a heap field left out of its descriptor's mask: examples/03_cek.elya
//! (collecting at every allocation).
//! F5, a pattern's fields read one word late: examples/03_cek.elya.
//! F7, data compared as strings: focused #28.
//! F8, a string pattern matching anything: focused #26.
//! F9, a constructor's fields unrooted at its allocation:
//! examples/03_cek.elya (collecting at every allocation).
//! F10, a pattern's binder left unbound: examples/03_cek.elya (the IR does
//! not build).
//! G2, a parametric type's instances keyed by the constructor alone:
//! focused #32.
//! G3, an instance's fields left at the declaration's variables:
//! tests/adt.rs (the IR does not build).
//! G5, a `let` of a generic value not refused: focused #35 (E6 builds it,
//! cloned per type as a value).
//! G6, one clone of a generic function for every instance: tests/types.rs
//! (the IR does not build).
//! H2, a closure's heap captures left out of its row's mask: focused #36
//! (collecting at every allocation).
//! H3, a closure called without itself as the first argument: tests/adt.rs.
//! H4, a call through a closure in tail position not `musttail`: focused
//! #38 (a hundred million deep).
//! H6, an instance keyed with its effect rows: focused #37 (a generic
//! function's row variable left in a key).
//! I1, every array untraced: focused #40 (collecting at every allocation).
//! I3, a buffer's pieces swapped: selfhost/lex.elya.
//! I4, `io.file_exists` inverted: tests/files_and_arguments.rs.
//! I5, an array's element stored unwidened: selfhost/lex.elya (the IR does
//! not build).
//! Review controls (the review of 2026-11-27): R1, a string pattern's
//! literal allocated with only the value it tests rooted: focused #46
//! (collecting at every allocation). R2, wrappers named `@elya.wrap.f`: two
//! modules (an invalid redefinition of `elya.wrap.g`). R3, a constructor of
//! 63 fields not refused: the refused wide constructor (the back end dies
//! of an integer overflow). R4, a closure of 62 captures not refused: the
//! refused wide closure (likewise). R5, the stage checker skipping an
//! `else` branch: focused #57 (compared, not refused).
//! Argument records' controls (spec 2026-11-27-elya-backend-argument-records):
//! S1, no spilling: the self-hosted lexer has a function of five parameters
//! (`narrow`, the Windows failure seen on every platform). S2, records
//! only from the types nodes mention: focused #66 and selfhost/core.elya (the
//! IR does not build). S3, a constructor of five fields as a value not
//! spilled: focused #62. S4, a parametric type's wide field not refused:
//! the focused refusals (#65 built).
//! Effects' controls (spec 2026-11-28-elya-backend-effects E2): X1, a tail
//! resume a nested call: flat stack #0 (one MiB). X2, a frame's saved heap
//! values untraced: focused #75 (collecting at every allocation). X3,
//! one-shot not enforced: tests/effects_run.rs. X5, a frame's saved values
//! read one word late: tests/affine.rs. X6, a return clause's binder unbound:
//! tests/annotations.rs. X7, the operands before a site not bound first:
//! tests/clause_resolution.rs (the IR does not build). X8, the continuation
//! object untraced: focused #75 (collecting often). X10, a leaking handle not
//! refused: the focused refusals. X11, the callee not hoisted first: focused
//! #92. X12, a site frame of 61 saved values not refused: focused #97 (the
//! back end dies of an integer overflow). Two cannot be seen in E2: X4, the
//! outer handler not made current again after a handle (every way out of a
//! direct handle, its return clause or a clause, makes its parent current
//! first; Rust keeps the store too), and X9, a handler frame's saved values
//! untraced (a direct handle's caller roots them across the body's call; a
//! CPS handle, E3, has no such caller).
//! E3 (a call's own arguments not rooted) cannot be seen: the runtime roots
//! its arguments before it allocates (`elya_str_concat`, `elya_str_slice`)
//! and a function roots its parameters as its scope; they stay rooted, as
//! the Rust back end roots them.
//! E4's (multi-shot, spec section 5): Y1, a multi-shot handle's clauses
//! marked by their enclosing clause instead: focused #109-#112 and the corpus
//! queens (a second resume traps). Y2, the copy's live values not rooted:
//! focused #110 (collecting at every allocation). Y3, the handler tags'
//! lower bound one high: focused #109, #111, #112 (the chain is "broken").
//! Y4, the original frames re-entered instead of the copy, survives every
//! program tried (#109-#113): the copied path holds handler frames only
//! (site frames are shared, D1 of the multi-shot spec), and their mutable
//! words, `next` and `parent`, are rewritten at every resume before use.
//! E5 step 1's (main's value by the reflection table): Z1, a field's node one
//! word late: focused #115, #116. Z2, a constructor's name one byte late:
//! #115, #116. Z4, a `Float` described as an `Int`: #116.
//! E5a's (selfhost/rows.elya): V1, a local clone bound under the original:
//! focused #125 (the IR does not build). V4, a local generic never cloned:
//! #121, #125 refused. V5, the top-level clones not rewritten: #120, #122
//! refused. V3, the substitution's key without the labels' names, cannot be
//! seen: two substitutions naming user effects give clones of one
//! convention, whatever the labels (#123, #126).
//! The adapter's: W1, a function value never eta-expanded: #127-#129 (and
//! #107, which E5a's adapter now builds). W2, a callee's upcast result not
//! adapted: #130. W3, a rebuilt field coerced to its own type: #132, #133.
//! W4, a coercion function not cached: #132 never ends.
//! W5, pattern binders typed through declared fields that hold functions
//! (core in Elya drops a field's row parameter): examples/06_structured.elya
//! segfaults (the gate's first run caught it).
//! Local let-polymorphism's (mono.elya's local clones): L1, uses not
//! renamed: focused #138, #139. L2, renaming through a shadowing `let`: #136.
//! L3, each clone monomorphized at the outer substitution: #138, #139.
//! L4, an alias of a local generic not eta-expanded: #140, #141 refused.
//! E5b's (selfhost/any.elya, `with any`): A1, op.show's separator lost:
//! #143, #145, #147. A2, R1's key always the answer type: #146, #151. A3,
//! the C strings without their zero: every `with any` program. A4,
//! op.decode's type not a root of the reflection table: #148, #149, #151,
//! #153. A5, F3 not done: #152, #154 refused (an undeclared constructor).
//! A6, a handle's first effect taken as its only one: #151 refused. A8, `!=`
//! on operations read as `==`: #147. A7, the multi-declared flag not
//! stamped, cannot be seen: the expansion is one-shot (D7) either way.
//! The E5b review's: B1, local clones named without their `let`'s offset:
//! #155 (an inner clone captures an outer use). B2, R1's requests served
//! newest first: #157 refused (a clone's source not yet made). B3, the
//! instance cap counting the ground constructors: #158 (a parametric
//! instance gets no constructors). #156 and #159 guard D3's place and the
//! cap's unit.
//! E6's: C1, a local generic that is not a lambda (a constructor value)
//! not cloned: #35 refused again. C2, top-level functions not tracked by the
//! adapter: #160, #161 refused. C3, an alias of an effect-polymorphic local
//! lambda not eta-expanded: #162, #163 refused. C4, operations not packed:
//! #164-#166 refused (by the stage's own check, kept). C5, clauses not
//! opened while performs are packed: the same three refused.
//! E6 part 2's: D1, a CPS resume not setting the handler frame's next to
//! its own continuation: #106, #168, #169, #171 differ.
//! E6 part 3's: E1, a variable only in a function's row not making it
//! generic: #172, #173, #175 refused (`$generic`). E2, an instance's key
//! without its row's arguments: #175 differs (two instantiations share a
//! clone).
//! Wide rows (2026-12-10): a constructor, closure or frame wider than one
//! mask word is built, its mask words after the table (Rust's `push_row`):
//! R3, R4 and X12's refusals are gone, and #97, #98 and the wider
//! constructor and closure (63, 62, and 70 of each) are compared.

// Only the module reader is used here.
#[allow(dead_code)]
#[path = "../../../tests/support/selfhost_check.rs"]
mod check_support;
#[path = "../../../tests/support/selfhost_parse.rs"]
mod parse_support;
#[path = "../../../tests/support/selfhost_backend.rs"]
mod support;

use std::path::{Path, PathBuf};
use std::process::{Command, Output};

#[test]
fn the_back_end_in_elya_agrees_with_rusts() {
    std::thread::Builder::new()
        .stack_size(1024 * 1024 * 1024)
        .spawn(proof)
        .expect("back end test thread")
        .join()
        .unwrap();
}

/// A path with `/` separators: the resolver in Elya finds a root's directory
/// at its last `/`, and Windows takes either.
fn slashed(p: &Path) -> String {
    p.display().to_string().replace('\\', "/")
}

fn run(exe: &Path, stress: Option<&str>) -> Output {
    run_with(exe, stress, None)
}

/// `stack`: the program's stack in MiB (`ELYA_STACK_MIB`), its default else.
fn run_with(exe: &Path, stress: Option<&str>, stack: Option<&str>) -> Output {
    run_full(exe, stress, stack, None)
}

/// `trace`: `ELYA_RECORD` or `ELYA_REPLAY` and its file, for a program that
/// reads the clock.
fn run_full(
    exe: &Path,
    stress: Option<&str>,
    stack: Option<&str>,
    trace: Option<(&str, &Path)>,
) -> Output {
    let mut cmd = Command::new(exe);
    if let Some(m) = stack {
        cmd.env("ELYA_STACK_MIB", m);
    }
    // In the scratch directory: a program that writes a file writes it there.
    if let Some(dir) = exe.parent() {
        cmd.current_dir(dir);
    }
    cmd.env_remove("ELYA_RECORD")
        .env_remove("ELYA_REPLAY")
        .env_remove("ELYA_GC_STRESS")
        .stdin(std::process::Stdio::null());
    if let Some((var, file)) = trace {
        cmd.env(var, file);
    }
    // A collection at every Nth allocation: a heap value the program did not
    // root is freed and poisoned, and reaching it stops the program.
    if let Some(n) = stress {
        cmd.env("ELYA_GC_STRESS", n);
    }
    // At most five minutes (the slowest corpus program under stress takes
    // seconds): a program that does not end fails the test instead of
    // hanging it (found by a negative control whose `<.` became an integer
    // comparison and looped).
    cmd.stdout(std::process::Stdio::piped())
        .stderr(std::process::Stdio::piped());
    let child = cmd.spawn().expect("run a built program");
    let pid = child.id();
    let (tx, rx) = std::sync::mpsc::channel();
    std::thread::spawn(move || {
        let _ = tx.send(child.wait_with_output());
    });
    match rx.recv_timeout(std::time::Duration::from_secs(300)) {
        Ok(out) => out.expect("run a built program"),
        Err(_) => {
            let _ = if cfg!(windows) {
                Command::new("taskkill")
                    .args(["/F", "/PID", &pid.to_string()])
                    .output()
            } else {
                Command::new("kill").args(["-9", &pid.to_string()]).output()
            };
            panic!("{}: did not end within five minutes", exe.display());
        }
    }
}

fn shown(o: &Output) -> (String, String, Option<i32>) {
    (
        String::from_utf8_lossy(&o.stdout).into_owned(),
        String::from_utf8_lossy(&o.stderr).into_owned(),
        o.status.code(),
    )
}

/// The Rust back end's program for `text`, or `None` when it does not build
/// (a program the front end refuses, or one the back end refuses).
fn rust_build(text: &str, exe: &Path) -> Option<()> {
    let (module, diags, _) = elya::front_end_with("main.elya", text, &mut |_| None);
    if diags
        .iter()
        .any(|d| d.severity == elya::diag::Severity::Error)
    {
        return None;
    }
    let (_, table) = elya::types::infer_typed_table(&elya::Session::new(), &module);
    let core = elya::core::lower_module(&module, &table).ok()?;
    let object = exe.with_extension("o");
    elya_codegen::compile_module(&core, &object).ok()?;
    elya_codegen::link(&object, exe).ok()
}

fn proof() {
    let root = parse_support::root();
    let pass = std::fs::read_to_string(root.join("selfhost/emit.elya")).expect("the back end");
    let (module, diagnostics, sources) =
        elya::front_end_with("selfhost/emit.elya", &pass, &mut check_support::reader);
    assert!(
        diagnostics.is_empty(),
        "back end front end: {}",
        elya::diag::render(&diagnostics, &sources)
    );
    let scratch = parse_support::Scratch::new("native-backend");
    let (diagnostics, table) = elya::types::infer_typed_table(&elya::Session::new(), &module);
    assert!(diagnostics.is_empty(), "typed back end: {diagnostics:?}");
    let core = elya::core::lower_module(&module, &table).expect("the back end lowers to Core");
    let object = scratch.path().join("emit.o");
    let emitter = scratch
        .path()
        .join(format!("emit{}", std::env::consts::EXE_SUFFIX));
    elya_codegen::compile_module(&core, &object).expect("the back end compiles");
    elya_codegen::link(&object, &emitter).expect("the back end links");

    let corpus = parse_support::corpus(&root);
    let texts = corpus
        .cases
        .iter()
        .map(|c| (c.name.clone(), c.text.clone()))
        .chain(
            support::FOCUSED
                .iter()
                .enumerate()
                .map(|(i, t)| (format!("focused #{i}"), t.to_string())),
        )
        .chain([
            (
                "focused wide constructor".to_string(),
                support::wide_ctor(62),
            ),
            (
                "focused wide closure".to_string(),
                support::wide_closure(61),
            ),
            (
                "focused wider constructor".to_string(),
                support::wide_ctor(63),
            ),
            (
                "focused wider closure".to_string(),
                support::wide_closure(62),
            ),
            (
                "focused constructor of two mask words".to_string(),
                support::wide_ctor(70),
            ),
            (
                "focused closure of two mask words".to_string(),
                support::wide_closure(70),
            ),
        ]);
    let (mut compared, mut refused) = (0, 0);
    let mut corpus_compared = 0;
    let mut focused_refused = Vec::new();
    let rust_exe = scratch
        .path()
        .join(format!("rust{}", std::env::consts::EXE_SUFFIX));
    let elya_exe = scratch
        .path()
        .join(format!("elya{}", std::env::consts::EXE_SUFFIX));
    for (name, text) in texts {
        let path = scratch.put(&text);
        let out = Command::new(&emitter)
            .arg(slashed(&path))
            .arg(slashed(&root.join("src/std")))
            .output()
            .expect("run the back end");
        assert!(
            out.status.success(),
            "{name}: the back end failed: {}",
            String::from_utf8_lossy(&out.stderr)
        );
        let ir = String::from_utf8(out.stdout).expect("UTF-8");
        let ir = ir
            .strip_suffix("0\n")
            .expect("native runtime appends main's Unit value line");
        if ir.starts_with("unsupported ") {
            refused += 1;
            if let Some(i) = name.strip_prefix("focused #") {
                focused_refused.push(i.parse::<usize>().expect("an index"));
            } else {
                assert!(
                    !name.starts_with("focused "),
                    "{name}: refused, not compared: {ir}"
                );
            }
            assert!(
                !name.starts_with("refused ") || ir.contains("more than"),
                "{name}: refused for another reason: {ir}"
            );
            continue;
        }
        assert!(!name.starts_with("refused "), "{name}: built, not refused");
        if rust_build(&text, &rust_exe).is_none() {
            assert!(
                !name.starts_with("focused"),
                "{name}: the Rust back end does not build it"
            );
            continue;
        }
        narrow(&name, ir);
        let ll = scratch.path().join("program.ll");
        std::fs::write(&ll, ir).expect("write the IR");
        if let Err(e) = elya_codegen::link(&ll, &elya_exe) {
            panic!("{name}: the IR does not build: {e}\n{ir}");
        }
        // A program that reads the clock (`time.now_ms`) or its own path
        // (`io.exe_path`) is told, in the Elya-built runs, what the
        // Rust-built run was: recorded there and replayed (a measured
        // duration, or the executable's name, differs otherwise).
        let trace = scratch.path().join("clock.trace");
        let timed = text.contains("time.now_ms") || text.contains("io.exe_path");
        let record = timed.then_some(("ELYA_RECORD", trace.as_path()));
        let replay = timed.then_some(("ELYA_REPLAY", trace.as_path()));
        let want = run_full(&rust_exe, None, None, record);
        let got = run_full(&elya_exe, None, None, replay);
        assert_eq!(
            shown(&got),
            shown(&want),
            "{name}: the Elya-built program (left) and the Rust-built one (right)"
        );
        assert_eq!(
            // Every allocation for the focused programs, written for it; every
            // 9973rd for the corpus's, some of which build lists of a million.
            shown(&run_full(
                &elya_exe,
                Some(if name.starts_with("focused") {
                    "1"
                } else {
                    "9973"
                }),
                None,
                replay
            )),
            shown(&want),
            "{name}: the Elya-built program collecting often (left) and the Rust-built one (right)"
        );
        compared += 1;
        if !name.starts_with("focused") {
            corpus_compared += 1;
        }
    }
    println!("compared {compared} ({corpus_compared} of the corpus), {refused} outside the stage");
    assert_eq!(
        focused_refused,
        support::REFUSED,
        "the focused programs refused (all others compared)"
    );
    assert!(
        corpus_compared >= support::FLOOR,
        "at least {} corpus programs ({corpus_compared})",
        support::FLOOR
    );
    two_modules(&root, &scratch, &emitter);
    flat_stack(&root, &scratch, &emitter);
}

/// Effects (spec 2026-11-28-elya-backend-effects E2): a million performs
/// resumed in tail position, and a million effectful calls deep, each on a
/// stack of one MiB: a resume in tail position is a jump, a site's rest is a
/// frame on the heap, so neither grows the native stack (Rust's D14). Not
/// under the collector's stress (a million collections).
fn flat_stack(root: &Path, scratch: &parse_support::Scratch, emitter: &Path) {
    let programs = [
        "effect Tick { fn tick(n: Int) -> Int }\nfn loop(i: Int, acc: Int) / {Tick} -> Int { if i == 0 { acc } else { loop(i - 1, acc + tick(i)) } }\npub fn main() -> Int { handle { loop(1000000, 0) } with { Tick.tick(n) -> resume(n % 7) } }\n",
        "effect Pick { fn pick(a: Int, b: Int) -> Int }\nfn deep(n: Int) / {Pick} -> Int { if n == 0 { 0 } else { pick(n, 1) + deep(n - 1) } }\npub fn main() -> Int { handle { deep(1000000) } with { Pick.pick(a, b) -> resume(a % 3 + b) return(v) -> v + 1 } }\n",
    ];
    let dir = scratch.path().join("flat");
    std::fs::create_dir_all(&dir).expect("a directory");
    for (i, text) in programs.iter().enumerate() {
        let src = dir.join(format!("p{i}.elya"));
        std::fs::write(&src, text).expect("write");
        let out = Command::new(emitter)
            .arg(slashed(&src))
            .arg(slashed(&root.join("src/std")))
            .output()
            .expect("run the back end");
        let ir = String::from_utf8(out.stdout).expect("UTF-8");
        let ir = ir.strip_suffix("0\n").expect("main's Unit value line");
        assert!(!ir.starts_with("unsupported "), "flat stack #{i}: {ir}");
        let ll = dir.join(format!("p{i}.ll"));
        std::fs::write(&ll, ir).expect("write the IR");
        let exe = dir.join(format!("p{i}{}", std::env::consts::EXE_SUFFIX));
        if let Err(e) = elya_codegen::link(&ll, &exe) {
            panic!("flat stack #{i}: the IR does not build: {e}");
        }
        let rust = dir.join(format!("r{i}{}", std::env::consts::EXE_SUFFIX));
        rust_build(text, &rust).expect("the Rust back end builds it");
        let want = shown(&run_with(&rust, None, Some("1")));
        assert_eq!(
            want.2,
            Some(0),
            "flat stack #{i}: the Rust-built program on one MiB"
        );
        assert_eq!(
            shown(&run_with(&exe, None, Some("1"))),
            want,
            "flat stack #{i}: the Elya-built program (left) and the Rust-built one (right)"
        );
    }
}

/// No function of the IR takes more than five parameters (three, a closure
/// and a continuation): win64 cannot guarantee a tail call to more than five,
/// so this is the Windows failure seen on every platform (spec
/// 2026-11-27-elya-backend-argument-records).
fn narrow(name: &str, ir: &str) {
    for line in ir.lines().filter(|l| l.starts_with("define tailcc ")) {
        let params = &line[line.find('(').expect("(")..];
        let n = if params.starts_with("()") {
            0
        } else {
            params.matches(',').count() + 1
        };
        // Five is the Rust back end's MAX_PARAMS (spill.rs): three after a
        // record, a closure and a continuation (an effectful lambda, E3).
        assert!(n <= 5, "{name}: a function of {n} parameters: {line}");
    }
}

/// A module's function named like a function of the program's (`wrap.g`
/// and `g` as a value): the wrapper's name is one no mangling writes.
fn two_modules(root: &Path, scratch: &parse_support::Scratch, emitter: &Path) {
    let dir = scratch.path().join("two");
    std::fs::create_dir_all(&dir).expect("a directory");
    std::fs::write(
        dir.join("wrap.elya"),
        "pub fn g(x: Int) -> Int { x * 100 }\n",
    )
    .expect("write");
    std::fs::write(
        dir.join("main.elya"),
        "import wrap\nfn g(x: Int) -> Int { x + 1 }\nfn ap(f: fn(Int) -> Int, x: Int) -> Int { f(x) }\npub fn main() -> Int { ap(g, 1) + wrap.g(2) }\n",
    )
    .expect("write");
    let out = Command::new(emitter)
        .arg(slashed(&dir.join("main.elya")))
        .arg(slashed(&root.join("src/std")))
        .output()
        .expect("run the back end");
    let ir = String::from_utf8(out.stdout).expect("UTF-8");
    let ir = ir.strip_suffix("0\n").expect("main's Unit value line");
    assert!(!ir.starts_with("unsupported "), "two modules: {ir}");
    let ll = dir.join("program.ll");
    std::fs::write(&ll, ir).expect("write the IR");
    let exe = dir.join(format!("two{}", std::env::consts::EXE_SUFFIX));
    if let Err(e) = elya_codegen::link(&ll, &exe) {
        panic!("two modules: the IR does not build: {e}");
    }
    assert_eq!(shown(&run(&exe, None)).0, "202\n", "two modules");
}

/// Stage B8 (spec D6): the self-hosted sources themselves, each built twice,
/// by the Rust back end and by the back end in Elya, run on the repository's
/// Elya files: the two builds print the same and exit the same. The back end
/// in Elya is among them, so its Elya-built twin must write the same IR as
/// its Rust-built self, its own source included (the back end's fixed point).
///
/// On Windows too since the back end in Elya spills parameters past three
/// into a record (spec 2026-11-27-elya-backend-argument-records): those
/// sources have functions of up to twelve, and win64 cannot guarantee a tail
/// call to a function of more than five.
#[test]
fn the_self_hosted_sources_built_by_the_back_end_in_elya_agree() {
    std::thread::Builder::new()
        .stack_size(1024 * 1024 * 1024)
        .spawn(self_hosted)
        .expect("back end test thread")
        .join()
        .unwrap();
}

fn build_both(root: &Path, emitter: &Path, scratch: &Path, tool: &str) -> (PathBuf, PathBuf) {
    let source = root.join("selfhost").join(format!("{tool}.elya"));
    let text = std::fs::read_to_string(&source).expect("a self-hosted source");
    let (module, diagnostics, sources) = elya::front_end_with(
        &format!("selfhost/{tool}.elya"),
        &text,
        &mut check_support::reader,
    );
    assert!(
        diagnostics.is_empty(),
        "{tool}: {}",
        elya::diag::render(&diagnostics, &sources)
    );
    let (_, table) = elya::types::infer_typed_table(&elya::Session::new(), &module);
    let core = elya::core::lower_module(&module, &table).expect("lowers");
    let rust = scratch.join(format!("{tool}-rust{}", std::env::consts::EXE_SUFFIX));
    let object = scratch.join(format!("{tool}-rust.o"));
    elya_codegen::compile_module(&core, &object).expect("compiles");
    elya_codegen::link(&object, &rust).expect("links");
    let out = Command::new(emitter)
        .arg(slashed(&source))
        .arg(slashed(&root.join("src/std")))
        .output()
        .expect("run the back end");
    let ir = String::from_utf8(out.stdout).expect("UTF-8");
    let ir = ir.strip_suffix("0\n").expect("main's Unit line");
    assert!(
        !ir.starts_with("unsupported "),
        "{tool}: the back end in Elya refuses it: {ir}"
    );
    narrow(tool, ir);
    let ll = scratch.join(format!("{tool}.ll"));
    std::fs::write(&ll, ir).expect("write the IR");
    let elya = scratch.join(format!("{tool}-elya{}", std::env::consts::EXE_SUFFIX));
    elya_codegen::link(&ll, &elya).unwrap_or_else(|e| panic!("{tool}: the IR does not build: {e}"));
    (rust, elya)
}

fn self_hosted() {
    let root = parse_support::root();
    let scratch = parse_support::Scratch::new("native-self-hosted");
    let pass = std::fs::read_to_string(root.join("selfhost/emit.elya")).expect("the back end");
    let (module, _, _) =
        elya::front_end_with("selfhost/emit.elya", &pass, &mut check_support::reader);
    let (_, table) = elya::types::infer_typed_table(&elya::Session::new(), &module);
    let core = elya::core::lower_module(&module, &table).expect("lowers");
    let object = scratch.path().join("emitter.o");
    let emitter = scratch
        .path()
        .join(format!("emitter{}", std::env::consts::EXE_SUFFIX));
    elya_codegen::compile_module(&core, &object).expect("the back end compiles");
    elya_codegen::link(&object, &emitter).expect("the back end links");
    let mut inputs = Vec::new();
    for dir in ["examples", "selfhost", "src/std", "tests/ui"] {
        let mut names: Vec<_> = std::fs::read_dir(root.join(dir))
            .expect("a source directory")
            .map(|e| e.expect("an entry").path())
            .filter(|p| p.extension().is_some_and(|x| x == "elya"))
            .collect();
        names.sort();
        inputs.extend(names);
    }
    let tools = [
        "lex", "parse", "exhaust", "affine", "check", "core", "resolve", "emit",
    ];
    let mut compared = 0;
    for tool in tools {
        let (rust, elya) = build_both(&root, &emitter, scratch.path(), tool);
        // The back end itself on the programs it compiles in a few seconds:
        // the examples and the self-hosted sources it compiles, its own last.
        let these: Vec<&PathBuf> = if tool == "emit" {
            inputs
                .iter()
                .filter(|p| {
                    p.starts_with(root.join("examples"))
                        || p.ends_with("lex.elya")
                        || p.ends_with("emit.elya")
                })
                .collect()
        } else {
            inputs.iter().collect()
        };
        for input in these {
            let run = |exe: &Path| {
                Command::new(exe)
                    .arg(slashed(input))
                    .arg(slashed(&root.join("src/std")))
                    .current_dir(scratch.path())
                    .env_remove("ELYA_RECORD")
                    .env_remove("ELYA_REPLAY")
                    .output()
                    .expect("run a build")
            };
            assert_eq!(
                shown(&run(&elya)),
                shown(&run(&rust)),
                "{tool} on {}: built by the back end in Elya (left), by Rust's (right)",
                input.display()
            );
            compared += 1;
        }
    }
    println!(
        "{compared} runs of the {} self-hosted tools agree",
        tools.len()
    );
    assert!(compared >= 200, "the inputs ({compared})");
}
