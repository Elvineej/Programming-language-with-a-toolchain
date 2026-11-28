// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The effects guide (`docs/guide/effects.md`, 2026-11-28; ChatGPT wrote it to
//! Claude's brief, checked here): every program the page shows is its file in
//! `docs/guide/effects/` byte for byte, prints the output the page shows under
//! it, and the deliberately wrong one fails with the error the page names.
//!
//! Negative controls (each reverted): G1, a changed output line in the page:
//! `every_program_prints_what_the_page_shows` fails. G2, a program edited in
//! its file only: `the_page_shows_each_file_as_it_is` fails. G3, the error's
//! words changed in the page: `the_wrong_program_fails_as_the_page_says`
//! fails.

use std::path::{Path, PathBuf};

fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).to_path_buf()
}

fn page() -> String {
    std::fs::read_to_string(root().join("docs/guide/effects.md")).expect("the page")
}

/// (file, the program the page shows, the output it shows if any), in order.
fn shown() -> Vec<(String, String, Option<String>)> {
    let page = page();
    let mut found = Vec::new();
    let mut rest = page.as_str();
    // A program's link names its file (`effects/NN_name.elya`); the link to
    // the folder itself is not one.
    while let Some(i) = rest.find("](effects/") {
        let after = &rest[i + "](effects/".len()..];
        let name = &after[..after.find(')').expect("a link's end")];
        if !name.ends_with(".elya") {
            rest = after;
            continue;
        }
        let after = &after[after.find("```elya\n").expect("the program") + "```elya\n".len()..];
        let end = after.find("```").expect("the program's end");
        let program = after[..end].to_string();
        let after = &after[end + 3..];
        let next = after
            .find("](effects/0")
            .or_else(|| after.find("](effects/1"))
            .unwrap_or(after.len());
        let output = after[..next].find("Output:\n\n```text\n").map(|o| {
            let out = &after[o + "Output:\n\n```text\n".len()..];
            out[..out.find("```").expect("the output's end")].to_string()
        });
        found.push((name.to_string(), program, output));
        rest = after;
    }
    found
}

#[test]
fn the_page_shows_each_file_as_it_is() {
    let shown = shown();
    assert_eq!(
        shown.len(),
        10,
        "{:?}",
        shown.iter().map(|s| &s.0).collect::<Vec<_>>()
    );
    for (name, program, _) in &shown {
        let file =
            std::fs::read_to_string(root().join("docs/guide/effects").join(name)).expect(name);
        assert_eq!(&file, program, "{name}");
    }
}

#[test]
fn every_program_prints_what_the_page_shows() {
    let mut ran = 0;
    for (name, program, output) in shown() {
        let Some(want) = output else { continue };
        let o = elya::run_source_outcome_with(&name, &program, &mut |_| None);
        assert!(o.error.is_none(), "{name}: {:?}", o.error);
        assert_eq!(o.output, want, "{name}");
        ran += 1;
    }
    assert_eq!(ran, 9);
}

#[test]
fn the_wrong_program_fails_as_the_page_says() {
    let (name, program, output) = shown().pop().expect("the last program");
    assert_eq!(name, "10_unhandled_error.elya");
    assert!(output.is_none());
    let err =
        elya::check_source_with(&name, &program, &mut |_| None).expect_err("it must not check");
    assert!(
        err.contains("E0420") && err.contains("effect `Log` is never handled"),
        "{err}"
    );
    assert!(page().contains("[E0420] Error: effect `Log` is never handled"));
}
