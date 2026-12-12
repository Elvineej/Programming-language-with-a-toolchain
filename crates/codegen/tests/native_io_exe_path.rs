// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! `io.exe_path()` natively (spec
//! `docs/superpowers/specs/2026-12-11-elya-the-seed-design.md` E1-E3): the
//! built program's own path, a copy's when it is copied, recorded, and a
//! replay answering the trace's.

use std::path::{Path, PathBuf};
use std::process::{Command, Output};

const PROGRAM: &str = "pub fn main() / {IO} { io.println(io.exe_path()) }\n";

fn temp_dir(tag: &str) -> PathBuf {
    let dir = std::env::temp_dir().join(format!("elya-nexe-{}-{tag}", std::process::id()));
    let _ = std::fs::remove_dir_all(&dir);
    std::fs::create_dir_all(&dir).expect("create temp dir");
    dir.canonicalize().expect("the temp dir's real path")
}

fn build(src: &str, dir: &Path) -> PathBuf {
    let (m, pd, _) = elya::front_end_with("t.elya", src, &mut |_| None);
    assert!(pd.is_empty(), "front end: {pd:?}");
    let (diags, table) = elya::types::infer_typed_table(&elya::Session::new(), &m);
    assert!(diags.is_empty(), "type errors: {diags:?}");
    let core = elya::core::lower_module(&m, &table).expect("lowers");
    let obj = dir.join("p.o");
    let exe = dir.join(format!("p{}", std::env::consts::EXE_SUFFIX));
    elya_codegen::compile_module(&core, &obj).expect("compile_module");
    elya_codegen::link(&obj, &exe).expect("link");
    exe
}

fn run(exe: &Path, env: &[(&str, &Path)]) -> Output {
    let mut c = Command::new(exe);
    c.env_remove("ELYA_RECORD").env_remove("ELYA_REPLAY");
    for (k, v) in env {
        c.env(k, v);
    }
    // A binary just written (the copy) can still be open for writing in a
    // child another test thread forked meanwhile: Linux then refuses to run
    // it ("Text file busy", ETXTBSY, 26; seen on CI at b099f4f) until that
    // child execs.
    let mut tries = 0;
    loop {
        match c.output() {
            Err(e) if cfg!(unix) && e.raw_os_error() == Some(26) && tries < 50 => {
                tries += 1;
                std::thread::sleep(std::time::Duration::from_millis(20));
            }
            r => return r.expect("run the binary"),
        }
    }
}

/// The path as the platform names it (Windows's `canonicalize` adds `\\?\`).
fn plain(p: &Path) -> String {
    let s = p.to_str().expect("a UTF-8 path").to_string();
    s.strip_prefix(r"\\?\").map(str::to_string).unwrap_or(s)
}

#[test]
fn io_exe_path_natively_names_the_program_and_its_copy() {
    let dir = temp_dir("answer");
    let exe = build(PROGRAM, &dir);
    let o = run(&exe, &[]);
    assert!(o.status.success(), "{}", String::from_utf8_lossy(&o.stderr));
    assert_eq!(
        String::from_utf8_lossy(&o.stdout),
        format!("{}\n", plain(&exe))
    );
    // Copied elsewhere, it names the copy: the answer is asked, not built in.
    let other = dir.join("elsewhere");
    std::fs::create_dir_all(&other).expect("a directory");
    let copy = other.join(exe.file_name().expect("a name"));
    std::fs::copy(&exe, &copy).expect("copy the program");
    let o = run(&copy, &[]);
    assert_eq!(
        String::from_utf8_lossy(&o.stdout),
        format!("{}\n", plain(&copy))
    );
}

#[test]
fn io_exe_path_natively_is_recorded_and_replayed() {
    let dir = temp_dir("replay");
    let exe = build(PROGRAM, &dir);
    let trace = dir.join("t.trace");
    let first = run(&exe, &[("ELYA_RECORD", &trace)]);
    assert!(first.status.success());
    let recorded = std::fs::read_to_string(&trace).expect("a trace");
    assert!(recorded.contains("io.exe_path() = \""), "{recorded}");
    let other = dir.join("other.trace");
    std::fs::write(
        &other,
        "elya trace 1\nio.exe_path() = \"/opt/elya/bin/elya\"\n",
    )
    .expect("write a trace");
    let again = run(&exe, &[("ELYA_REPLAY", &other)]);
    assert_eq!(
        String::from_utf8_lossy(&again.stdout),
        "/opt/elya/bin/elya\n"
    );
}
