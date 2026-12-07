// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The diagnostic renderer in Elya (spec
//! docs/superpowers/specs/2026-12-06-elya-renderer-in-elya-design.md R1,
//! stage (a)): `selfhost/render.elya`, given a program's diagnostics in
//! `--dump-full`'s form, writes the bytes `elya::diag::render` writes for
//! each, colour escapes included, on every program of the corpus; or it
//! says `fallback` for a layout not yet ported (a label spanning lines or
//! outside the file, a line holding a byte outside ASCII), counted here.
//! Measured: 4,837 rendered, 14 fallback, over 454 programs.
//!
//! Negative controls, each run and reverted (21 mutants): the colours, the
//! warning's, its name, the label's column, the arrows' length, the vbar
//! rows, the underline row, the corner, the location's column, the skipped
//! line's margin, the help's blank line, the margin's width failed on the
//! corpus; a tab's width, trailing whitespace, the order of labels at one
//! column, a label ending with its newline, a bar's tail across a tab
//! survived it and fail on the synthetic cases written for them; one is
//! equivalent (the arrow row's `col > lcol` as `>=`: the corner is drawn
//! first at that column).

#[allow(dead_code)]
#[path = "support/selfhost_check.rs"]
mod check_support;
#[path = "support/selfhost_parse.rs"]
mod parse_support;

use elya::diag::Diagnostic;
use elya::eval::{Host, World};
use elya::span::Span;
use std::path::Path;

fn error(code: &str, labels: &[(u32, u32, &str)]) -> Diagnostic {
    labels
        .iter()
        .fold(Diagnostic::error(code, "a message"), |d, &(a, b, m)| {
            d.with_label(Span::new(a, b), m)
        })
}

/// Layouts the corpus misses, as diagnostics on texts (each survived a
/// mutant on the corpus): a tab and trailing spaces on a labelled line,
/// Windows line endings, two labels whose arrows share a column, a label
/// ending with its line's newline, an empty span, a warning with two helps
/// (the last kept), lines skipped between labels, two-digit line numbers,
/// a label at the text's end, no label, a second label's arrow on a tab.
fn synthetic() -> Vec<(String, Vec<Diagnostic>)> {
    let twelve: String = (1..=12).map(|i| format!("line {i}\n")).collect();
    vec![
        (
            "\tab\tcd x\n".into(),
            vec![error("E0400", &[(1, 5, "a tab inside"), (6, 8, "after")])],
        ),
        (
            "let x = 1   \n".into(),
            vec![error("E0400", &[(4, 5, "trailing spaces after it")])],
        ),
        (
            "a b\r\ncd e\r\n".into(),
            vec![error("E0400", &[(0, 1, "first"), (5, 7, "second")])],
        ),
        (
            "let abcdefghij = 1\n".into(),
            vec![error("E0400", &[(4, 14, "outer"), (8, 10, "inner")])],
        ),
        (
            "abc\ndef\n".into(),
            vec![error("E0400", &[(0, 4, "the line, newline too")])],
        ),
        (
            "abcdef\n".into(),
            vec![error("E0400", &[(3, 3, "nothing here")])],
        ),
        (
            "abc def\n".into(),
            vec![Diagnostic::warning("E0426", "a warning")
                .with_label(Span::new(4, 7), "here")
                .with_help("the first help")
                .with_help("the help kept")],
        ),
        (
            "a\nb\nc\nd\ne\n".into(),
            vec![error("E0400", &[(0, 1, "one"), (6, 7, "four")])],
        ),
        (
            twelve,
            vec![error(
                "E0400",
                &[(56, 60, "on nine"), (71, 75, "on eleven")],
            )],
        ),
        (
            "abc\n".into(),
            vec![error("E0400", &[(4, 4, "at the end")])],
        ),
        ("abc\n".into(), vec![error("E0100", &[])]),
        // The review's: an empty help is a help.
        (
            "abc\n".into(),
            vec![error("E0400", &[(0, 1, "a")]).with_help("")],
        ),
        // A second label's arrow on a tab: its bar, then the tab's width.
        (
            "ab x\ty\n".into(),
            vec![error("E0400", &[(0, 2, "first"), (3, 6, "second")])],
        ),
    ]
}

