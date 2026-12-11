// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! `io.exe_path()` in the evaluator (spec
//! `docs/superpowers/specs/2026-12-11-elya-the-seed-design.md` E1, E2): the
//! executable running the program, here the test's own, recorded and
//! replayed.

const PROGRAM: &str = "pub fn main() / {IO} { io.println(io.exe_path()) }\n";

fn here() -> String {
    std::env::current_exe()
        .expect("the test's executable")
        .to_str()
        .expect("a UTF-8 path")
        .to_string()
}

#[test]
fn io_exe_path_names_the_running_executable() {
    let o = elya::run_source_outcome("main.elya", PROGRAM);
    assert!(o.error.is_none(), "{:?}", o.error);
    assert_eq!(o.output, format!("{}\n", here()));
}

#[test]
fn io_exe_path_is_recorded_and_replayed() {
    let (trace, o) = elya::record_source("main.elya", PROGRAM);
    assert!(o.error.is_none(), "{:?}", o.error);
    let trace = trace.expect("a trace");
    assert!(trace.contains("io.exe_path() = \""), "{trace}");
    let r = elya::replay_source(
        "main.elya",
        PROGRAM,
        "elya trace 1\nio.exe_path() = \"/opt/elya/bin/elya\"\n",
    );
    assert_eq!((r.output.as_str(), r.error), ("/opt/elya/bin/elya\n", None));
}
