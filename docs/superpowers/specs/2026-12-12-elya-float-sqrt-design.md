# `float.sqrt` (2026-12-12)

The first item of the long roadmap's language basics, fastest first
(maintainer, 2026-12-11; spec 2026-12-11-elya-long-roadmap), and the first
thing graphics needs (vector lengths; spec 2026-12-11-elya-graphics-roadmap
G0).

## Q1. The builtin

`float.sqrt(x: Float) -> Float`, pure: IEEE 754's square root, correctly
rounded. NaN and +inf are themselves, a zero keeps its sign, a negative
number (and -inf) is NaN. A NaN's bits are not specified (x86 makes a
negative one, the runtime a positive one): programs see `nan`.

## Q2. The same bits everywhere

A correctly rounded square root has one answer, so the evaluator uses Rust's
`f64::sqrt` and the runtime its own, in integers alone
(`elya_float_sqrt`: the floor of sqrt(m * 2^54) two bits at a time, rounded
at its last bit), which needs no C library and no floating-point unit: the
boards have neither, and a host links no libm for it. Checked against the
hardware's on twenty million doubles (normal, subnormal, specials): no
difference. Both back ends call it (`float.sqrt` is one of the float
conversions in both front ends' tables).

## Q3. The tests

A golden program (`tests/golden/float_sqrt.elya`, its expectation from the
evaluator: the root's text and its bits) and the same program as a board
program (`tests/boards/sqrt.elya`, compared with the host on both boards).

`sin`, `cos`, `exp` and `log` are next, and harder: no rounding is
specified, so the evaluator and the runtime must share one algorithm, bit
for bit, rather than each call its platform's.
