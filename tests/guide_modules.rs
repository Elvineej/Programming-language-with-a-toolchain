// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The modules guide (`docs/guide/modules.md`, 2026-12-05; ChatGPT wrote it
//! to Claude's brief, checked here): every file the page shows is its file
//! in `docs/guide/modules/` byte for byte, and every file there is shown;
//! every runnable example prints the output the page shows under it; the
//! deliberately wrong ones fail with the errors the page names.
//!
//! Negative controls (each reverted): N1, a changed output line in the page:
//! `every_program_prints_what_the_page_shows` fails. N2, a module edited in
//! its file only: `the_page_shows_each_file_as_it_is` fails. N3, the E0606
//! error's words changed in the page: `the_wrong_programs_fail_as_the_page_says`
//! fails. N4, a module's link and block removed from the page:
//! `the_page_shows_each_file_as_it_is` fails.

use std::path::{Path, PathBuf};

const EXAMPLES: &[&str] = &[
    "01_import",
    "02_paths_and_aliases",
    "03_visibility",
    "04_types",
    "05_effects",
    "06_grants",
    "07_standard",
    "08_missing_grant",
    "09_duplicate_grant",
];

const MISSING_GRANT: &str =
    "[E0606] Error: module `m` can perform `IO`, which this import does not grant";

const DUPLICATE_GRANT: &str = "[E0607] Error: `IO` is listed twice";

fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).to_path_buf()
}

fn page() -> String {
    std::fs::read_to_string(root().join("docs/guide/modules.md")).expect("the page")
}

fn examples_dir() -> PathBuf {
    root().join("docs/guide/modules")
}

/// One example: its directory, every file the page shows, and either the
/// output it prints or the error headline it is refused with.
#[derive(Debug)]
struct Example {
    dir: String,
    files: Vec<(String, String)>,
    output: Option<String>,
    error: Option<String>,
}

impl Example {
    fn directory(&self) -> PathBuf {
        examples_dir().join(&self.dir)
    }

    fn main_source(&self) -> String {
        std::fs::read_to_string(self.directory().join("main.elya")).expect("the root program")
    }
}

/// The text of the fenced block right after `marker`, up to its fence.
fn block_after(text: &str, marker: &str) -> Option<String> {
    let (_, after) = text.split_once(marker)?;
    let end = after.find("```").expect("a block's closing fence");
    Some(after[..end].to_string())
}

/// The numbered examples, in order: one section each, a file per link.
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
        let mut files = Vec::new();
        let mut directory: Option<String> = None;
        let mut rest = section;
        while let Some(i) = rest.find("](modules/") {
            let after = &rest[i + "](modules/".len()..];
            let end = after.find(')').expect("a file link's end");
            let path = &after[..end];
            if !path.ends_with(".elya") {
                rest = &after[end + 1..];
                continue;
            }
            let (dir, name) = path.split_once('/').expect("a file in an example");
            match &directory {
                Some(previous) => assert_eq!(previous, dir, "one example a section"),
                None => directory = Some(dir.to_string()),
            }
            // The file's block follows its link.
            let code = after[end + 1..]
                .strip_prefix("\n\n```elya\n")
                .expect("the linked file's code block");
            let end = code.find("```").expect("the program's end");
            files.push((name.to_string(), code[..end].to_string()));
            rest = &code[end + 3..];
        }
        let dir = directory.expect("a numbered example has files");
        assert!(
            files.iter().any(|(name, _)| name == "main.elya"),
            "{dir}: main.elya shown"
        );
        let output = block_after(section, "Output:\n\n```text\n");
        let error = block_after(section, "```text\n[E").map(|text| format!("[E{text}"));
        assert!(
            output.is_some() != error.is_some(),
            "{dir}: an output or an error, not both"
        );
        examples.push(Example {
            dir,
            files,
            output,
            error,
        });
    }
    assert_eq!(
        examples.iter().map(|e| e.dir.as_str()).collect::<Vec<_>>(),
        EXAMPLES
    );
    examples
}

/// A reader over the root program's directory, as the CLI's: module `a/b`
/// is `a/b.elya` there, whichever file imports it.
fn reader(dir: &Path) -> impl FnMut(&str) -> Option<(String, String)> + '_ {
    move |module: &str| {
        let name = format!("{module}.elya");
        std::fs::read_to_string(dir.join(&name))
            .ok()
            .map(|text| (name, text))
    }
}

/// Every `.elya` file under `dir`, relative to `base`.
fn source_files(base: &Path, dir: &Path, found: &mut Vec<PathBuf>) {
    for entry in std::fs::read_dir(dir).expect("an example directory") {
        let path = entry.expect("a directory entry").path();
        if path.is_dir() {
            source_files(base, &path, found);
        } else if path.extension().and_then(|e| e.to_str()) == Some("elya") {
            found.push(
                path.strip_prefix(base)
                    .expect("below the example")
                    .to_path_buf(),
            );
        }
    }
}

#[test]
fn the_page_shows_each_file_as_it_is() {
    let mut seen = 0;
    for example in shown() {
        let dir = example.directory();
        let mut documented = Vec::new();
        for (name, program) in &example.files {
            let file = std::fs::read_to_string(dir.join(name)).expect(name);
            assert_eq!(&file, program, "{}/{name}", example.dir);
            documented.push(PathBuf::from(name));
            seen += 1;
        }
        // And the other way: no file of the example missing from the page.
        let mut actual = Vec::new();
        source_files(&dir, &dir, &mut actual);
        documented.sort();
        actual.sort();
        assert_eq!(documented, actual, "{}: every file shown once", example.dir);
    }
    assert_eq!(seen, 17, "the guide's files");
}

#[test]
fn every_program_prints_what_the_page_shows() {
    let mut ran = 0;
    for example in shown() {
        let Some(want) = &example.output else {
            continue;
        };
        let dir = example.directory();
        let main = example.main_source();
        let checked = elya::check_source_with("main.elya", &main, &mut reader(&dir));
        assert!(checked.is_ok(), "{}: {:?}", example.dir, checked.err());
        let o = elya::run_source_outcome_with("main.elya", &main, &mut reader(&dir));
        assert!(o.error.is_none(), "{}: {:?}", example.dir, o.error);
        assert_eq!(&o.output, want, "{}", example.dir);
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
        let expected = match example.dir.as_str() {
            "08_missing_grant" => MISSING_GRANT,
            "09_duplicate_grant" => DUPLICATE_GRANT,
            other => panic!("unexpected wrong example: {other}"),
        };
        assert_eq!(headline, &format!("{expected}\n"), "{}", example.dir);
        let (code, words) = expected
            .strip_prefix('[')
            .expect("a code")
            .split_once("] Error: ")
            .expect("a headline");
        let dir = example.directory();
        let main = example.main_source();
        let err = elya::check_source_with("main.elya", &main, &mut reader(&dir))
            .expect_err("the wrong program must not check");
        assert!(
            err.contains(code) && err.contains(words),
            "{}: {err}",
            example.dir
        );
        let o = elya::run_source_outcome_with("main.elya", &main, &mut reader(&dir));
        let err = o.error.expect("the wrong program must not run");
        assert!(
            err.contains(code) && err.contains(words),
            "{}: {err}",
            example.dir
        );
        assert_eq!(o.output, "", "{}: prints nothing", example.dir);
        refused += 1;
    }
    assert_eq!(refused, 2);
}
