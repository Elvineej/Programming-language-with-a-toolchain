# Extern functions: calling C

Status: X1-X5 built, in the compiler in Elya only. The long roadmap's
"C interface", the first of the language basics after the maths: GPU
interfaces, native scientific libraries and Python all reach Elya through
it.

## X1. The declaration

    extern fn sqrt(x: Float) -> Float
    extern "llabs" fn magnitude(x: Int) -> Int
    pub extern fn tick(n: Int)

At the top level, with no body. The C function's name is the Elya name, or
the string after `extern`. Every parameter needs a type; the result is Unit
when none is written. `extern` is a word only before `fn` (or before a
string and `fn`) at the top level, so `extern` stays a usable name
elsewhere, and no program that parsed before parses differently.

## X2. What it means

An extern function is an ordinary Elya function whose body is the C call:
the parser gives it the body `$extern.c_name(x, ..)`. So it can be passed as
a value, made `pub` and imported like any function, and nothing else in the
compiler needed a new kind of declaration. The checker types the call as
performing `IO` (C may do anything), its result a fresh type the
annotation fixes; a pure function that calls it is an error as for any
`IO`.

## X3. The types

Int is C's `int64_t`, Float its `double`; the result may also be Unit
(`void`). The back end refuses any other type by name when the program is
built ("extern function `f`'s parameter: Int or Float"); strings, buffers
and arrays come later, with a decision on who owns the memory. (C's `int`
and `long` are not 64 bits everywhere: bind `llabs`, not `labs`.)

## X4. The call and the link

The back end declares each extern function once, by its first call's
types, and calls it with the C convention: a Float argument's bits made a
`double`, a Float result's made bits again. A C function allocates nothing
of Elya's heap, so no roots are pushed around it. Hosted builds now link
the math library (`-lm`, Linux and macOS), and `--link <arg>` (for `build`
and `run`, repeatable) hands the linker anything more: `-lfoo`, `foo.o`,
`-L<dir>`. A board build gives the `--link` arguments to its link too.

## X5. Tests, with Rust's compiler frozen

Rust's compiler does not have extern functions and will not: it is frozen
while it is retired. Golden programs that use what only the compiler in
Elya has live in `tests/golden/elya-only/`: `scripts/golden.sh` runs them
with the rest, and records their expectations with `--write` (spec
2026-12-12-elya-golden-write); Rust's golden tests read the top level only.

- `extern_c_math`: libm functions whose results are exact everywhere
  (`sqrt`, `fabs`, `floor`, `fmod`, `hypot(3, 4)`), `llabs` under another
  name, and `sqrt` passed to a function as a value;
- `extern_in_handlers`: called in a handler's clause, a closure and a
  recursive function;
- `extern_needs_types`: a parameter with no type, rejected.

`tests/cli/extern_link.sh` compiles a C file with clang and links it with
`--link` into `run` and `build`: an Int and Float mix, a Unit result, state
kept on the C side; without the object the build fails; a String
parameter is refused by name.
