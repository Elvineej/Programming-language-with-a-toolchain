# Models with chance

`elya/chance` is for questions such as "seeing this, how likely is that?". A model is an ordinary function that performs `Chance`:
it draws what is not known, and says what was seen.

```elya
import elya/chance / {Chance}

// A coin gave heads 7 times of 10. How fair is it?
fn coin() / {Chance} -> Float {
  let p = chance.beta(1.0, 1.0)        // anything from 0 to 1
  heads(p, 7)
  tails(p, 3)
  p
}
fn heads(p: Float, n: Int) / {Chance} -> Unit { if n == 0 { Unit } else { chance.saw(Flip(p), 1.0)  heads(p, n - 1) } }
```

**To draw**: `normal(middle, off)`, `uniform(from, to)`, `exponential(rate)`, `gamma(shape, rate)`, `beta(a, b)`; `flip(p)` gives a `Bool`;
`below(n)`, `poisson(rate)` and `among(weights)` give an `Int`.
**What was seen**: `saw(dist, value)`, as in `saw(Normal(m, 2.0), 5.3)`; `sure(condition)`.

Three ways to run the same model, each giving `Results`:

| | |
|---|---|
| `chance.every(model)` | every outcome, exactly; for models that draw only from `flip`, `below` and `among` |
| `chance.guess(model, seed, n)` | `n` runs, each weighed by how well it fits what was seen |
| `chance.believe(model, seed, n, apart)` | a walk that stays where it fits, for models where few runs fit; keeps one of every `apart` steps |

`chance.sample(model, seed, n)` just runs it, without looking at what was seen.

```elya
let r = chance.believe(coin, random.seed(1), 10000, 5)
chance.mean(r, fn(p) { p })                    // 0.667
chance.below_which(r, fn(p) { p }, 0.05)       // 0.435: with 95 parts of 100 above
chance.chance_of(r, fn(p) { p >. 0.5 })
```

A model may use `if`, recursion and your own types freely, also where how much it draws depends on what it drew. For `guess`,
`chance.worth(r)` says how many equal runs the results are worth: when that is small, use `believe`.
