# Factors and zeros of polynomials (design)

Date: 2026-12-24. Status: done (`std/algebra.elya`).

`symbolic.solve` stopped at the second degree, and nothing took a polynomial apart.

- **A1, `algebra.factor(a, x)`**: `a` as a product of what cannot be taken further apart with fractions in front, exactly. Those there more than
  once are told apart first (Yun). The rest are factored among the numbers up to a prime larger than twice any number a true factor can have in it
  (Mignotte's bound), by degree and then by chance squares (Cantor and Zassenhaus); every true factor is a product of some of these, and each
  candidate is tried by an exact division. So what is given is always right; no lifting from a small prime is needed, as the numbers are `BigInt`s anyway.
- **A2, `algebra.zeros(a, x)`**: every real number where `a` is 0, the least first. `Exact(expression)` for factors of degree 1 and 2, for those in
  `x^k` only, for all cubics (Cardano's roots; by angles where there are three) and for quartics whose resolvent cubic has a fraction for a zero (Ferrari);
  `Near(Float)` for the others, found by halving between the places where the slope is 0, so none is missed.

Not here: zeros that are no real numbers; polynomials with other names in front of the powers (`symbolic.solve` does those of degree 2); quartics that need
the cubic's own roots, which nobody can read.

## Checks

Golden `algebra`. 2,800 products of random polynomials, up to degree 16, against SymPy's factors and roots: no difference.
