# Keeping track of what you tried

`elya/runs` keeps each try with what it was made with and how it went, and shows them side by side. The work performs `Runs`:

```elya
import elya/runs / {Runs, IO}

fn train(rate: Float, step: Int) / {Runs} -> Unit {
  …
  note("error", step, error)
}
pub fn main() {
  runs.keep("runs.jsonl", "slow", runs.with_number("rate", 0.01, runs.none()), fn() { train(0.01, 0) })
  runs.keep("runs.jsonl", "fast", runs.with_number("rate", 0.1, runs.none()), fn() { train(0.1, 0) })
  runs.report("runs.jsonl", "runs.html")
}
```

`runs.html` has a table of all runs and a chart for each name, one line a run. The file has a line of JSON for each run, so other programs can
read it. `runs.printed(body)` prints the notes instead, and `runs.noted(body)` gives them back, for a test.

`elya/json` reads and writes JSON: `json.read(text)` says what is wrong and where, `json.parse` is for text that is right, and
`json.at(j, "name")`, `json.item(j, i)`, `json.text(j, otherwise)`, `json.number(j, otherwise)` look in.
