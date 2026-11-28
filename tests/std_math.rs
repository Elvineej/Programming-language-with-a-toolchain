// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! `elya/math` (2026-11-28): integer helpers that never overflow when their
//! result is representable, and float rounding and classification through
//! the bits. ChatGPT wrote the module and its cases to Claude's brief;
//! checked here against Rust's `i128` and `f64`.
//!
//! Negative controls (`src/std/math.elya`, each reverted and compared byte for
//! byte): M1, `mod_floor` not adjusting (`r` answered): the cases fail at the
//! first `mod_floor` with mixed signs. M2, `isqrt`'s search with the lower
//! midpoint: it never ends at `hi == lo + 1` (the suite runs until stopped). M3, `ceil` answering `0.0` for (-1, 0): the `-0.5` case's
//! bits differ. M4, `is_nan` without the fraction test: the infinities' rows
//! fail.

#[allow(dead_code)] // each suite uses some of the programs
#[path = "programs/math.rs"]
mod programs;
use programs::*;

fn run(src: &str) -> elya::RunOutcome {
    elya::run_source_outcome_with("main.elya", src, &mut |_| None)
}

#[test]
fn every_case_prints_what_rusts_arithmetic_says() {
    let src = program(64);
    let o = run(&src);
    assert!(o.error.is_none(), "{:?}", o.error);
    let want = expected();
    let cases = cases();
    assert!(cases.len() >= 400, "{} cases", cases.len());
    for (i, (got, w)) in o.output.lines().zip(want.lines()).enumerate() {
        assert_eq!(got, w, "case {i}: {}", cases[i].0);
    }
    assert_eq!(o.output, want);
}

fn fails(expr: &str, words: &str) {
    let src = format!("import elya/math\npub fn main() -> Int {{ {expr} }}\n");
    let o = run(&src);
    let e = o
        .error
        .unwrap_or_else(|| panic!("{expr} did not fail: {:?}", o.line));
    assert!(e.contains(words), "{expr}: {e}");
}

#[test]
fn results_int_cannot_hold_fail_by_name() {
    for e in [
        format!("math.abs({IMIN})"),
        format!("math.gcd({IMIN}, 0)"),
        format!("math.lcm({IMIN}, 1)"),
        "math.lcm(9223372036854775807, 2)".to_string(),
        "math.pow(2, 63)".to_string(),
        "math.pow(3037000500, 2)".to_string(),
        format!("math.div_floor({IMIN}, 0 - 1)"),
    ] {
        fails(&e, "overflow");
    }
}

#[test]
fn inputs_outside_the_domain_fail_by_name() {
    for e in [
        "math.pow(2, 0 - 1)",
        "math.isqrt(0 - 1)",
        "math.div_floor(1, 0)",
        "math.mod_floor(1, 0)",
    ] {
        fails(e, "by zero");
    }
}
