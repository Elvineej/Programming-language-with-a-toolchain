# Tensors and learning (design)

Date: 2026-12-24. Status: done (phase 7).

- **T1.** `Tensor(Size, Frozen(Float))`; a size always has four parts, leading ones 1, so one rule makes any two go together.
- **T2.** Every operation is one `array.build` over a kernel, so it runs on every core. Two operands of one size take a shorter way.
- **L1, learning is an effect.** An operation of `elya/learn` calculates with `elya/tensor` and performs `taped`, with a function for each operand
  that says what a change of the result asks of it. `slopes` handles it, keeping the tape, then goes back through it once. An operation on
  what is only `given` leaves nothing on the tape.
- **R1, `elya/random`**: number i of a seed by a mixing function of 64 bits (splitmix's), so any order gives the same; `split` for streams.

## Checks

Every operation against NumPy (worst difference 2e-15, a product of 600 by 600 in 86 ms on two cores); every slope against moving each number a little (golden
`learn_slopes`); 100,000 normal numbers by Kolmogorov and Smirnov's test (p 0.69). Handwritten digits, 1,500 to learn from: 294 of 297 others
right (scikit-learn's: 293).

Not here: `Float32`; sizes in types; the card (`gpu.build`).
