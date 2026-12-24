# Symbolic maths (design)

Date: 2026-12-24. Status: done (phase 7).

- **Y1, one form.** A sum is terms in order, each a fraction times what is no number; a
  product is factors in order, each to a power that is itself an expression. Like terms
  and factors are one. A number common to a sum's terms is taken out where the sum is a
  factor. So two expressions that differ by order, gathering or common numbers are the
  same value, and `equal` is a comparison.
- **Y2, only what is always so** is done unasked. `(x^2)^(1/2)` stays; a number above 0 comes
  out of a root; brackets stay until `expand`.
- **Y3, roots of numbers**: whole roots come out, by trying up to 1,000.
- **Y4, integrals** by table on something linear, and by parts for a polynomial times `exp`,
  `sin`, `cos`, a power, `log`. What is not found is said, never guessed.
- **Y5, `solve`** to the second degree, exactly, with names in the numbers in front.
- **Y6, text** both ways: `read(to_string(a))` is `a`.

Tried: 24,000 random expressions. The value of each, of its expansion, derivative, integral
and solutions agrees with Python's at three places, and its text reads back the same.

Not here: factoring; higher degrees; systems; limits; series; assumptions about names.
