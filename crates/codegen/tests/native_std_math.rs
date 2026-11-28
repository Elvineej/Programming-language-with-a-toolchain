// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! `elya/math` natively (2026-11-28): every case of `tests/std_math.rs`,
//! the same lines, with a collection at every allocation too.
//!
//! Negative controls: see `tests/std_math.rs`.

use std::path::{Path, PathBuf};
use std::process::Command;

#[allow(dead_code)] // each suite uses some of the programs
#[path = "../../../tests/programs/math.rs"]
mod programs;
use programs::*;

fn temp_dir(tag: &str) -> PathBuf {
    let dir = std::env::temp_dir().join(format!("elya-nmath-{}-{tag}", std::process::id()));
    let _ = std::fs::remove_dir_all(&dir);
    std::fs::create_dir_all(&dir).expect("create temp dir");
    dir
}

fn build(src: &str, dir: &Path, tag: &str) -> PathBuf {
    let (m, pd, _) = elya::front_end_with("t.elya", src, &mut |_| None);
    assert!(pd.is_empty(), "front end: {pd:?}");
    let (diags, table) = elya::types::infer_typed_table(&elya::Session::new(), &m);
    assert!(diags.is_empty(), "type errors: {diags:?}");
    let core = elya::core::lower_module(&m, &table).expect("lowers");
    let obj = dir.join(format!("{tag}.o"));
    let exe = dir.join(format!("{tag}{}", std::env::consts::EXE_SUFFIX));
    elya_codegen::compile_module(&core, &obj).expect("compile_module");
    elya_codegen::link(&obj, &exe).expect("link");
    exe
}

#[test]
fn every_case_natively_prints_the_evaluators_lines() {
    let dir = temp_dir("same");
    let exe = build(&program(64), &dir, "math");
    let want = format!("{}0\n", expected());
    for stress in ["0", "1"] {
        let out = Command::new(&exe)
            .env("ELYA_GC_STRESS", stress)
            .output()
            .expect("run");
        assert!(out.status.success(), "{stress}: {out:?}");
        assert_eq!(String::from_utf8_lossy(&out.stdout), want, "{stress}");
    }
    std::fs::remove_dir_all(&dir).ok();
}
