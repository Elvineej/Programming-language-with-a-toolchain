// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The golden programs (spec 2026-12-08-elya-the-golden-programs O1, O2):
//! every program in `tests/golden/` has the expectation the evaluator gives,
//! as the driver in Elya's `elya run` would show it. `ELYA_WRITE_GOLDEN=1`
//! writes the expectations of programs that have none, and with
//! `ELYA_GOLDEN_SNAPSHOT=1` first takes the corpus's programs from the tests'
//! Rust sources into the directory.

#[allow(dead_code)]
#[path = "support/golden.rs"]
mod golden;
#[path = "support/selfhost_parse.rs"]
mod parse_support;

use golden::Expect;
use std::path::Path;

/// What `elya run` (build and execute) gives for `text`, named `name`, with no
/// input and no arguments, as the evaluator computes it: a rejected program
/// its errors and status 1; a program that runs its output, then main's value
/// line as a native program prints it, then on a normal end its warnings; a
/// run-time failure or a value that is not data status 1; `io.exit` its
/// status. The diagnostics are what `elya run` writes on stderr: what the
/// program wrote there with `io.eprintln` (spec 2026-12-12-elya-stderr E5),
/// then on a normal end the warnings. A failure's own message is not part of
/// it. (`io.exit(0)`
/// after warnings: the driver in Elya prints them, as it cannot tell that end
/// from a normal one; no golden program does it.)
fn expected(name: &str, text: &str) -> Expect {
    let host = elya::eval::Host {
        args: Vec::new(),
        stdin: Some(Vec::new()),
    };
    let o = elya::run_source_outcome_host(name, text, &mut |_| None, host);
    if o.output.is_empty() && o.line.is_none() && o.status.is_none() {
        if let Some(rendered) = &o.error {
            let (_, diags, _) = elya::front_end_with(name, text, &mut |_| None);
            if diags
                .iter()
                .any(|d| d.severity == elya::diag::Severity::Error)
            {
                return Expect {
                    status: 1,
                    stdout: String::new(),
                    diagnostics: rendered.clone(),
                };
            }
        }
    }
    if let Some(status) = o.status {
        return Expect {
            status,
            stdout: o.output,
            diagnostics: o.errors,
        };
    }
    match (o.error, o.line) {
        (None, Some(Ok(line))) => Expect {
            status: 0,
            stdout: elya::with_line(&o.output, &line),
            diagnostics: format!(
                "{}{}",
                o.errors,
                elya::warnings_with(name, text, &mut |_| None).unwrap_or_default()
            ),
        },
        _ => Expect {
            status: 1,
            stdout: o.output,
            diagnostics: o.errors,
        },
    }
}

/// A corpus case's file name: where it was found, `tests/adt.rs:byte1234` as
/// `adt-1234.elya` (directories joined with `_`).
fn file_name(case: &str) -> Option<String> {
    let (path, byte) = case.split_once(":byte")?;
    let path = path.replace('\\', "/");
    let stem = path.strip_suffix(".rs")?;
    let stem = stem.strip_prefix("tests/").unwrap_or(stem);
    Some(format!("{}-{byte}.elya", stem.replace('/', "_")))
}

/// The programs in `crates/codegen/tests/*.rs` (O3: the corpus reads only
/// `tests/`): each string literal that parses cleanly into declarations and
/// has a `main`, as (where it was found, text).
fn codegen_programs(root: &Path) -> Vec<(String, String)> {
    let mut paths: Vec<_> = std::fs::read_dir(root.join("crates/codegen/tests"))
        .expect("crates/codegen/tests")
        .map(|e| e.expect("an entry").path())
        .filter(|p| p.extension().is_some_and(|x| x == "rs"))
        .collect();
    paths.sort();
    let mut out = Vec::new();
    for path in paths {
        let rust = std::fs::read_to_string(&path).expect("a Rust test");
        let file = path.file_name().unwrap().to_string_lossy().into_owned();
        for (offset, text) in parse_support::rust_strings(&rust) {
            if !text.contains("pub fn main") {
                continue;
            }
            let (module, diags) = elya::parse::parse_module(&elya::Session::new(), &text);
            if diags.is_empty() && !module.decls.is_empty() {
                out.push((format!("tests/codegen/{file}:byte{offset}"), text));
            }
        }
    }
    out
}

