// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The golden programs (spec 2026-12-08-elya-the-golden-programs O2) built by
//! the Rust back end: every one the front end accepts prints its expected
//! stdout and ends with its expected status. The ones it cannot build are
//! `tests/golden/NOT_NATIVE`, a list that only shrinks: each must still fail to build.

#[allow(dead_code)]
#[path = "../../../tests/support/golden.rs"]
mod golden;

use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::sync::{Arc, Mutex};

fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../..")
        .canonicalize()
        .expect("the repository")
}

/// The program built and run, or why it was not built.
fn build_and_run(name: &str, text: &str, dir: &Path) -> Result<(String, String, i32), String> {
    let (module, diags, _) = elya::front_end_with(name, text, &mut |_| None);
    if diags
        .iter()
        .any(|d| d.severity == elya::diag::Severity::Error)
    {
        return Err("rejected".to_string());
    }
    let (_, table) = elya::types::infer_typed_table(&elya::Session::new(), &module);
    let core = elya::core::lower_module(&module, &table).map_err(|e| format!("{e:?}"))?;
    let stem = name.trim_end_matches(".elya");
    let obj = dir.join(format!("{stem}.o"));
    let exe = dir.join(format!("{stem}{}", std::env::consts::EXE_SUFFIX));
    elya_codegen::compile_module(&core, &obj).map_err(|e| format!("{e}"))?;
    elya_codegen::link(&obj, &exe).map_err(|e| format!("{e}"))?;
    let o = Command::new(&exe)
        .current_dir(dir)
        .stdin(Stdio::null())
        .output()
        .expect("run a golden program");
    Ok((
        String::from_utf8_lossy(&o.stdout).into_owned(),
        String::from_utf8_lossy(&o.stderr).into_owned(),
        o.status.code().unwrap_or(-1),
    ))
}

#[test]
fn the_golden_programs_built_natively_agree() {
    let root = root();
    let dir = std::env::temp_dir().join(format!("elya-golden-{}", std::process::id()));
    let _ = std::fs::remove_dir_all(&dir);
    std::fs::create_dir_all(&dir).expect("a directory");
    let work: Vec<_> = golden::programs(&root)
        .into_iter()
        // The ones the front end accepts, by their expectations (checked
        // against the evaluator by tests/golden.rs), so no deep program is
        // read on this thread's stack.
        .filter(|(_, _, want)| {
            !(want.status == 1 && want.stdout.is_empty() && !want.diagnostics.is_empty())
        })
        .collect();
    let total = work.len();
    let not_native = Arc::new(golden::not_native(&root));
    let work = Arc::new(Mutex::new(work));
    let failures = Arc::new(Mutex::new(Vec::new()));
    let threads: Vec<_> = (0..4)
        .map(|_| {
            let (work, failures, dir) = (work.clone(), failures.clone(), dir.clone());
            let not_native = not_native.clone();
            std::thread::Builder::new()
                .stack_size(256 << 20)
                .spawn(move || loop {
                    let Some((name, text, want)) = work.lock().unwrap().pop() else {
                        break;
                    };
                    let listed = not_native.contains(&name);
                    let why = match (build_and_run(&name, &text, &dir), listed) {
                        (Ok(_), true) => Some("builds: take it off NOT_NATIVE".to_string()),
                        (Err(_), true) => None,
                        (Err(e), false) => Some(format!("not built: {e}")),
                        (Ok((stdout, stderr, status)), false) => {
                            // The program's stderr (spec 2026-12-12-elya-stderr
                            // E5): on a normal end what begins the expected
                            // diagnostics (the warnings that follow are the
                            // driver's); otherwise the diagnostics then, after a
                            // failure, its message.
                            let err_ok = if status == 0 {
                                want.diagnostics.starts_with(&stderr)
                            } else {
                                stderr.starts_with(&want.diagnostics)
                            };
                            (stdout != want.stdout || status != want.status || !err_ok).then(|| {
                                format!(
                                    "status {status} (want {}), stdout {stdout:?} (want {:?}), stderr {stderr:?} (want {:?})",
                                    want.status, want.stdout, want.diagnostics
                                )
                            })
                        }
                    };
                    if let Some(why) = why {
                        failures.lock().unwrap().push(format!("{name}: {why}"));
                    }
                })
                .expect("a thread")
        })
        .collect();
    for t in threads {
        t.join().expect("a worker");
    }
    let failures = failures.lock().unwrap();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
    println!("{total} golden programs built natively agree");
    // Measured: 220 (O1), 649 and 1,189 (O3), eight of them NOT_NATIVE.
    assert!(
        total >= 1_204,
        "the golden programs the front end accepts ({total})"
    );
    let _ = std::fs::remove_dir_all(&dir);
}
