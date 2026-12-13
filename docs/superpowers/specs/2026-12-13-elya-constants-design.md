# Constants: compile-time evaluation, first slice

Status: built, in the compiler in Elya only. The long roadmap's
"compile-time evaluation": named values worked out while compiling.

## K1. The declaration

    const width = 640
    const area: Int = width * height
    const tau = 2.0 *. pi

At the top level of a file, in any order. A name is lowercase, in the
values' namespace. An annotation, when written, must be the value's type.
`pub const` is refused for now ("a constant belongs to its file"): a
constant across modules waits for the resolver's tables to hold one.

## K2. What it may be

Literals (Int, Float, String, Bool, Unit), other constants, the unary
`-` and `!`, the arithmetic, comparison, logic (`&&`, `||`, short-
circuiting) and concatenation operators on the types they take, `if` with
a value in each branch, and a block of one value. Anything else (a call, a
local, a match, a handle) is an error (E0110: "a constant is worked out
while compiling..."). Int arithmetic that would overflow, and division by
zero, are errors when compiling, not values. Float arithmetic is the
machine's IEEE double, as at run time. A constant defined through itself
is an error, reported at each constant of the cycle.

## K3. What it means

The parser works every constant out at the end of the file and replaces
each use of its name (a variable not hidden by a parameter, `let`,
pattern, lambda or clause parameter, or handler binder of that name) with
the value's literal, at the use's place. Nothing after the parser sees a
constant, so no other pass changed. A constant that failed is an error
expression where used, so its error is reported once, where it is
defined. A constant named as a function of the file is an error. After a
syntax error the parser's recovery does not stop at `const` (Rust's
parser, frozen, has none, and the two must agree on every program both
read), so a constant declared after an error is skipped with the rest.

## Tests

`tests/golden/elya-only/constants.elya` (order, every operator kind,
strings with escapes, `if`, a negative, Unit, locals and parameters and a
pattern hiding a constant) and `constants_refused.elya` (a cycle, an
overflow, a mistyped annotation, a call, a clash with `main`).

## Next

Constants across modules (`pub const`); calls to pure functions while
compiling (an evaluator in the compiler); constant patterns.
