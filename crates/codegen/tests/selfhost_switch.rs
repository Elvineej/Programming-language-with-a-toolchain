// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The switch (self-hosting part 6, spec
//! docs/superpowers/specs/2026-11-27-elya-the-switch-design.md D3): the driver
//! in Elya, `selfhost/elya.elya`, built by the Rust compiler (stage 1),
//! builds itself (stage 2), and stage 2 builds it again (stage 3): stages 2
//! and 3 write the same IR, byte for byte, the compiler's fixed point. Each
//! stage also builds the examples it can, to programs that behave as the
//! Rust-built ones do, and refuses the others by name.
//!
//! On every platform since the driver asks `io.os()` for `clang`'s flags
//! (spec 2026-11-28-elya-io-os D4). Paths reach it with `/`, as the resolver
//! in Elya splits a module's path there.
//!
//! The driver's diagnostics (spec 2026-12-06-elya-renderer-in-elya R3) are
//! compared byte for byte with `elya check`'s, on stderr as Rust's (spec
//! 2026-12-12-elya-stderr E4; `run`'s warnings follow the program's own
//! stderr, as Rust's `elya run` shows them). Mutants, 17:
//! killed 14; the
//! survivors are a directory ending in `/` (a program at the file system's
//! root) and the dump line printed where ariadne would panic, twice (the line
//! and finding it): no pass in Elya puts a label inside a character, and the
//! renderer's own test covers the fallback's detection.

#[allow(dead_code)]
#[path = "../../../tests/support/selfhost_check.rs"]
mod check_support;
#[allow(dead_code)]
#[path = "../../../tests/support/golden.rs"]
mod golden;
#[path = "../../../tests/support/selfhost_parse.rs"]
mod parse_support;

use std::path::{Path, PathBuf};
use std::process::Command;

#[test]
fn elya_builds_itself_to_a_fixed_point() {
    std::thread::Builder::new()
        .stack_size(1024 * 1024 * 1024)
        .spawn(switch)
        .expect("switch test thread")
        .join()
        .unwrap();
}

fn slashed(p: &Path) -> String {
    p.display().to_string().replace('\\', "/")
}

fn exe(dir: &Path, name: &str) -> PathBuf {
    dir.join(format!("{name}{}", std::env::consts::EXE_SUFFIX))
}

/// `compiler build <source> -o <out>`, run in the repository, and its output.
fn stage_build(root: &Path, compiler: &Path, source: &Path, out: &Path) -> (bool, String) {
    let o = Command::new(compiler)
        .current_dir(root)
        .arg("build")
        .arg(slashed(source))
        .arg("-o")
        .arg(slashed(out))
        .arg("--runtime")
        .arg(slashed(&root.join("crates/codegen/src")))
        .arg("--std")
        .arg(slashed(&root.join("src/std")))
        .output()
        .expect("run a stage");
    let text = format!(
        "{}{}",
        String::from_utf8_lossy(&o.stdout),
        String::from_utf8_lossy(&o.stderr)
    );
    // The driver's status says what happened (spec 2026-11-28-elya-io-exit D5).
    assert_eq!(
        o.status.code(),
        Some(if out.exists() { 0 } else { 1 }),
        "a stage's status and its output disagree: {text}"
    );
    (out.exists(), text)
}

/// `from`'s files and directories, copied under `to`.
fn copy_tree(from: &Path, to: &Path) {
    std::fs::create_dir_all(to).expect("a directory");
    for e in std::fs::read_dir(from).expect("a directory to copy") {
        let p = e.expect("an entry").path();
        let q = to.join(p.file_name().expect("a name"));
        if p.is_dir() {
            copy_tree(&p, &q);
        } else {
            std::fs::copy(&p, &q).expect("copy a file");
        }
    }
}

