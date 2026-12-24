# Models with chance (design)

Date: 2026-12-24. Status: done (phase 7).

- **C1.** `effect multi Chance { draw(Dist) -> Float; weigh(Float) }`. Everything else is made of the two.
- **C2, `every`** resumes each draw once for each value (`with multi`): exact.
- **C3, `guess`**: runs from the model's own draws, weighed (importance sampling).
- **C4, `believe`**: a walk (Metropolis and Hastings) on the list of draws. A step picks one draw, makes it anew or moves it (by a width of its kind, times
  from 1 to 1/1000), and runs the model again with the others kept as long as they are of the same kind in the same place. The rule for keeping the new
  run counts the draws that came and went, so a model may draw more or fewer than before.
- **C5, `Results`** is a list with weights for all of them.

## Checks

Beside exact answers: dice; a coin; a normal mean; a gamma rate with Poisson counts; how many numbers a sum had (the draws' count changes): golden
`chance_models`.

Not here: slopes for the walk (`elya/learn` could give them); several walks and whether they agree.
