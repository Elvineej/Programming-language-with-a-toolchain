// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The golden programs (spec 2026-12-08-elya-the-golden-programs O1):
//! `tests/golden/<name>.elya` and its `<name>.expect`, read and written.

use std::path::{Path, PathBuf};

/// What the driver in Elya's `elya run` gives for a program: its status, its
/// stdout (main's value line included) and its rendered diagnostics.
#[derive(Debug, PartialEq, Eq, Clone)]
pub struct Expect {
    pub status: i32,
    pub stdout: String,
    pub diagnostics: String,
}

impl Expect {
    /// `status <n> stdout <bytes> diagnostics <bytes>`, then the two texts.
    pub fn write(&self) -> String {
        format!(
            "status {} stdout {} diagnostics {}\n{}{}",
            self.status,
            self.stdout.len(),
            self.diagnostics.len(),
            self.stdout,
            self.diagnostics
        )
    }

    pub fn read(text: &str) -> Expect {
        let (head, rest) = text.split_once('\n').expect("a header line");
        let w: Vec<&str> = head.split(' ').collect();
        assert!(
            w.len() == 6 && w[0] == "status" && w[2] == "stdout" && w[4] == "diagnostics",
            "a header: {head}"
        );
        let n: usize = w[3].parse().expect("stdout's length");
        let m: usize = w[5].parse().expect("diagnostics' length");
        assert_eq!(rest.len(), n + m, "the lengths: {head}");
        Expect {
            status: w[1].parse().expect("a status"),
            stdout: rest[..n].to_string(),
            diagnostics: rest[n..].to_string(),
        }
    }
}

pub fn dir(root: &Path) -> PathBuf {
    root.join("tests/golden")
}

/// Every golden program, by file name, sorted: (name, text, expectation).
pub fn programs(root: &Path) -> Vec<(String, String, Expect)> {
    let mut names: Vec<String> = std::fs::read_dir(dir(root))
        .expect("tests/golden")
        .map(|e| {
            e.expect("an entry")
                .file_name()
                .to_string_lossy()
                .into_owned()
        })
        .filter(|n| n.ends_with(".elya"))
        .collect();
    names.sort();
    names
        .into_iter()
        .map(|n| {
            let text = std::fs::read_to_string(dir(root).join(&n)).expect("a program");
            let expect = Expect::read(
                &std::fs::read_to_string(dir(root).join(n.replace(".elya", ".expect")))
                    .expect("its expectation"),
            );
            (n, text, expect)
        })
        .collect()
}

/// The programs the Rust back end cannot build yet (O2):
/// `tests/golden/NOT_NATIVE`, a list that only shrinks. Stage 2 runs them
/// all; the ones it gets wrong are in NOT_SELFHOSTED.
pub fn not_native(root: &Path) -> Vec<String> {
    listed(root, "NOT_NATIVE")
}

/// The programs the back end in Elya still gets wrong (O3):
/// `tests/golden/NOT_SELFHOSTED`. Each must still differ under stage 2.
pub fn not_selfhosted(root: &Path) -> Vec<String> {
    listed(root, "NOT_SELFHOSTED")
}

fn listed(root: &Path, file: &str) -> Vec<String> {
    std::fs::read_to_string(dir(root).join(file))
        .expect("a list in tests/golden")
        .lines()
        .filter(|l| !l.is_empty() && !l.starts_with('#'))
        .map(str::to_string)
        .collect()
}

/// Programs whose output is not theirs alone to decide (an elapsed time
/// printed, a recursion without end): left out of the snapshot. So is every program the front end
/// accepts that reaches the host (`host_bound`).
pub const NOT_DETERMINISTIC: &[&str] = &[
    "trace-525.elya",
    "codegen_native_trace-3146.elya",
    // Recursion without end: where it stops is the machine's (the stack,
    // the memory), not the program's.
    "codegen_native_codegen-258278.elya",
];

/// A program reading or writing files, running another program, asking the
/// platform or reading the clock: its outcome is the host's (a file left by another program, the
/// working directory, Linux or Windows), not the program's alone. Standard
/// input and arguments stay in: every runner gives none.
pub fn host_bound(text: &str) -> bool {
    [
        "io.read_file(",
        "io.file_exists(",
        "io.write_file(",
        "io.run(",
        "io.os(",
        "io.exe_path(",
        "io.set_env(",
        "io.remove_file(",
        // Device registers: a hosted program has none.
        "mmio.",
        "irq.",
        // The clock: an elapsed time printed, or the evaluator's clock where
        // the native runtime's starts at 0.
        "time.now_ms(",
    ]
    .iter()
    .any(|f| text.contains(f))
        || text.contains("@D@")
}
