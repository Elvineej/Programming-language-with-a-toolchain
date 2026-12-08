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
/// status. A failure's message (on stderr) is not part of it. (`io.exit(0)`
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
            diagnostics: String::new(),
        };
    }
    match (o.error, o.line) {
        (None, Some(Ok(line))) => Expect {
            status: 0,
            stdout: format!("{}{line}\n", o.output),
            diagnostics: elya::warnings_with(name, text, &mut |_| None).unwrap_or_default(),
        },
        _ => Expect {
            status: 1,
            stdout: o.output,
            diagnostics: String::new(),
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

fn snapshot(root: &Path) {
    let corpus = parse_support::corpus(root);
    let dir = golden::dir(root);
    std::fs::create_dir_all(&dir).expect("tests/golden");
    for case in &corpus.cases {
        let Some(name) = file_name(&case.name) else {
            continue;
        };
        if golden::NOT_DETERMINISTIC.contains(&name.as_str()) {
            continue;
        }
        let (_, diags, _) = elya::front_end_with(&name, &case.text, &mut |_| None);
        let rejected = diags
            .iter()
            .any(|d| d.severity == elya::diag::Severity::Error);
        if rejected || (case.text.contains("pub fn main") && !golden::host_bound(&case.text)) {
            let path = dir.join(&name);
            assert!(
                !path.exists()
                    || std::fs::read_to_string(&path).ok().as_deref() == Some(&case.text),
                "two programs named {name}"
            );
            std::fs::write(path, &case.text).expect("write a program");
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
    // Measured 2026-12-08 (O1): 570; the set only grows (O3).
    assert!(names.len() >= 570, "the golden programs ({})", names.len());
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
