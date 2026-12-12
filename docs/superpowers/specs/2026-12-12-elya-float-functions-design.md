# sin, cos, tan, exp, log, atan, atan2 (2026-12-12)

The long roadmap's language basics after `float.sqrt` (fastest first), and
what graphics needs next (rotations; spec 2026-12-11-elya-graphics-roadmap
G0).

## F1. In Elya, not builtins

No rounding is specified for these functions, so each C library answers
differently in the last bit (glibc, the Windows CRT and a board's soft
floats would each give their own). A golden program's expectation comes from
the evaluator and must be what every back end prints, so the evaluator and
the runtime would have to share one algorithm bit for bit. Written in Elya
(`elya/math`), they are one algorithm: the evaluator and both back ends run
the same IEEE operations in the same order (no fused multiply-add: neither
back end asks for contraction), on any machine and on the boards. Nothing
changes in either compiler.

## F2. The algorithms

fdlibm's (as in FreeBSD's msun and openlibm), ported line for line; their
notice is kept in the file as it asks. Constants are written as their bits.
`sin`, `cos`, `tan`: the kernels on [-pi/4, pi/4] and the medium argument
reduction (pi/2 in three parts). `exp`: the reduction by ln 2 and the
rational approximation. `log`: the reduction to [sqrt(2)/2, sqrt(2)] and the
series in s = f/(2+f). `atan`: the four-interval reduction; `atan2` from it.

Measured against glibc on 21,108 inputs (each function over small, medium,
tiny and huge arguments, subnormals, zeros, infinities): every result within
one ulp (between 1.7% and 19% exactly one ulp apart, the rest equal), but
for sin, cos and tan of 1e308, which needed F3.

## F3. The long reduction (built)

sin, cos and tan of magnitude 2^20 * pi/2 (about 1.6e6) or more: x = M * 2^E
(M of 53 bits); x * 2/pi modulo 4 is M times 2/pi's bits from where they
stop mattering (the earlier ones make a multiple of 4), ten 24-bit limbs of
fdlibm's table, multiplied exactly in integers; the product's two bits above
the binary point are n mod 4, the 168 below it the fraction (at least 2^-62
for any double, so 106 bits remain after it), which a double-double times
pi/2 (Dekker's product, no fused multiply-add) makes a + b for the kernels.
Against glibc on 4,548 arguments from 1.6e6 to 1.8e308: all within one ulp
but the classic worst case 5.319372648326541e255 (and its negative), where
glibc is the one off: high-precision arithmetic (mpmath, 400 bits) gives
cos = -4.6871659242546276e-19, Elya's -4.687165924254628e-19 (glibc
-4.68716592425462e-19).

## F4. Tests

A golden program (`tests/golden/float_functions.elya`: the seven functions
at 25 arguments, text and bits) whose expectation comes from the evaluator,
so `scripts/golden.sh` and the Rust back end's golden test check that
native code gives the same bits; the same program as a board program,
compared with the host on both boards (soft floats).
