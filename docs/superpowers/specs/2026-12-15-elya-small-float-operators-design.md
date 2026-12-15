# Elya: float operators on the small floats

Date: 2026-12-15. Roadmap: what type classes were wanted for first ("`+`
on Float32"), done without them for now, in the compiler in Elya.

## O1 Typing

`+.`, `-.`, `*.`, `/.`, unary `-.`, `<.`, `<=.`, `>.`, `>=.`: when the left
operand's type, resolved at that point of inference, is Float32, Float16
or BFloat16, both operands are unified with it and an arithmetic result is
it (a comparison's is Bool). Otherwise Float, exactly as before, so every
program that type-checked keeps its types and diagnostics. A mixed
operation is the ordinary mismatch.

So it depends on the order of inference: `fn f(x, y) { x +. y }` is still
Float's. A class over the operators (a later type-classes slice) lifts
that.

## O2 Code

Before the CPS passes (the pass that inlines), Core's `AddF`, `SubF`,
`MulF`, `DivF`, `LtF`, `LeF` on these types become the type's builtins
(`float32.add`, ...); `GtF`, `GeF` become `lt`, `le` with their operands
bound first, then swapped, so they still run in order; `SubF(-0.0, x)`
(Core's unary minus) becomes `neg`. The builtins already round correctly.

## Checks

`tests/golden/elya-only/small_float_operators.elya` (also a board
program): every operator on Float32, Float16 and BFloat16, overflow to
infinity, operands with effects run in order; its expectation recorded
from the same program written with the builtins, by the compiler before
this change. `small_float_mixed.elya`: Float32 `+.` Float refused.