/// A golden program's run, stopped after 60 seconds as scripts/golden.sh
/// stops it: its stdout, its stderr, and its status (`None` when stopped or
/// killed).
fn limited(mut child: std::process::Child) -> (String, String, Option<i32>) {
    let mut out = child.stdout.take().expect("its stdout");
    let reader = std::thread::spawn(move || {
        let mut s = Vec::new();
        let _ = std::io::Read::read_to_end(&mut out, &mut s);
        s
    });
    let mut err = child.stderr.take().expect("its stderr");
    let err_reader = std::thread::spawn(move || {
        let mut s = Vec::new();
        let _ = std::io::Read::read_to_end(&mut err, &mut s);
        s
    });
    let deadline = std::time::Instant::now() + std::time::Duration::from_secs(60);
    let code = loop {
        if let Some(status) = child.try_wait().expect("wait for a golden program") {
            break status.code();
        }
        if std::time::Instant::now() > deadline {
            // The program stage 2 started may outlive it and keep its stdout
            // open: the reader is left behind, not waited for.
            let _ = child.kill();
            let _ = child.wait();
            return (String::new(), String::new(), None);
        }
        std::thread::sleep(std::time::Duration::from_millis(20));
    };
    let said = reader.join().expect("its stdout");
    let errs = err_reader.join().expect("its stderr");
    (
        String::from_utf8_lossy(&said).into_owned(),
        String::from_utf8_lossy(&errs).into_owned(),
        code,
    )
}

/// What `elya check` prints for `text` at `path`: its diagnostics rendered,
/// its modules read beside it as the CLI reads them.
fn rendered(path: &Path, text: &str) -> String {
    let dir = path.parent().expect("a directory").to_path_buf();
    let mut read = |module: &str| {
        let file = PathBuf::from(slashed(&dir)).join(format!("{module}.elya"));
        std::fs::read_to_string(&file)
            .ok()
            .map(|t| (file.display().to_string(), t))
    };
    let (_, diags, sources) = elya::front_end_with(&slashed(path), text, &mut read);
    elya::diag::render(&diags, &sources)
}

