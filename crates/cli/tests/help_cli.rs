// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! `elya help` and `elya --help` (2026-11-28; ChatGPT's tests, checked here):
//! the usage on stdout with status 0; a wrong command, the same text on
//! stderr with status 2; every command the dispatcher matches documented.
//!
//! Negative controls (`crates/cli/src/main.rs`, each reverted): H1, the help
//! arm removed: `help_prints_the_usage_on_stdout` fails (status 2). H2, the
//! fallback's old one-line usage back: `a_wrong_command_prints_the_same_usage_on_stderr`
//! fails. H3, `core --dump`'s line dropped from the text:
//! `every_command_the_dispatcher_matches_is_documented` fails.

use std::process::{Command, Output};

fn elya(args: &[&str]) -> Output {
    Command::new(env!("CARGO_BIN_EXE_elya"))
        .args(args)
        .output()
        .expect("spawn elya")
}

#[test]
fn help_prints_the_usage_on_stdout() {
    let help = elya(&["help"]);
    let flag = elya(&["--help"]);
    for out in [&help, &flag] {
        assert_eq!(out.status.code(), Some(0), "{out:?}");
        assert!(out.stderr.is_empty(), "{out:?}");
        assert!(String::from_utf8_lossy(&out.stdout).starts_with("usage: elya "));
    }
    assert_eq!(help.stdout, flag.stdout);
}

#[test]
fn a_wrong_command_prints_the_same_usage_on_stderr() {
    let help = elya(&["--help"]).stdout;
    for args in [&["not-a-command"][..], &[][..], &["help", "extra"][..]] {
        let out = elya(args);
        assert_eq!(out.status.code(), Some(2), "{args:?}: {out:?}");
        assert!(out.stdout.is_empty(), "{args:?}: {out:?}");
        assert_eq!(out.stderr, help, "{args:?}");
    }
}

/// The dispatcher's own patterns, read from its source: every string literal
/// inside a `Some(...)` pattern that starts an arm of `dispatch`'s match, and
/// every `--flag` its guards compare against (`--dump`, `--value`, ...).
#[test]
fn every_command_the_dispatcher_matches_is_documented() {
    let help = String::from_utf8_lossy(&elya(&["--help"]).stdout).to_string();
    let src = include_str!("../src/main.rs");
    let start = src.find("fn dispatch(").expect("dispatch");
    let body = &src[start..];
    let end = body.find("\n}\n").expect("dispatch's end");
    let body = &body[..end];
    let mut words: Vec<&str> = Vec::new();
    for line in body.lines() {
        let line = line.trim_start();
        if let Some(rest) = line.strip_prefix("Some(") {
            let pattern = rest.split(')').next().unwrap_or("");
            words.extend(pattern.split('"').skip(1).step_by(2));
        }
        for piece in line.split('"').skip(1).step_by(2) {
            if piece.starts_with("--") && piece.len() > 2 {
                words.push(piece);
            }
        }
    }
    for w in [
        "run",
        "check",
        "build",
        "help",
        "--help",
        "--version",
        "--dump",
        "--record",
    ] {
        assert!(words.contains(&w), "the reader missed `{w}`: {words:?}");
    }
    for w in words {
        assert!(
            help.split_whitespace()
                .any(|t| t.trim_end_matches(',') == w),
            "`{w}` is not in the help:\n{help}"
        );
    }
    for line in [
        "elya parse --dump",
        "elya check --dump",
        "elya resolve --dump",
        "elya exhaust --dump",
        "elya affine --dump",
        "elya core --dump",
        "elya run --record <trace>",
        "elya run --replay <trace>",
    ] {
        assert!(help.contains(line), "`{line}` is not in the help:\n{help}");
    }
}
