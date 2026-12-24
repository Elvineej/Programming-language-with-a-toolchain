# Tensors of 32 bits, and on the card (design)

Date: 2026-12-24. Status: done.

- **T1.** A `Tensor` holds `Nums`: `Doubles` or `Singles`. `tensor.single(t)` asks for 32 bits; what is made of one with 32 has 32, so a model
  whose weights are single is so throughout, and `learn` and `shaped` needed no change. Sums over a whole tensor are added in 64.
- **T2, one text for both.** The operations are written once, over a class `Flt` with instances for both kinds, and each is compiled twice.
- **T3, the card.** `dot`, `conv` and its two ways back use `gpu.build` for singles where there are more than eight million products. Smaller ones
  would lose more to the copying. Without a card it is the cores, as always.
- **T4, vectors in kernels.** `kernel.elya` takes `Vector(Float, n)` and `Vector(Float32, n)` up to 16, as their words: `load` (asked about once), `splat`,
  `of`, `get` at a known place, `sum` and arithmetic. The rows of a product are 4 doubles or 16 singles at a time: 142 ms before for 700 by 700,
  93 now, and 52 in 32 bits, on two cores.
- **T5.** `vector.load` reads a `Frozen` too. A short function that hands a function on to `array.build` is written out where it is called, as those that hand
  one to `gpu.build` were, so `tensor.matrix(r, c, f)` is made on every core.

Not here: keeping a tensor on the card from one operation to the next.
