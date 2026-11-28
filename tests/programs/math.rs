// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! `elya/math`'s cases, shared by the evaluator's suite (`tests/std_math.rs`)
//! and the native one (`crates/codegen/tests/native_std_math.rs`): one Elya
//! program printing every case on its own line, and the lines it must print.
//! Floats print as their bits, so `-0.0` and NaN payloads are compared
//! exactly; Booleans print as 1 or 0. ChatGPT wrote the cases (and the
//! module) to Claude's brief; the oracles below are Rust's own `i128` and
//! `f64` arithmetic.

/// Int's minimum, written without a literal out of range.
pub const IMIN: &str = "(0 - 9223372036854775807 - 1)";

fn int_lit(n: i64) -> String {
    if n == i64::MIN {
        IMIN.to_string()
    } else if n < 0 {
        format!("(0 - {})", n.unsigned_abs())
    } else {
        n.to_string()
    }
}

fn float_of(bits: u64) -> String {
    format!("float.of_bits({})", int_lit(bits as i64))
}

/// Every case: an Elya expression of type Int, and the line it prints.
pub fn cases() -> Vec<(String, String)> {
    let mut rows: Vec<(String, String)> = Vec::new();
    let mut int = |e: String, v: i64| rows.push((e, v.to_string()));
    let max = i64::MAX;
    let min = i64::MIN;
    // abs, sign, min, max, clamp.
    for (x, a, s) in [
        (0, 0, 0),
        (1, 1, 1),
        (-1, 1, -1),
        (42, 42, 1),
        (-42, 42, -1),
        (max, max, 1),
    ] {
        int(format!("math.abs({})", int_lit(x)), a);
        int(format!("math.sign({})", int_lit(x)), s);
    }
    int(format!("math.sign({IMIN})"), -1);
    for (x, y) in [(0, 0), (1, -1), (-1, 1), (7, 7), (min, max), (max, min)] {
        int(
            format!("math.min({}, {})", int_lit(x), int_lit(y)),
            x.min(y),
        );
        int(
            format!("math.max({}, {})", int_lit(x), int_lit(y)),
            x.max(y),
        );
    }
    for (x, lo, hi, v) in [
        (0, -1, 1, 0),
        (-5, -1, 1, -1),
        (5, -1, 1, 1),
        (100, 7, 7, 7),
        (min, min, max, min),
        (max, -100, 100, 100),
        (0, 10, -10, -10),
    ] {
        int(
            format!(
                "math.clamp({}, {}, {})",
                int_lit(x),
                int_lit(lo),
                int_lit(hi)
            ),
            v,
        );
    }
    // gcd and lcm.
    for (a, b, g) in [
        (0, 0, 0),
        (0, 1, 1),
        (-1, 0, 1),
        (0, -42, 42),
        (48, 18, 6),
        (-48, 18, 6),
        (48, -18, 6),
        (-48, -18, 6),
        (17, 19, 1),
        (max, 0, max),
        (max, max, max),
        (min, 1, 1),
        (min, -1, 1),
        (min, 2, 2),
        (min, max, 1),
        (min, 4611686018427387904, 4611686018427387904),
        // Consecutive Fibonacci numbers, the slowest case for Euclid.
        (7540113804746346429, 4660046610375530309, 1),
    ] {
        int(format!("math.gcd({}, {})", int_lit(a), int_lit(b)), g);
    }
    for (a, b, l) in [
        (0, 0, 0),
        (0, 42, 0),
        (min, 0, 0),
        (1, 1, 1),
        (-1, -1, 1),
        (4, 6, 12),
        (-4, 6, 12),
        (4, -6, 12),
        (21, 6, 42),
        (17, 19, 323),
        (max, 1, max),
        (max, -1, max),
        (max, max, max),
        (4611686018427387904, 2, 4611686018427387904),
    ] {
        int(format!("math.lcm({}, {})", int_lit(a), int_lit(b)), l);
    }
    // pow.
    for (b, e, v) in [
        (0, 0, 1),
        (0, 1, 0),
        (0, max, 0),
        (1, max, 1),
        (-1, max, -1),
        (-1, max - 1, 1),
        (2, 10, 1024),
        (3, 5, 243),
        (-3, 5, -243),
        (10, 18, 1000000000000000000),
        (2, 62, 4611686018427387904),
        (-2, 62, 4611686018427387904),
        (-2, 63, min),
        (min, 1, min),
        (3037000499, 2, 9223372030926249001),
    ] {
        int(format!("math.pow({}, {})", int_lit(b), int_lit(e)), v);
    }
    // isqrt: one below, at and one above perfect squares up to Int's largest.
    for k in [
        1i64, 2, 3, 7, 10, 31, 255, 256, 46340, 46341, 65536, 1000000, 2147483648, 3037000498,
        3037000499,
    ] {
        let sq = i128::from(k) * i128::from(k);
        for d in [-1i128, 0, 1] {
            let n = sq + d;
            if n >= 0 && n <= i128::from(max) {
                int(format!("math.isqrt({n})"), if d == -1 { k - 1 } else { k });
            }
        }
    }
    int("math.isqrt(0)".to_string(), 0);
    int("math.isqrt(9223372036854775807)".to_string(), 3037000499);
    // div_floor and mod_floor against i128 floor division, every sign.
    let values = [min, min + 1, -100, -7, -1, 0, 1, 7, 100, max - 1, max];
    for a in values {
        for b in values {
            if b == 0 {
                continue;
            }
            let (wa, wb) = (i128::from(a), i128::from(b));
            let (mut q, mut r) = (wa / wb, wa % wb);
            if r != 0 && (r < 0) != (wb < 0) {
                q -= 1;
                r += wb;
            }
            if q >= i128::from(min) && q <= i128::from(max) {
                int(
                    format!("math.div_floor({}, {})", int_lit(a), int_lit(b)),
                    q as i64,
                );
            }
            int(
                format!("math.mod_floor({}, {})", int_lit(a), int_lit(b)),
                r as i64,
            );
        }
    }
    // Floats by their bits: fabs, floor and ceil against Rust's f64.
    let specials: [u64; 16] = [
        0x0000_0000_0000_0000,
        0x8000_0000_0000_0000,
        0x0000_0000_0000_0001,
        0x8000_0000_0000_0001,
        0x0010_0000_0000_0000,
        0x3ff0_0000_0000_0000,
        0xbff0_0000_0000_0000,
        0x7fef_ffff_ffff_ffff,
        0xffef_ffff_ffff_ffff,
        0x7ff0_0000_0000_0000,
        0xfff0_0000_0000_0000,
        0x7ff0_0000_0000_0001,
        0x7ff8_0000_0000_0001,
        0xfff8_0000_0000_0001,
        0x7fff_ffff_ffff_ffff,
        0xffff_ffff_ffff_ffff,
    ];
    let mut floats: Vec<f64> = vec![
        -0.5,
        -1.0,
        2.5,
        -2.5,
        1.5,
        -1.5,
        0.5,
        1.0e300,
        -1.0e300,
        4503599627370495.5,
        -4503599627370495.5,
        4503599627370496.0,
        9223372036854775808.0,
        -9223372036854775808.0,
        2.9999999999999996,
        -2.9999999999999996,
    ];
    floats.extend(specials.iter().map(|b| f64::from_bits(*b)));
    // A deterministic spread of finite bit patterns (xorshift64).
    let mut state = 0x9e37_79b9_7f4a_7c15u64;
    for _ in 0..96 {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        let v = f64::from_bits(state);
        if v.is_finite() {
            floats.push(v);
        }
    }
    let bits = |v: f64| (v.to_bits() as i64).to_string();
    for v in floats {
        let e = float_of(v.to_bits());
        rows.push((
            format!("float.to_bits(math.fabs({e}))"),
            ((v.to_bits() & 0x7fff_ffff_ffff_ffff) as i64).to_string(),
        ));
        // Rust's floor and ceil keep a NaN's payload and sign, as math's do.
        rows.push((
            format!("float.to_bits(math.floor({e}))"),
            bits(if v.is_nan() { v } else { v.floor() }),
        ));
        rows.push((
            format!("float.to_bits(math.ceil({e}))"),
            bits(if v.is_nan() { v } else { v.ceil() }),
        ));
        for (name, want) in [
            ("is_nan", v.is_nan()),
            ("is_infinite", v.is_infinite()),
            ("is_finite", v.is_finite()),
        ] {
            rows.push((
                format!("if math.{name}({e}) {{ 1 }} else {{ 0 }}"),
                if want { "1" } else { "0" }.to_string(),
            ));
        }
    }
    // fmin and fmax: ordered values, signed zeros, one NaN ignored.
    let nan = 0x7ff8_0000_0000_0001u64;
    for (x, y, lo, hi) in [
        (1.0f64.to_bits(), 2.0f64.to_bits(), 1.0f64, 2.0f64),
        ((-2.5f64).to_bits(), 1.0f64.to_bits(), -2.5, 1.0),
        ((-0.0f64).to_bits(), 0.0f64.to_bits(), -0.0, 0.0),
        (0.0f64.to_bits(), (-0.0f64).to_bits(), -0.0, 0.0),
        (nan, 42.0f64.to_bits(), 42.0, 42.0),
        (42.0f64.to_bits(), nan, 42.0, 42.0),
        (
            f64::INFINITY.to_bits(),
            f64::NEG_INFINITY.to_bits(),
            f64::NEG_INFINITY,
            f64::INFINITY,
        ),
    ] {
        rows.push((
            format!("float.to_bits(math.fmin({}, {}))", float_of(x), float_of(y)),
            bits(lo),
        ));
        rows.push((
            format!("float.to_bits(math.fmax({}, {}))", float_of(x), float_of(y)),
            bits(hi),
        ));
    }
    rows
}

/// The program printing every case, one per line, in chunks of `per` cases a
/// function (a block of thousands of statements is not what is tested).
pub fn program(per: usize) -> String {
    let rows = cases();
    let mut src = String::from("import elya/math\n");
    let mut calls = String::new();
    for (i, chunk) in rows.chunks(per).enumerate() {
        src.push_str(&format!("fn part{i}() / {{IO}} -> Unit {{\n"));
        for (e, _) in chunk {
            src.push_str(&format!("  io.println(int.to_string({e}))\n"));
        }
        src.push_str("  Unit\n}\n");
        calls.push_str(&format!("  part{i}()\n"));
    }
    src.push_str(&format!(
        "pub fn main() / {{IO}} -> Int {{\n{calls}  0\n}}\n"
    ));
    src
}

/// The lines `program` must print.
pub fn expected() -> String {
    cases().iter().map(|(_, v)| format!("{v}\n")).collect()
}