fn switch() {
    let root = parse_support::root();
    let scratch = parse_support::Scratch::new("native-switch");
    let dir = scratch.path();
    // Stage 1: the Rust compiler builds the driver.
    let source = root.join("selfhost/elya.elya");
    let text = std::fs::read_to_string(&source).expect("the driver");
    let (module, diagnostics, sources) =
        elya::front_end_with("selfhost/elya.elya", &text, &mut check_support::reader);
    assert!(
        diagnostics.is_empty(),
        "driver: {}",
        elya::diag::render(&diagnostics, &sources)
    );
    let (_, table) = elya::types::infer_typed_table(&elya::Session::new(), &module);
    let core = elya::core::lower_module(&module, &table).expect("lowers");
    let stage1 = exe(dir, "elya1");
    elya_codegen::compile_module(&core, &dir.join("elya1.o")).expect("compiles");
    elya_codegen::link(&dir.join("elya1.o"), &stage1).expect("links");
    // Stages 2 and 3: the driver built by itself, twice.
    let stage2 = exe(dir, "elya2");
    let (built, out) = stage_build(&root, &stage1, &source, &stage2);
    assert!(built, "stage 1 does not build the driver: {out}");
    let stage3 = exe(dir, "elya3");
    let (built, out) = stage_build(&root, &stage2, &source, &stage3);
    assert!(built, "stage 2 does not build the driver: {out}");
    let ir2 = std::fs::read(format!("{}.ll", stage2.display())).expect("stage 2's IR");
    let ir3 = std::fs::read(format!("{}.ll", stage3.display())).expect("stage 3's IR");
    assert!(
        ir2 == ir3,
        "stages 2 and 3 write different IR: no fixed point"
    );
    // A program the front end rejects is not built: its diagnostics rendered
    // as `elya check` renders them (spec 2026-12-06-elya-renderer-in-elya
    // R3), or with `--dump` in the dump form, nothing written (the back end
    // alone would emit each of these).
    for (code, bad) in [
        ("E0400", "pub fn main() -> Int { 1 + \"a\" }\n"),
        ("E0430", "type T { A, B }\nfn f(t: T) -> Int { match t { A -> 1 } }\npub fn main() -> Int { f(B) }\n"),
        ("E0428", "pub fn main() -> Int { let a = array.new()\n let b = array.push(a, 1)\n let c = array.push(a, 2)\n array.length(b) + array.length(c) }\n"),
        ("E0436", "fn g(x: Int) -> Int { x }\npub fn main() -> Bool { g == g }\n"),
        // Exhaustiveness's error before the affine pass's, Rust's order.
        ("E0430", "type T { A, B }\nfn f(t: T) -> Int { match t { A -> 1 } }\npub fn main() -> Int { let a = array.new()\n let b = array.push(a, 1)\n let c = array.push(a, 2)\n array.length(b) + array.length(c) + f(B) }\n"),
    ] {
        let src = dir.join(format!("{code}.elya"));
        std::fs::write(&src, bad).expect("write a rejected program");
        let out_exe = exe(dir, code);
        let (built, said) = stage_build(&root, &stage2, &src, &out_exe);
        assert!(!built, "stage 2 built a program with {code}");
        assert_eq!(said, rendered(&src, bad), "stage 2 on a program with {code}");
        let o = Command::new(&stage2)
            .current_dir(&root)
            .args(["build", &slashed(&src), "-o", &slashed(&out_exe), "--dump"])
            .output()
            .expect("run a stage");
        let said = String::from_utf8_lossy(&o.stderr);
        assert!(
            o.status.code() == Some(1) && said.starts_with(&format!("error {code} ")),
            "stage 2 --dump on a program with {code}: {said}"
        );
    }
    // A module's error, named by its file as the CLI names it, and a warning
    // on a program that builds, rendered before `built`.
    let two = dir.join("two");
    std::fs::create_dir_all(&two).expect("a directory");
    let main_text = "import util\npub fn main() -> Int { util.g(1) }\n";
    std::fs::write(two.join("main.elya"), main_text).expect("write");
    std::fs::write(
        two.join("util.elya"),
        "pub fn g(x: Int) -> Int { x <> \"a\" }\n",
    )
    .expect("write");
    let (built, said) = stage_build(&root, &stage2, &two.join("main.elya"), &exe(&two, "main"));
    assert!(!built);
    assert_eq!(
        said,
        rendered(&two.join("main.elya"), main_text),
        "a module's error"
    );
    // The program's path spelled as the CLI's reader sees it (`parent`
    // drops a trailing `/.` and repeated `/`): from its own directory by a
    // bare name, and from above it.
    for (cwd, arg) in [
        (two.as_path(), "main.elya"),
        (dir, "two/./main.elya"),
        (dir, "two//main.elya"),
        (dir, "./two/main.elya"),
    ] {
        let o = Command::new(&stage2)
            .current_dir(cwd)
            .args([
                "build",
                arg,
                "--runtime",
                &slashed(&root.join("crates/codegen/src")),
                "--std",
                &slashed(&root.join("src/std")),
            ])
            .output()
            .expect("run a stage");
        let parent = Path::new(arg).parent().expect("a parent").to_path_buf();
        let (_, diags, sources) = elya::front_end_with(arg, main_text, &mut |m: &str| {
            let file = parent.join(format!("{m}.elya"));
            std::fs::read_to_string(cwd.join(&file))
                .ok()
                .map(|t| (file.display().to_string(), t))
        });
        assert_eq!(
            String::from_utf8_lossy(&o.stderr),
            elya::diag::render(&diags, &sources),
            "a module's error, the program given as {arg}"
        );
    }
    let warned = "type T { A, B }\nfn f(t: T) -> Int { match t { A -> 1  B -> 2  _ -> 3 } }\npub fn main() -> Int { f(B) }\n";
    let src = dir.join("warned.elya");
    std::fs::write(&src, warned).expect("write");
    let out_exe = exe(dir, "warned");
    let (built, said) = stage_build(&root, &stage2, &src, &out_exe);
    assert!(built, "a warning stops nothing: {said}");
    // (`stage_build` gives stdout, `built`, then stderr, the warning.)
    assert_eq!(
        said,
        format!("built {}\n{}", slashed(&out_exe), rendered(&src, warned)),
        "a warning on a program that builds"
    );
    // `run` shows a built program's warnings after its output, as Rust's
    // `elya run` does when the program ends with 0.
    let printed = "type T { A, B }\nfn f(t: T) -> Int { match t { A -> 1  B -> 2  _ -> 3 } }\npub fn main() / {IO} -> Int { io.println(\"hi\")\n f(B) - 2 }\n";
    let src = dir.join("printed.elya");
    std::fs::write(&src, printed).expect("write");
    let (built, _) = stage_build(&root, &stage2, &src, &exe(dir, "printed-built"));
    assert!(built);
    let alone = Command::new(exe(dir, "printed-built"))
        .output()
        .expect("run");
    let got = Command::new(&stage2)
        .current_dir(&root)
        .args([
            "run",
            &slashed(&src),
            "--runtime",
            &slashed(&root.join("crates/codegen/src")),
            "--std",
            &slashed(&root.join("src/std")),
        ])
        .output()
        .expect("run a stage");
    assert_eq!(got.status.code(), Some(0));
    assert_eq!(
        String::from_utf8_lossy(&got.stdout),
        String::from_utf8_lossy(&alone.stdout),
        "run's stdout is the program's"
    );
    assert_eq!(
        String::from_utf8_lossy(&got.stderr),
        format!(
            "{}{}",
            String::from_utf8_lossy(&alone.stderr),
            rendered(&src, printed)
        ),
        "run's warnings after the program's own stderr"
    );
    // Every program of the corpus the front end rejects: stage 2 says what
    // `elya check` says, byte for byte.
    let corpus = parse_support::corpus(&root);
    let cases = dir.join("corpus");
    std::fs::create_dir_all(&cases).expect("a directory");
    let mut compared = 0;
    for (i, case) in corpus.cases.iter().enumerate() {
        let src = cases.join(format!("c{i}.elya"));
        let (_, diags, _) = elya::front_end_with(&slashed(&src), &case.text, &mut |_| None);
        if !diags
            .iter()
            .any(|d| d.severity == elya::diag::Severity::Error)
        {
            continue;
        }
        std::fs::write(&src, &case.text).expect("write a case");
        let (built, said) = stage_build(&root, &stage2, &src, &exe(&cases, &format!("c{i}")));
        assert!(!built, "{}: built", case.name);
        let want = rendered(&src, &case.text);
        if said != want {
            parse_support::assert_dump(&case.name, &said, &want);
        }
        compared += 1;
    }
    println!("stage 2 renders the diagnostics of {compared} programs as Rust does");
    // Measured 2026-12-07: 454.
    assert!(
        compared >= 454,
        "the corpus's rejected programs ({compared})"
    );
    // The golden programs (spec 2026-12-08-elya-the-golden-programs O2, O4):
    // stage 2's `run`, from the program's own directory, says what each
    // expects (its stdout; on stderr its diagnostics, after a run-time
    // failure followed by the failure's message) and ends with its status.
    // Where there is a shell, by scripts/golden.sh, the runner that needs no
    // Rust; on Windows, here.
    if cfg!(windows) {
        let gold = dir.join("golden");
        std::fs::create_dir_all(&gold).expect("a directory");
        // Every program, those the Rust back end cannot build too.
        let work: Vec<_> = golden::programs(&root);
        let total = work.len();
        let known = std::sync::Arc::new(golden::not_selfhosted(&root));
        let work = std::sync::Arc::new(std::sync::Mutex::new(work));
        let failures = std::sync::Arc::new(std::sync::Mutex::new(Vec::new()));
        let workers: Vec<_> = (0..4)
            .map(|_| {
                let (work, failures, known) = (work.clone(), failures.clone(), known.clone());
                let (gold, stage2, root) = (gold.clone(), stage2.clone(), root.clone());
                std::thread::spawn(move || loop {
                    let Some((name, text, want)) = work.lock().unwrap().pop() else {
                        break;
                    };
                    std::fs::write(gold.join(&name), &text).expect("write a program");
                    let o = Command::new(&stage2)
                        .current_dir(&gold)
                        .stdin(std::process::Stdio::null())
                        .args([
                            "run",
                            &name,
                            "--runtime",
                            &slashed(&root.join("crates/codegen/src")),
                            "--std",
                            &slashed(&root.join("src/std")),
                        ])
                        .stdout(std::process::Stdio::piped())
                        .stderr(std::process::Stdio::piped())
                        .spawn()
                        .expect("run stage 2");
                    let (said, errs, code) = limited(o);
                    let rejected = want.status == 1
                        && want.stdout.is_empty()
                        && want.diagnostics.contains("Error");
                    let err_ok = errs == want.diagnostics
                        || (want.status == 1 && !rejected && errs.starts_with(&want.diagnostics));
                    let agrees = said == want.stdout && err_ok && code == Some(want.status);
                    if known.contains(&name) {
                        if agrees {
                            failures
                                .lock()
                                .unwrap()
                                .push(format!("{name}: agrees: take it off NOT_SELFHOSTED"));
                        }
                    } else if !agrees {
                        failures.lock().unwrap().push(format!(
                            "{name}: status {:?} (want {}), said {said:?} (want {:?}), stderr {errs:?} (want {:?})",
                            code, want.status, want.stdout, want.diagnostics
                        ));
                    }
                })
            })
            .collect();
        for w in workers {
            w.join().expect("a worker");
        }
        let failures = failures.lock().unwrap();
        assert!(failures.is_empty(), "{}", failures.join("\n"));
        println!("stage 2 runs {total} golden programs as they expect");
        // Measured: 568 (O1), 1,013 and 1,809 (O3), 1,832 (every program).
        assert!(total >= 1_832, "the golden programs ({total})");
    } else {
        let o = Command::new("sh")
            .current_dir(&root)
            .args([
                "scripts/golden.sh",
                &slashed(&stage2),
                "--runtime",
                "crates/codegen/src",
                "--std",
                "src/std",
            ])
            .output()
            .expect("run scripts/golden.sh");
        let said = String::from_utf8_lossy(&o.stdout);
        assert!(
            o.status.success(),
            "scripts/golden.sh with stage 2:\n{said}"
        );
        let agree: usize = said
            .lines()
            .last()
            .and_then(|l| l.strip_prefix("golden: "))
            .and_then(|l| l.split(' ').next())
            .and_then(|n| n.parse().ok())
            .expect("the runner's count");
        println!("stage 2 runs {agree} golden programs as they expect");
        // Measured: 568 (O1), 1,011 and 1,786 (O3; 23 in NOT_SELFHOSTED), 1,824
        // (none in NOT_SELFHOSTED since the last limits), 1,826 (every
        // program run: two of NOT_NATIVE agree, six are in NOT_SELFHOSTED).
        assert!(agree >= 1_826, "the golden programs ({agree})");
    }
    // An unpacked release (spec 2026-12-11-elya-the-seed S1, E4): stage 2 as
    // `bin/elya`, the runtime and the standard library in `lib/`, run with
    // no flags from a directory that has neither, finds them beside itself.
    // Without `lib/` it does not: the lookup is what found them.
    let pkg = dir.join("pkg");
    let bin = pkg.join("bin");
    std::fs::create_dir_all(&bin).expect("a directory");
    let elya = exe(&bin, "elya");
    std::fs::copy(&stage2, &elya).expect("copy stage 2");
    let away = dir.join("away");
    std::fs::create_dir_all(&away).expect("a directory");
    std::fs::write(
        away.join("hello.elya"),
        "pub fn main() / {IO} { io.println(\"hello\") }\n",
    )
    .expect("write a program");
    let unpacked = |want: Option<i32>, said: &str| {
        let o = Command::new(&elya)
            .current_dir(&away)
            .args(["run", "hello.elya"])
            .output()
            .expect("run the unpacked compiler");
        assert_eq!(
            o.status.code(),
            want,
            "{}{}",
            String::from_utf8_lossy(&o.stdout),
            String::from_utf8_lossy(&o.stderr)
        );
        assert!(String::from_utf8_lossy(&o.stdout).starts_with(said));
    };
    unpacked(Some(1), "");
    copy_tree(&root.join("crates/codegen/src"), &pkg.join("lib/runtime"));
    copy_tree(&root.join("src/std"), &pkg.join("lib/std"));
    unpacked(Some(0), "hello\n");
    // Record and replay (spec 2026-12-12-elya-driver-parity P2): `run
    // --record` writes the trace (the one Rust's evaluator writes: the file
    // checked here by hand, as `elya run --record` gives it),
    // and `run --replay` runs from it with no arguments of its own, the
    // answers the trace's; `--` after `--replay` is a usage error.
    let traced = "pub fn main() / {IO} -> Int {\n  io.println(io.arg(0))\n  io.println(if io.file_exists(\"gone.txt\") { \"yes\" } else { \"no\" })\n  0\n}\n";
    std::fs::write(away.join("traced.elya"), traced).expect("write a program");
    let o = Command::new(&elya)
        .current_dir(&away)
        .args(["run", "--record", "t.trace", "traced.elya", "--", "hi"])
        .output()
        .expect("record");
    assert_eq!(
        o.status.code(),
        Some(0),
        "{}",
        String::from_utf8_lossy(&o.stderr)
    );
    assert_eq!(String::from_utf8_lossy(&o.stdout), "hi\nno\n0\n");
    let trace = std::fs::read_to_string(away.join("t.trace")).expect("the trace");
    assert_eq!(
        trace, "elya trace 1\nio.arg(0) = \"hi\"\nio.file_exists(\"gone.txt\") = False\n",
        "the recorded trace"
    );
    std::fs::write(away.join("gone.txt"), "here now").expect("write");
    let o = Command::new(&elya)
        .current_dir(&away)
        .args(["run", "--replay", "t.trace", "traced.elya"])
        .output()
        .expect("replay");
    assert_eq!(
        o.status.code(),
        Some(0),
        "{}",
        String::from_utf8_lossy(&o.stderr)
    );
    assert_eq!(
        String::from_utf8_lossy(&o.stdout),
        "hi\nno\n0\n",
        "the replay"
    );
    let o = Command::new(&elya)
        .current_dir(&away)
        .args(["run", "--replay", "t.trace", "traced.elya", "--", "x"])
        .output()
        .expect("replay with arguments");
    assert_eq!(o.status.code(), Some(2));
    // Elya built from a seed with no Rust (spec 2026-12-11-elya-the-seed S5):
    // scripts/bootstrap.sh, given that unpacked stage 2 as the seed, builds
    // three stages and checks their fixed point; its stage 2 writes the IR
    // this test's did, and the release it lays out runs a program with no
    // flags. A directory with no compiler in it is not a seed, nor is the
    // release the run would replace.
    #[cfg(unix)]
    {
        let script = root.join("scripts/bootstrap.sh");
        let boot = dir.join("boot");
        let o = Command::new("sh")
            .arg(&script)
            .arg(&pkg)
            .arg(&boot)
            .output()
            .expect("run the bootstrap");
        assert!(
            o.status.success(),
            "the bootstrap fails: {}{}",
            String::from_utf8_lossy(&o.stdout),
            String::from_utf8_lossy(&o.stderr)
        );
        let ir = std::fs::read(boot.join("stage2.ll")).expect("the bootstrap's stage 2 IR");
        assert!(
            ir == ir2,
            "the bootstrap's stage 2 writes other IR than this test's"
        );
        let o = Command::new(boot.join("elya/bin/elya"))
            .current_dir(&away)
            .args(["run", "hello.elya"])
            .output()
            .expect("run the bootstrapped compiler");
        assert_eq!(
            o.status.code(),
            Some(0),
            "the bootstrapped release does not run"
        );
        assert!(String::from_utf8_lossy(&o.stdout).starts_with("hello\n"));
        let o = Command::new("sh")
            .arg(&script)
            .arg(&away)
            .arg(dir.join("boot-none"))
            .output()
            .expect("run the bootstrap");
        assert_eq!(o.status.code(), Some(1), "a seed with no compiler is taken");
        // Nor is a seed inside the release the run would replace.
        let o = Command::new("sh")
            .arg(&script)
            .arg(boot.join("elya"))
            .arg(&boot)
            .output()
            .expect("run the bootstrap");
        assert_eq!(
            o.status.code(),
            Some(1),
            "a seed the run would delete is taken"
        );
        assert!(boot.join("elya/bin/elya").exists(), "the seed was deleted");
    }
    // Each stage builds the examples as the Rust compiler does, or refuses one
    // by name.
    let mut examples: Vec<_> = std::fs::read_dir(root.join("examples"))
        .expect("examples")
        .map(|e| e.expect("an entry").path())
        .filter(|p| p.extension().is_some_and(|x| x == "elya"))
        .collect();
    examples.sort();
    let mut agreed = 0;
    let mut ran = 0;
    for example in &examples {
        let name = example.file_stem().unwrap().to_string_lossy().to_string();
        let rust_text = std::fs::read_to_string(example).expect("an example");
        let (m, d, _) =
            elya::front_end_with(&example.display().to_string(), &rust_text, &mut |_| None);
        if d.iter().any(|x| x.severity == elya::diag::Severity::Error) {
            continue;
        }
        let (_, t) = elya::types::infer_typed_table(&elya::Session::new(), &m);
        let rust_exe = exe(dir, &format!("{name}-rust"));
        let c = elya::core::lower_module(&m, &t).expect("lowers");
        elya_codegen::compile_module(&c, &dir.join(format!("{name}-rust.o"))).expect("compiles");
        elya_codegen::link(&dir.join(format!("{name}-rust.o")), &rust_exe).expect("links");
        let want = Command::new(&rust_exe).output().expect("run");
        for (stage, compiler) in [("2", &stage2), ("3", &stage3)] {
            let out_exe = exe(dir, &format!("{name}-stage{stage}"));
            let (built, said) = stage_build(&root, compiler, example, &out_exe);
            if !built {
                assert!(
                    said.contains("unsupported"),
                    "stage {stage} on {name}: neither built nor refused by name: {said}"
                );
                continue;
            }
            let got = Command::new(&out_exe).output().expect("run");
            assert_eq!(
                (got.stdout.clone(), got.stderr.clone(), got.status.code()),
                (want.stdout.clone(), want.stderr.clone(), want.status.code()),
                "stage {stage} on {name}"
            );
            agreed += 1;
        }
        // `run` (spec 2026-11-28-elya-retiring-rust T2, decided 2026-12-06):
        // stage 2 builds the example quietly beside it (a copy in the scratch
        // directory) and runs it, ending with its status: what the built
        // program prints, and nothing of its own.
        if exe(dir, &format!("{name}-stage2")).exists() {
            let copy = dir.join(format!("{name}-run.elya"));
            std::fs::write(&copy, &rust_text).expect("copy an example");
            let got = Command::new(&stage2)
                .current_dir(&root)
                .arg("run")
                .arg(slashed(&copy))
                .arg("--runtime")
                .arg(slashed(&root.join("crates/codegen/src")))
                .arg("--std")
                .arg(slashed(&root.join("src/std")))
                .output()
                .expect("run an example");
            assert_eq!(
                (got.stdout.clone(), got.stderr.clone(), got.status.code()),
                (want.stdout.clone(), want.stderr.clone(), want.status.code()),
                "stage 2's run on {name}"
            );
            ran += 1;
        }
    }
    println!("the fixed point holds; {agreed} builds of the examples agree, {ran} runs");
    assert!(ran >= 3, "stage 2 runs the examples it builds ({ran})");
    assert!(
        agreed >= 6,
        "the examples built by stages 2 and 3 ({agreed})"
    );
}
