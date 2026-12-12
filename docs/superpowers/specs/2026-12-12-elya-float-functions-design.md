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

## F5. asin, acos, hypot, log2, log10 (built)

fdlibm's, as F2 (asin's and acos's rational approximation with `float.sqrt`;
hypot by the high words with scaling at 2^±600 and 2^1022, the subnormal
case taking the scaled words again as FreeBSD does since; log2 and log10
from `k_log1p` with the extra-precision sums). Against glibc on 15,586
inputs: all within one ulp.

## F6. fpow and scalbn (built)

`fpow(x, y)` (`pow` is already the integers'): fdlibm's `e_pow.c`, all its
special cases (zeros, infinities, NaN, negative bases with integer
exponents, |y| beyond 2^31 and 2^64, results that overflow or underflow),
log2(x) in extra precision and 2^z through exp's polynomial. `scalbn(x, n)`
(musl's: rounded once, by steps that stay normal) for its subnormal
results. Against glibc on 7,589 pairs: all within one ulp; scalbn equal to
ldexp on 3,000.

## F7. expm1, log1p, sinh, cosh, tanh, cbrt (built)

fdlibm's (sinh and cosh past log(max double) through `__ldexp_exp`).
Against glibc on 16,466 inputs: expm1, log1p and tanh within one ulp; sinh
and cosh within one ulp but four arguments in [709.8, 710.5] at two, where
high-precision arithmetic (mpmath) shows Elya within one ulp of the truth
and glibc on the other side; cbrt within one ulp but 121, every one checked
where glibc is the one off (its errors up to 4e-16, Elya's under 1e-16).

## F8. A back-end fix the board tests found

The F5 program hard-faulted on the Cortex-M3 (pc 0). LLVM 18 turned
`call @elya_float_sqrt` then `ret`, in a `tailcc` function with stacked
arguments, into a branch to the C function, which does not pop them: the
stack was 16 bytes off from then on. The board pass now makes every call to
a C function `notail` on ARM (`selfhost/board.elya`). Every board program
agrees again on both boards (76 of 76, the three float programs included).

## F9. trunc, round, copysign, fmod, exp2, asinh, acosh, atanh (built)

`trunc` and `round` (halves away from zero, as C's) keep the sign, so
`round(-0.25)` is -0.0. `copysign` moves the sign bit. `fmod` is exact:
both magnitudes as integer mantissa and exponent, the remainder by long
division ten bits at a time (below 2^63 throughout), scaled back once and
given x's sign; NaN for an infinite x, a zero y or a NaN, x for an infinite
y. `exp2(x)` is `fpow(2.0, x)`. `asinh`, `acosh`, `atanh` are fdlibm's.
Against glibc on 17,219 arguments (24,219 calls with the 7,000 pairs):
trunc, round, fmod and copysign equal bit for bit; exp2, acosh and atanh
within one ulp of the truth; asinh within one ulp but one argument at 1.10
(0.49994620763714076, where fdlibm's formula meets log1p's own error; glibc
uses another method).

## F10. A local is no edge in the call graph

Writing the accuracy program found a bug in both compilers. Inference types
mutually recursive functions together (an SCC of the call graph), and the
graph took every name in a body as an edge to the function of that name,
locals included. elya/math's `log1p` binds a local `c0`; a program with its
own `fn c0` that called `math.asinh` put `c0`, `asinh` and `log1p` in one
group, so the module's pure functions shared the program's `IO` and the
import failed with E0606. The graph now leaves out a name a `let` (for what
follows it), a pattern, a parameter or a handler's binder introduces, in
`src/types.rs` and `selfhost/check.elya` alike. Every golden expectation
recorded from Rust is unchanged; `tests/golden/module_local_is_no_edge.elya`
keeps the case.
