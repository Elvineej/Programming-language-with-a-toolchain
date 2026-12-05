// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The testing guide (`docs/guide/testing.md`, 2026-12-05; ChatGPT wrote it
//! to Claude's brief, checked here): every program the page shows is its
//! file in `docs/guide/testing/` byte for byte, and every example file is
//! shown; every program prints the output the page shows under it. The
//! host-trace example records and replays through the library: the trace,
//! the replayed output and the divergence's headline agree with the page;
//! the compiler-view example's schemes agree with the checker's dump.
//!
//! Negative controls (each reverted): U1, a changed output line in the page:
//! `every_program_prints_what_the_page_shows` fails. U2, a program edited in
//! its file only: `the_page_shows_each_file_as_it_is` fails. U3, the trace
//! shown changed: `the_recorded_trace_is_what_the_page_shows` fails. U4, the
//! scheme shown changed: `the_check_dump_shows_what_the_page_says` fails.

use std::path::{Path, PathBuf};

const EXAMPLES: &[&str] = &[
    "01_test_double.elya",
    "02_operation_log.elya",
    "03_replay_library.elya",
    "04_host_trace.elya",
    "05_fixed_clock.elya",
    "06_compiler_view.elya",
];

fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).to_path_buf()
}

fn page() -> String {
    std::fs::read_to_string(root().join("docs/guide/testing.md")).expect("the page")
}

fn examples_dir() -> PathBuf {
    root().join("docs/guide/testing")
}

/// One numbered example: its file, the program and output as shown, and its
/// section of the page (which may show a trace or a dump too).
#[derive(Debug)]
struct Example {
    name: String,
    program: String,
    output: String,
    section: String,
}

impl Example {
    fn source(&self) -> String {
        std::fs::read_to_string(examples_dir().join(&self.name)).expect(&self.name)
    }
}

/// The text of the fenced block right after `marker`, up to its fence.
fn block_after(text: &str, marker: &str) -> Option<String> {
    let (_, after) = text.split_once(marker)?;
    let end = after.find("```").expect("a block's closing fence");
    Some(after[..end].to_string())
}

/// The numbered examples in order: one linked program a section, and the
/// output of its ordinary run.
fn shown() -> Vec<Example> {
    let page = page();
    let mut found = Vec::new();
    for section in page.split("\n## ").skip(1) {
        let heading = section.lines().next().expect("a section heading");
        // Further reading is not a numbered example.
        let Some((number, _)) = heading.split_once(". ") else {
            continue;
        };
        let Ok(number) = number.parse::<usize>() else {
            continue;
        };
        assert_eq!(number, found.len() + 1, "consecutive example numbers");
        let (_, after) = section
            .split_once("](testing/")
            .expect("the program's link");
        let end = after.find(')').expect("the link's end");
        let name = &after[..end];
        assert!(name.ends_with(".elya"), "{name}");
        let code = after[end + 1..]
            .strip_prefix("\n\n```elya\n")
            .expect("the linked program's code block");
        let end = code.find("```").expect("the program's end");
        let program = code[..end].to_string();
        let rest = &code[end + 3..];
        assert!(!rest.contains("](testing/"), "{name}: one program");
        let output = block_after(rest, "Output:\n\n```text\n").expect("the program's output");
        found.push(Example {
            name: name.to_string(),
            program,
            output,
            section: section.to_string(),
        });
    }
    assert_eq!(
        found.iter().map(|e| e.name.as_str()).collect::<Vec<_>>(),
        EXAMPLES
    );
    found
}

fn example(name: &str) -> Example {
    shown()
        .into_iter()
        .find(|e| e.name == name)
        .expect("the named example")
}

#[test]
fn the_page_shows_each_file_as_it_is() {
    let examples = shown();
    let mut documented = Vec::new();
    for example in &examples {
        assert_eq!(&example.source(), &example.program, "{}", example.name);
        documented.push(example.name.clone());
    }
    // And the other way: no example file missing from the page.
    let mut actual = Vec::new();
    for entry in std::fs::read_dir(examples_dir()).expect("the examples") {
        let path = entry.expect("a directory entry").path();
        if path.extension().and_then(|e| e.to_str()) == Some("elya") {
            let name = path.file_name().and_then(|n| n.to_str()).expect("a name");
            actual.push(name.to_string());
        }
    }
    documented.sort();
    actual.sort();
    assert_eq!(documented, actual, "every example file shown once");
}

