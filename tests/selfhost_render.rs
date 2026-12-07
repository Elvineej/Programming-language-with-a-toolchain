// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The diagnostic renderer in Elya (spec
//! docs/superpowers/specs/2026-12-06-elya-renderer-in-elya-design.md R1,
//! stages (a) to (c)): `selfhost/render.elya`, given a program's
//! diagnostics in `--dump-full`'s form and its files, writes the bytes
//! `elya::diag::render` writes for each, colour escapes included, on every
//! program of the corpus; or it says `fallback` for a layout not yet ported
//! (a label outside its file, a line holding a byte outside ASCII: R4),
//! counted here. Measured: 4,848 rendered (6 with labels in two files, 5
//! with a label spanning lines), 4 fallback, over 455 programs; and 840
//! layouts drawn at random.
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
//!
//! Stage (b)'s, 11 more: a later group's corner, the help in every group,
//! the tail between groups, a later group's location, the margin's width
//! over the groups, a file's labels gathered in one group, the label's
//! file, a file's base, the files whose lines are split, the bar between
//! groups failed on the synthetic cases; the labels' order within a group
//! survived them and fails on the case written for it (two labels alike
//! but for their messages).
//!
//! Stage (c)'s, 25 more, on the random layouts: the margin's arrow, its
//! corners (a start's, an end's), the gap, the overlap test, the parent
//! test, the vbar on a line, the margin label's vbar and its skip, the
//! rows' order test, the hbar filter, the extra column, the margin label's
//! tie, its exclusion from the line's labels, the up arrow, the end's
//! corner beside a message, the arrow row's hbar, the length order, the
//! gap line drawn, the highlight, the help's margin, the last offset, the
//! corner of a parent failed; two are equivalent: the hbar a margin label
//! gives a later column (ariadne drops it again on a line, where alone it
//! is set) and the arrows' length reset by a label spanning lines (an
//! inline label never reaches past its line).

#[allow(dead_code)]
#[path = "support/selfhost_check.rs"]
mod check_support;
#[path = "support/selfhost_parse.rs"]
mod parse_support;

use elya::diag::Diagnostic;
use elya::eval::{Host, World};
use elya::span::{SourceMap, Span};
use std::path::Path;