/// Whether the literal found at `case` (`<path>:byte<n>`) is the template of
/// a `format!`: its placeholders are filled by Rust, so it is not a program.
fn in_format(root: &Path, case: &str) -> bool {
    let Some((path, byte)) = case.split_once(":byte") else {
        return false;
    };
    let path = path.replace('\\', "/");
    let path = match path.strip_prefix("tests/codegen/") {
        Some(file) => root.join("crates/codegen/tests").join(file),
        None => root.join(&path),
    };
    let (Ok(source), Ok(at)) = (std::fs::read(&path), byte.parse::<usize>()) else {
        return false;
    };
    let mut before = &source[..at.min(source.len())];
    while let [rest @ .., b'"' | b'#'] = before {
        before = rest;
    }
    if let [rest @ .., b'r'] = before {
        before = rest;
    }
    while let [rest @ .., b' ' | b'\n' | b'\r' | b'\t'] = before {
        before = rest;
    }
    before.ends_with(b"format!(")
}

fn snapshot(root: &Path) {
    let corpus = parse_support::corpus(root);
    let dir = golden::dir(root);
    std::fs::create_dir_all(&dir).expect("tests/golden");
    // Programs already in the set, by text: a program is taken once.
    let mut seen: std::collections::BTreeSet<String> = std::fs::read_dir(&dir)
        .expect("tests/golden")
        .map(|e| e.expect("an entry").path())
        .filter(|p| p.extension().is_some_and(|x| x == "elya"))
        .map(|p| std::fs::read_to_string(p).expect("a program"))
        .collect();
    let from_codegen = codegen_programs(root);
    let cases = corpus
        .cases
        .iter()
        .map(|c| (c.name.clone(), c.text.clone()))
        .chain(from_codegen);
    for (case_name, text) in cases {
        let Some(name) = file_name(&case_name) else {
            continue;
        };
        if golden::NOT_DETERMINISTIC.contains(&name.as_str()) || in_format(root, &case_name) {
            continue;
        }
        let (_, diags, _) = elya::front_end_with(&name, &text, &mut |_| None);
        let rejected = diags
            .iter()
            .any(|d| d.severity == elya::diag::Severity::Error);
        if rejected || (text.contains("pub fn main") && !golden::host_bound(&text)) {
            let path = dir.join(&name);
            assert!(
                !path.exists() || std::fs::read_to_string(&path).ok().as_deref() == Some(&text),
                "two programs named {name}"
            );
            if !seen.insert(text.clone()) {
                continue;
            }
            std::fs::write(path, &text).expect("write a program");
        }
    }
    // The programs the tests build at run time (O3), captured by the
    // `golden-capture` feature and screened outside (each run twice by the
    // evaluator, within 10 seconds and the same both times): the directory
    // `ELYA_GOLDEN_CAPTURED` names, each named by its text's hash.
    let Some(captured) = std::env::var_os("ELYA_GOLDEN_CAPTURED") else {
        return;
    };
    let mut files: Vec<_> = std::fs::read_dir(&captured)
        .expect("the captured programs")
        .map(|e| e.expect("an entry").path())
        .filter(|p| p.extension().is_some_and(|x| x == "elya"))
        .collect();
    files.sort();
    for path in files {
        let text = std::fs::read_to_string(&path).expect("a captured program");
        let stem = path.file_stem().unwrap().to_string_lossy().into_owned();
        let name = format!("captured-{stem}.elya");
        if text.len() > 20_000 || seen.contains(&text) {
            continue;
        }
        let (_, diags, _) = elya::front_end_with(&name, &text, &mut |_| None);
        let rejected = diags
            .iter()
            .any(|d| d.severity == elya::diag::Severity::Error);
        // A module its test supplied is not here: such a program is not
        // the test's.
        if diags.iter().any(|d| d.code == "E0600") {
            continue;
        }
        if rejected || (text.contains("pub fn main") && !golden::host_bound(&text)) {
            seen.insert(text.clone());
            std::fs::write(dir.join(&name), &text).expect("write a program");
        }
    }
}