#[test]
fn every_program_prints_what_the_page_shows() {
    let mut ran = 0;
    for example in shown() {
        let source = example.source();
        let checked = elya::check_source_with(&example.name, &source, &mut |_| None);
        assert!(checked.is_ok(), "{}: {:?}", example.name, checked.err());
        let o = elya::run_source_outcome_with(&example.name, &source, &mut |_| None);
        assert!(o.error.is_none(), "{}: {:?}", example.name, o.error);
        assert_eq!(o.output, example.output, "{}", example.name);
        ran += 1;
    }
    assert_eq!(ran, 6);
}

#[test]
fn the_recorded_trace_is_what_the_page_shows() {
    let example = example("04_host_trace.elya");
    let source = example.source();
    let want = block_after(&example.section, "Trace:\n\n```text\n").expect("the trace shown");
    let (trace, recorded) = elya::run_source_recording(&example.name, &source);
    let trace = trace.expect("a trace");
    let recorded = recorded.expect("the recording ran");
    assert_eq!(trace, want, "the trace shown");
    assert_eq!(recorded, example.output, "the recorded run's output");
    let replayed =
        elya::run_source_replaying(&example.name, &source, &trace).expect("the trace replays");
    assert_eq!(replayed, example.output, "the replayed run's output");
}

#[test]
fn replay_refuses_the_changed_trace_as_the_page_says() {
    let example = example("04_host_trace.elya");
    let source = example.source();
    let headline =
        block_after(&example.section, "Divergence:\n\n```text\n").expect("the divergence shown");
    let (trace, _) = elya::run_source_recording(&example.name, &source);
    let trace = trace.expect("a trace");
    // The change the page describes.
    assert!(trace.contains("time.sleep_ms(0) = Unit\n"));
    let changed = trace.replacen("time.sleep_ms(0) = Unit\n", "time.sleep_ms(1) = Unit\n", 1);
    let o = elya::replay_source(&example.name, &source, &changed);
    let err = o.error.expect("the changed trace must not replay");
    // The code and the words apart: the rendering colours the headline.
    let (code, words) = headline
        .trim_end()
        .strip_prefix('[')
        .and_then(|h| h.split_once("] Error: "))
        .expect("a headline");
    assert!(
        err.contains(code) && err.contains(words),
        "{headline}\n{err}"
    );
    assert_eq!(o.output, "", "nothing printed before the divergence");
}

#[test]
fn a_replay_takes_its_arguments_from_the_trace() {
    let example = example("04_host_trace.elya");
    let source = example.source();
    let host = elya::eval::Host {
        args: vec!["one".into(), "two".into()],
        stdin: None,
    };
    let (trace, recorded) = elya::record_source_host(&example.name, &source, &mut |_| None, host);
    let trace = trace.expect("a trace");
    assert!(recorded.error.is_none(), "{:?}", recorded.error);
    assert_eq!(recorded.output, "arguments: 2\n");
    let replayed = elya::run_source_replaying(&example.name, &source, &trace)
        .expect("the trace replays without arguments");
    assert_eq!(replayed, recorded.output);
    assert!(example
        .section
        .contains("Both runs now print `arguments: 2`."));
}

#[test]
fn the_check_dump_shows_what_the_page_says() {
    let example = example("06_compiler_view.elya");
    let source = example.source();
    let want = block_after(
        &example.section,
        "Check dump (first two lines):\n\n```text\n",
    )
    .expect("the dump shown");
    let (module, diags, _) = elya::front_end_with(&example.name, &source, &mut |_| None);
    assert!(diags.is_empty(), "{diags:?}");
    let dump = elya::check_dump::dump(&module);
    let first: String = dump.lines().take(2).map(|l| format!("{l}\n")).collect();
    assert_eq!(want.lines().count(), 2);
    assert_eq!(first, want, "the schemes shown");
}