#[test]
fn the_renderer_in_elya_agrees() {
    let root = parse_support::root();
    let renderer =
        std::fs::read_to_string(root.join("selfhost/render.elya")).expect("the renderer");
    let (module, diagnostics, sources) = elya::front_end_with(
        "selfhost/render.elya",
        &renderer,
        &mut check_support::reader,
    );
    assert!(
        diagnostics.is_empty(),
        "renderer front end: {}",
        elya::diag::render(&diagnostics, &sources)
    );
    let corpus = parse_support::corpus(Path::new(env!("CARGO_MANIFEST_DIR")));
    let scratch = parse_support::Scratch::new("render");
    let (mut rendered, mut fallback, mut programs, mut large) = (0, 0, 0, 0);
    for case in &corpus.cases {
        let (_, diags, sources) = elya::front_end_with("main.elya", &case.text, &mut |_| None);
        if diags.is_empty() {
            continue;
        }
        // The evaluator's run, as the resolver's: none over 100 KB (the
        // self-hosted sources' variants), counted.
        if case.text.len() > 100_000 {
            large += 1;
            continue;
        }
        programs += 1;
        let source = scratch.put(&case.text);
        let dump = scratch.path().join("diagnostics.dump");
        std::fs::write(&dump, elya::ast_dump::dump_diagnostics_full(&diags)).expect("write");
        let host = Host {
            args: vec![
                "main.elya".into(),
                source.into_os_string(),
                dump.into_os_string(),
            ],
            ..Host::default()
        };
        let (interpreter, result) = elya::eval::run_module_keeping_host(&module, World::Live, host);
        assert!(result.is_ok(), "{}: {result:?}", case.name);
        let out = interpreter.output();
        let pieces: Vec<&str> = out.split_inclusive("-- end --\n").collect();
        assert_eq!(
            pieces.len(),
            diags.len(),
            "{}: one rendering per diagnostic",
            case.name
        );
        for (d, piece) in diags.iter().zip(pieces) {
            let got = piece.strip_suffix("-- end --\n").expect("the separator");
            if got == "fallback\n" {
                fallback += 1;
                continue;
            }
            let want = elya::diag::render(std::slice::from_ref(d), &sources);
            parse_support::assert_dump(&format!("{} {}", case.name, d.code), got, &want);
            rendered += 1;
        }
    }
    println!(
        "rendered {rendered}, fallback {fallback}, over {programs} programs ({large} over 100 KB not run)"
    );
    // Measured 2026-12-07: 4,837 and 14 (the review: a regression falling
    // back more must fail).
    assert!(
        rendered >= 4_837 && fallback <= 14,
        "rendered {rendered}, fallback {fallback}"
    );
}

#[test]
fn the_renderer_in_elya_agrees_on_layouts_the_corpus_misses() {
    let root = parse_support::root();
    let renderer =
        std::fs::read_to_string(root.join("selfhost/render.elya")).expect("the renderer");
    let (module, _, _) = elya::front_end_with(
        "selfhost/render.elya",
        &renderer,
        &mut check_support::reader,
    );
    let scratch = parse_support::Scratch::new("render-synthetic");
    for (i, (text, diags)) in synthetic().into_iter().enumerate() {
        let sources = elya::span::SourceMap::new("main.elya", text.clone());
        let source = scratch.put(&text);
        let dump = scratch.path().join("diagnostics.dump");
        std::fs::write(&dump, elya::ast_dump::dump_diagnostics_full(&diags)).expect("write");
        let host = Host {
            args: vec![
                "main.elya".into(),
                source.into_os_string(),
                dump.into_os_string(),
            ],
            ..Host::default()
        };
        let (interpreter, result) = elya::eval::run_module_keeping_host(&module, World::Live, host);
        assert!(result.is_ok(), "synthetic #{i}: {result:?}");
        let want = elya::diag::render(&diags, &sources);
        let got = interpreter.output().replace("-- end --\n", "");
        parse_support::assert_dump(&format!("synthetic #{i}"), &got, &want);
    }
}
