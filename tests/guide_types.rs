// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The types guide (`docs/guide/types.md`, 2026-12-05; ChatGPT wrote it to
//! Claude's brief, checked here): every program the page shows is its file
//! in `docs/guide/types/` byte for byte, and every file there is shown;
//! every runnable example prints the output the page shows under it; the
//! deliberately wrong ones fail with the errors the page names.
//!
//! Negative controls (each reverted): T1, a changed output line in the page:
//! `every_program_prints_what_the_page_shows` fails. T2, a program edited in
//! its file only: `the_page_shows_each_file_as_it_is` fails. T3, the E0430
//! error's words changed in the page: `the_wrong_programs_fail_as_the_page_says`
//! fails. T4, an extra example file: `the_page_shows_each_file_as_it_is` fails.

use std::path::{Path, PathBuf};

const EXAMPLES: &[&str] = &[
    "01_primitives.elya",
    "02_constructors.elya",
    "03_lists_and_maybe.elya",
    "04_non_exhaustive.elya",
    "05_list_recursion.elya",
    "06_closures.elya",
    "07_arrays.elya",
    "08_buffers.elya",
    "09_linear_error.elya",
];

const NON_EXHAUSTIVE: &str =
    "[E0430] Error: non-exhaustive match: `Cons(_, Cons(_, _))` is not covered";

const LINEAR_ERROR: &str = "[E0428] Error: affine value `b` used more than once";

fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).to_path_buf()
}

fn page() -> String {
    std::fs::read_to_string(root().join("docs/guide/types.md")).expect("the page")
}

fn examples_dir() -> PathBuf {
    root().join("docs/guide/types")
}

/// One numbered example: its file, the program the page shows, and either
/// the output it prints or the error it is refused with.
#[derive(Debug)]
struct Example {
    name: String,
    program: String,
    output: Option<String>,
    error: Option<String>,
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

/// The numbered examples in order, one program a section.
fn shown() -> Vec<Example> {
    let page = page();
    let mut examples = Vec::new();
    for section in page.split("\n## ").skip(1) {
        let heading = section.lines().next().expect("a section heading");
        // Further reading is not a numbered example.
        let Some((number, _)) = heading.split_once(". ") else {
            continue;
        };
        let Ok(number) = number.parse::<usize>() else {
            continue;
        };
        assert_eq!(number, examples.len() + 1, "consecutive example numbers");
        let (_, after) = section
            .split_once("](types/")
            .expect("a numbered example's file link");
        let end = after.find(')').expect("a file link's end");
        let name = &after[..end];
        assert!(name.ends_with(".elya") && !name.contains('/'), "{name}");
        // The file's block follows its link.
        let code = after[end + 1..]
            .strip_prefix("\n\n```elya\n")
            .expect("the linked file's code block");
        let end = code.find("```").expect("the program's end");
        let program = code[..end].to_string();
        let after = &code[end + 3..];
        assert!(!after.contains("```elya\n"), "{name}: one program");
        let output = block_after(after, "Output:\n\n```text\n");
        let error = block_after(after, "```text\n[E").map(|text| format!("[E{text}"));
        assert!(
            output.is_some() != error.is_some(),
            "{name}: an output or an error, not both"
        );
        examples.push(Example {
            name: name.to_string(),
            program,
            output,
            error,
        });
    }
    assert_eq!(
        examples.iter().map(|e| e.name.as_str()).collect::<Vec<_>>(),
        EXAMPLES
    );
    examples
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
        let Some(want) = &example.output else {
            continue;
        };
        let program = example.source();
        let checked = elya::check_source_with(&example.name, &program, &mut |_| None);
        assert!(checked.is_ok(), "{}: {:?}", example.name, checked.err());
        let o = elya::run_source_outcome_with(&example.name, &program, &mut |_| None);
        assert!(o.error.is_none(), "{}: {:?}", example.name, o.error);
        assert_eq!(&o.output, want, "{}", example.name);
        ran += 1;
    }
    assert_eq!(ran, 7);
}

#[test]
fn the_wrong_programs_fail_as_the_page_says() {
    let mut refused = 0;
    for example in shown() {
        let Some(headline) = &example.error else {
            continue;
        };
        let expected = match example.name.as_str() {
            "04_non_exhaustive.elya" => NON_EXHAUSTIVE,
            "09_linear_error.elya" => LINEAR_ERROR,
            other => panic!("unexpected wrong example: {other}"),
        };
        assert_eq!(headline, &format!("{expected}\n"), "{}", example.name);
        let (code, words) = expected
            .strip_prefix('[')
            .expect("a code")
            .split_once("] Error: ")
            .expect("a headline");
        let program = example.source();
        let err = elya::check_source_with(&example.name, &program, &mut |_| None)
            .expect_err("the wrong program must not check");
        assert!(
            err.contains(code) && err.contains(words),
            "{}: {err}",
            example.name
        );
        let o = elya::run_source_outcome_with(&example.name, &program, &mut |_| None);
        let err = o.error.expect("the wrong program must not run");
        assert!(
            err.contains(code) && err.contains(words),
            "{}: {err}",
            example.name
        );
        assert_eq!(o.output, "", "{}: prints nothing", example.name);
        refused += 1;
    }
    assert_eq!(refused, 2);
}