/// The renderer run on `diags` over `sources`' files: its output.
fn run_renderer(
    module: &elya::ast::Module,
    scratch: &parse_support::Scratch,
    diags: &[Diagnostic],
    sources: &SourceMap,
    what: &str,
) -> String {
    let dump = scratch.path().join("diagnostics.dump");
    std::fs::write(&dump, elya::ast_dump::dump_diagnostics_full(diags)).expect("write");
    let mut args = vec![dump.into_os_string()];
    for (i, (name, text)) in sources.files().enumerate() {
        let path = scratch.path().join(format!("file{i}.elya"));
        std::fs::write(&path, text).expect("write");
        args.push(name.into());
        args.push(path.into_os_string());
    }
    let host = Host {
        args,
        ..Host::default()
    };
    let (interpreter, result) = elya::eval::run_module_keeping_host(module, World::Live, host);
    assert!(result.is_ok(), "{what}: {result:?}");
    interpreter.output().to_string()
}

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
fn single() -> Vec<(String, Vec<Diagnostic>)> {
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

type Files = Vec<(&'static str, String)>;

/// Stage (b)'s layouts beyond the corpus's six: a label in a later file
/// first (the header's location there), three files with a help after the
/// last, line numbers wider in a later file (one margin width), a later
/// file's location read from a character offset as bytes (a line before it
/// outside ASCII), labels alternating between two files.
fn synthetic() -> Vec<(Files, Vec<Diagnostic>)> {
    let mut all: Vec<(Files, Vec<Diagnostic>)> = single()
        .into_iter()
        .map(|(t, d)| (vec![("main.elya", t)], d))
        .collect();
    let main = "import lib\nlet y = lib.f(1)\n".to_string();
    let lib = "pub fn f(x: Int) -> Int { x }\n".to_string();
    let b1 = (main.len() + 1) as u32;
    all.push((
        vec![("main.elya", main.clone()), ("lib.elya", lib.clone())],
        vec![error(
            "E0400",
            &[(b1 + 7, b1 + 8, "declared here"), (19, 22, "called here")],
        )
        .with_help("a help after the last group")],
    ));
    let twelve: String = (1..=12).map(|i| format!("line {i}\n")).collect();
    let b2 = b1 + lib.len() as u32 + 1;
    all.push((
        vec![
            ("main.elya", main.clone()),
            ("lib.elya", lib.clone()),
            ("long.elya", twelve.clone()),
        ],
        vec![Diagnostic::warning("E0426", "three files")
            .with_label(Span::new(0, 6), "in main")
            .with_label(Span::new(b2 + 56, b2 + 60), "on nine")
            .with_label(Span::new(b1 + 3, b1 + 5), "in lib")
            .with_label(Span::new(b2 + 71, b2 + 75), "on eleven")
            .with_help("the first")
            .with_help("the last")],
    ));
    // The review's: a file without labels between two with them.
    all.push((
        vec![
            ("main.elya", main.clone()),
            ("lib.elya", lib.clone()),
            ("long.elya", twelve.clone()),
        ],
        vec![error("E0400", &[(b2, b2 + 4, "on one"), (0, 6, "in main")])],
    ));
    let accented = "\u{e9}\nabc def\n".to_string();
    all.push((
        vec![("main.elya", main.clone()), ("accented.elya", accented)],
        vec![error("E0400", &[(0, 6, "first"), (b1 + 7, b1 + 10, "def")])],
    ));
    // The review's: two labels spanning the same lines, and an inline one
    // (identity, not span, tells the margin label from the other).
    all.push((
        vec![("main.elya", main.clone())],
        vec![error(
            "E0400",
            &[
                (2, 20, "the first"),
                (2, 20, "the second"),
                (11, 14, "inline"),
            ],
        )],
    ));
    // Two labels alike but for their messages: drawn in the order given.
    all.push((
        vec![("main.elya", main.clone())],
        vec![error(
            "E0400",
            &[(7, 10, "given first"), (7, 10, "given second")],
        )],
    ));
    all.push((
        vec![("main.elya", main), ("lib.elya", lib)],
        vec![error(
            "E0400",
            &[(0, 6, "one"), (b1, b1 + 3, "two"), (11, 14, "three")],
        )],
    ));
    all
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
        let out = run_renderer(&module, &scratch, &diags, &sources, &case.name);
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
    // Measured 2026-12-07: 4,848 and 4 (the review: a regression falling
    // back more must fail).
    assert!(
        rendered >= 4_848 && fallback <= 4,
        "rendered {rendered}, fallback {fallback}"
    );
}

#[test]
fn the_renderer_in_elya_agrees_on_layouts_the_corpus_misses() {
    let root = parse_support::root();
    let renderer =
        std::fs::read_to_string(root.join("selfhost/render.elya")).expect("the renderer");
    let (module, diagnostics, _) = elya::front_end_with(
        "selfhost/render.elya",
        &renderer,
        &mut check_support::reader,
    );
    assert!(diagnostics.is_empty(), "the renderer's front end");
    let scratch = parse_support::Scratch::new("render-synthetic");
    for (i, (files, diags)) in synthetic().into_iter().enumerate() {
        let mut sources = SourceMap::new(files[0].0, files[0].1.clone());
        for (name, text) in &files[1..] {
            sources.add_file(*name, text.clone());
        }
        let want = elya::diag::render(&diags, &sources);
        let got = run_renderer(
            &module,
            &scratch,
            &diags,
            &sources,
            &format!("synthetic #{i}"),
        )
        .replace("-- end --\n", "");
        parse_support::assert_dump(&format!("synthetic #{i}"), &got, &want);
    }
    // The review's: a later file's location, its first label's character
    // start read as bytes, inside a character (a line before it outside
    // ASCII): ariadne's slice panics there, so the port falls back.
    let mut sources = SourceMap::new("main.elya", "x\n");
    sources.add_file("lib.elya", "\u{e9}\u{e9}\nx\n");
    let diags = [error("E0400", &[(0, 1, "here"), (8, 9, "there")])];
    let got = run_renderer(&module, &scratch, &diags, &sources, "inside a character");
    assert_eq!(got, "fallback\n-- end --\n");
}

/// A small generator (xorshift), so the layouts are the same every run.
struct Gen(u64);

impl Gen {
    fn next(&mut self) -> u64 {
        self.0 ^= self.0 << 13;
        self.0 ^= self.0 >> 7;
        self.0 ^= self.0 << 17;
        self.0
    }

    fn below(&mut self, n: u64) -> u64 {
        if n == 0 {
            0
        } else {
            self.next() % n
        }
    }
}

/// Stage (c) and the rest, on layouts drawn at random: labels spanning
/// lines among inline ones, nested, crossing, sharing lines, ending at a
/// line's newline or at the text's end, empty; lines skipped inside and
/// outside them; a help drawn beside them; one or two files. Each text's
/// diagnostics are rendered in one run and compared one by one with
/// `elya::diag::render`; none may fall back (every text is ASCII and every
/// label within its file).
#[test]
fn the_renderer_in_elya_agrees_on_random_layouts() {
    let root = parse_support::root();
    let renderer =
        std::fs::read_to_string(root.join("selfhost/render.elya")).expect("the renderer");
    let (module, diagnostics, _) = elya::front_end_with(
        "selfhost/render.elya",
        &renderer,
        &mut check_support::reader,
    );
    assert!(diagnostics.is_empty(), "the renderer's front end");
    let scratch = parse_support::Scratch::new("render-random");
    let twelve: String = (1..=12).map(|i| format!("line {i} here\n")).collect();
    let texts: Vec<Vec<String>> = vec![
        vec!["fn main() {\n  let x = 1\n  x + y\n}\n".into()],
        vec!["a\n\nbc\n\n\ndef\tg\nh   \n".into()],
        vec![twelve.clone()],
        vec!["one\r\ntwo\r\nthree\r\nfour".into()],
        // The review's: the other terminators, alone.
        vec!["ab\rcd\u{b}ef\u{c}gh\r\rij\n".into()],
        vec![
            "import lib\nlet y = lib.f(1)\nlet z = 2\n".into(),
            "pub fn f(x: Int) -> Int {\n  x\n}\n".into(),
        ],
        vec![twelve, "short\n".into()],
    ];
    let messages = ["", "here", "a longer message", "x"];
    let mut gen = Gen(0x5eed_2026_1207);
    let mut compared = 0;
    let mut marks = [0; 6];
    for (k, files) in texts.iter().enumerate() {
        let mut sources = SourceMap::new("main.elya", files[0].clone());
        for (i, text) in files.iter().enumerate().skip(1) {
            sources.add_file(format!("f{i}.elya"), text.clone());
        }
        // Each label within one file: a start, then a length, short or long.
        let spans: Vec<(u32, u32)> = files
            .iter()
            .scan(0u32, |base, t| {
                let b = *base;
                *base += t.len() as u32 + 1;
                Some((b, t.len() as u32))
            })
            .collect();
        let mut diags = Vec::new();
        for _ in 0..120 {
            let mut d = if gen.below(4) == 0 {
                Diagnostic::warning("E0426", "a warning")
            } else {
                Diagnostic::error("E0400", "an error")
            };
            for _ in 0..gen.below(5) {
                let (base, len) = spans[gen.below(spans.len() as u64) as usize];
                let s = gen.below(u64::from(len) + 1) as u32;
                let max = u64::from(len - s);
                let l = match gen.below(3) {
                    0 => gen.below(max.min(4) + 1),
                    1 => gen.below(max.min(12) + 1),
                    _ => gen.below(max + 1),
                } as u32;
                let m = messages[gen.below(messages.len() as u64) as usize];
                d = d.with_label(Span::new(base + s, base + s + l), m);
            }
            if gen.below(3) == 0 {
                d = d.with_help("a help");
            }
            diags.push(d);
        }
        let out = run_renderer(&module, &scratch, &diags, &sources, &format!("text {k}"));
        let pieces: Vec<&str> = out.split_inclusive("-- end --\n").collect();
        assert_eq!(pieces.len(), diags.len(), "text {k}: one rendering each");
        for (j, (d, piece)) in diags.iter().zip(pieces).enumerate() {
            let got = piece.strip_suffix("-- end --\n").expect("the separator");
            let want = elya::diag::render(std::slice::from_ref(d), &sources);
            parse_support::assert_dump(&format!("text {k} diagnostic {j}: {d:?}"), got, &want);
            compared += 1;
            for (i, mark) in ["▶", "┆", "\x1b[31m├", "▲", "┴", "Help"].iter().enumerate()
            {
                if want.contains(mark) {
                    marks[i] += 1;
                }
            }
        }
    }
    // Measured: 412 with a margin arrow, 135 with a gap, 412 with a
    // margin's `├` (a label ending), 96 with an up arrow, 63 with a label
    // ending beside another's message, 214 with a help.
    assert_eq!(compared, 840);
    assert_eq!(marks, [412, 135, 412, 96, 63, 214], "the layouts drawn");
}