#[test]
fn the_golden_programs_agree_with_the_evaluator() {
    let root = Path::new(env!("CARGO_MANIFEST_DIR"));
    let write = std::env::var_os("ELYA_WRITE_GOLDEN").is_some();
    if write && std::env::var_os("ELYA_GOLDEN_SNAPSHOT").is_some() {
        snapshot(root);
    }
    let dir = golden::dir(root);
    let mut names: Vec<String> = std::fs::read_dir(&dir)
        .expect("tests/golden")
        .map(|e| {
            e.expect("an entry")
                .file_name()
                .to_string_lossy()
                .into_owned()
        })
        .filter(|n| n.ends_with(".elya"))
        .collect();
    names.sort();
    // Each listed program is one of the set, and a listed program is one the
    // front end accepts (O2, O3). The lists are each back end's own: a
    // program both refuse is in both.
    let (not_native, not_selfhosted) = (golden::not_native(root), golden::not_selfhosted(root));
    for n in not_native.iter().chain(&not_selfhosted) {
        assert!(names.contains(n), "{n} is listed but not a golden program");
    }
    // An expectation without its program is a program lost.
    for e in std::fs::read_dir(&dir).expect("tests/golden") {
        let n = e
            .expect("an entry")
            .file_name()
            .to_string_lossy()
            .into_owned();
        if let Some(stem) = n.strip_suffix(".expect") {
            assert!(
                names.contains(&format!("{stem}.elya")),
                "{n} without its program"
            );
        }
    }
    let (mut ran, mut rejected) = (0, 0);
    for name in &names {
        let text = std::fs::read_to_string(dir.join(name)).expect("a program");
        let path = dir.join(name.replace(".elya", ".expect"));
        // Deep programs, as `elya run` gives the evaluator: its own thread.
        let (n, t) = (name.clone(), text.clone());
        let want = std::thread::Builder::new()
            .stack_size(256 << 20)
            .spawn(move || expected(&n, &t))
            .expect("a thread")
            .join()
            .expect("the evaluator");
        if write && !path.exists() {
            std::fs::write(&path, want.write()).expect("write an expectation");
        }
        let got = Expect::read(&std::fs::read_to_string(&path).expect("an expectation"));
        assert_eq!(got, want, "{name}");
        let accepted =
            !(want.status == 1 && want.stdout.is_empty() && !want.diagnostics.is_empty());
        assert!(
            accepted || !(not_native.contains(name) || not_selfhosted.contains(name)),
            "{name} is listed, but the front end rejects it"
        );
        assert!(
            !(accepted && golden::host_bound(&text)),
            "{name} reaches the host: not a golden program"
        );
        if want.status == 1 && want.stdout.is_empty() && !want.diagnostics.is_empty() {
            rejected += 1;
        } else {
            ran += 1;
        }
    }
    println!(
        "{} golden programs: {ran} run, {rejected} rejected",
        names.len()
    );
    // Measured: 570 (O1), 1,017 with the codegen tests' programs, 1,817 with
    // the programs they build at run time (O3); the set only grows.
    assert!(
        names.len() >= 1_832,
        "the golden programs ({})",
        names.len()
    );
}

#[test]
fn a_golden_expectation_reads_what_it_wrote() {
    let e = Expect {
        status: 3,
        stdout: "a\nstatus 1 stdout 0 diagnostics 0\n".to_string(),
        diagnostics: "\x1b[31mé\n".to_string(),
    };
    assert_eq!(Expect::read(&e.write()), e);
}
