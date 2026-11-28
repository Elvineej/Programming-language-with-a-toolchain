# Effects and handlers

Exceptions, generators, asynchronous code, mutable state and input/output are
usually separate features of a language. Elya has one mechanism for all of
them: **algebraic effects and handlers**.

An *effect* names operations a computation may ask for. A *handler* decides
what each request means. The computation does not know how its requests are
answered, so different handlers give the same code different behaviour. Effects
are tracked by the type checker: a user effect cannot silently escape `main`.

Every program below is a complete file in [`effects/`](effects/). Run one from
the repository root with

```sh
cargo run -p elya-cli -- run docs/guide/effects/01_operations.elya
```

or `elya run docs/guide/effects/01_operations.elya` with the `elya` binary.

## 1. Declaring and performing an effect

`effect` declares an effect and its operations. An operation has parameter
types and an answer type, like a function signature, but no body. A computation
performs an operation by calling it by name; there is no `perform` keyword. A
function lists the effects it may perform after `/` in its signature.

[`01_operations.elya`](effects/01_operations.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Pricing {
  fn rate(quantity: Int) -> Int
  fn fee() -> Int
}

fn total(quantity: Int) / {Pricing} -> Int {
  let price = rate(quantity)
  quantity * price + fee()
}

pub fn main() {
  let result = handle {
    total(3)
  } with {
    Pricing.rate(quantity) -> resume(4)
    Pricing.fee() -> resume(2)
    return(x) -> x
  }
  io.println(int.to_string(result))
}
```

Output:

```text
14
```

When `total` calls `rate(3)`, the handler answers `4`; `fee()` is answered `2`,
so the result is `3 * 4 + 2`. The declaration is the interface; the handler is
the policy.

## 2. `handle ... with`, `resume` and the return clause

A `handle { body } with { ... }` expression runs `body` with a handler
installed. Each clause names an operation and binds its arguments. An ordinary
handler handles one effect and must cover every operation it declares.

Inside a clause, `resume(value)` continues the suspended body: `value` becomes
the operation's answer. The optional `return(x)` clause transforms the body's
final value; without it the value passes through unchanged.

[`02_resume_and_return.elya`](effects/02_resume_and_return.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Input {
  fn read_number() -> Int
}

pub fn main() {
  let result = handle {
    read_number() + 3
  } with {
    Input.read_number() -> {
      let answer = resume(10)
      answer + 1
    }
    return(x) -> x * 2
  }
  io.println(int.to_string(result))
}
```

Output:

```text
27
```

Step by step: `read_number()` suspends the body; the clause resumes it with
`10`; the body finishes with `13`; the return clause makes that `26`; `26` is
what `resume(10)` returns inside the clause, which adds one. The argument of
`resume` has the operation's answer type; its result has the handler's result
type, and the two need not be the same.

## 3. Failure: a clause that does not resume

A clause need not resume. When it returns without resuming, the rest of the
body is abandoned and the clause's value is the `handle`'s value: exceptions,
without an exception mechanism. An answer type with no constructors (`Never`)
makes resuming impossible, and an empty `match` turns that answer into any
type.

[`03_failure.elya`](effects/03_failure.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

type Never { }

effect Fail {
  fn fail(reason: String) -> Never
}

fn raise(reason: String) / {Fail} -> a {
  match fail(reason) { }
}

fn divide(a: Int, b: Int) / {Fail} -> Int {
  if b == 0 {
    raise("division by zero")
  } else {
    a / b
  }
}

pub fn main() {
  let result = handle {
    let x = divide(10, 0)
    io.println("unreachable")
    x + 100
  } with {
    Fail.fail(reason) -> {
      io.println("caught: " <> reason)
      0 - 1
    }
    return(x) -> x
  }
  io.println(int.to_string(result))
}
```

Output:

```text
caught: division by zero
-1
```

Neither `unreachable` nor the `+ 100` runs, and the return clause is not
applied to the clause's value. The program performs `Fail` itself on a zero
divisor: Elya's arithmetic traps (overflow, division by zero) are not effects
and cannot be caught.

## 4. Resuming later: generators

A clause can put `resume` inside a lambda and return it: the rest of the
computation then runs whenever the lambda is called. That is a generator.

[`04_generator.elya`](effects/04_generator.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Emit {
  fn emit(value: Int) -> Unit
}

type Step {
  Finished,
  Yielded(Int, fn() -> Step)
}

fn numbers() / {Emit} -> Unit {
  let _ = emit(10)
  let _ = emit(20)
  emit(30)
}

fn generate(body: fn() / {Emit} -> Unit) / {} -> Step {
  handle {
    body()
  } with {
    Emit.emit(value) -> Yielded(value, fn() { resume(Unit) })
    return(x) -> Finished
  }
}

fn drain(step: Step) / {IO} -> Unit {
  match step {
    Finished -> io.println("done")
    Yielded(value, next) -> {
      io.println(int.to_string(value))
      drain(next())
    }
  }
}

pub fn main() {
  let first = generate(fn() { numbers() })
  drain(first)
}
```

Output:

```text
10
20
30
done
```

Handlers are *deep*: resuming reinstalls the handler, so the next `emit` meets
it again. The continuation is one-shot: each `next` is called once.
[`examples/04_async.elya`](../../examples/04_async.elya) builds a round-robin
scheduler the same way.

## 5. State without mutable variables

A handler can answer with a function of the current state, passing the state
from one resumption to the next while the code using it sees only `get` and
`set`.

[`05_state.elya`](effects/05_state.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect State {
  fn get() -> Int
  fn set(value: Int) -> Unit
}

fn increment() / {State} -> Unit {
  set(get() + 1)
}

fn program() / {State} -> Int {
  let _ = increment()
  let _ = increment()
  get()
}

pub fn main() {
  let run = handle {
    program()
  } with {
    State.get() -> fn(s: Int) { resume(s)(s) }
    State.set(value) -> fn(s: Int) { resume(Unit)(value) }
    return(x) -> fn(s: Int) { x }
  }
  io.println(int.to_string(run(40)))
}
```

Output:

```text
42
```

The handler's result is a function from the state to the answer: `get` resumes
with the state and passes the same state on; `set` resumes with `Unit` and
passes the new one; the return clause ignores the final state. The state goes
`40`, `41`, `42`. In `resume(s)(s)` the first call resumes the computation and
the second applies the state-passing function it answered.

## 6. Nested handlers

Handlers nest. An operation goes to the nearest enclosing handler of its
effect, travelling outwards past handlers of other effects.

[`06_nested_handlers.elya`](effects/06_nested_handlers.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Ask {
  fn ask() -> Int
}

effect Scale {
  fn factor() -> Int
}

fn calculate() / {Ask, Scale} -> Int {
  ask() * factor()
}

pub fn main() {
  let result = handle {
    handle {
      calculate()
    } with {
      Ask.ask() -> resume(7)
      return(x) -> x
    }
  } with {
    Scale.factor() -> resume(6)
    return(x) -> x
  }
  io.println(int.to_string(result))

  let inner = handle {
    handle {
      ask()
    } with {
      Ask.ask() -> resume(10)
      return(x) -> x
    }
  } with {
    Ask.ask() -> resume(100)
    return(x) -> x
  }
  io.println(int.to_string(inner))
}
```

Output:

```text
42
10
```

In the first computation the inner handler answers `Ask` and the outer one
`Scale`. In the second, both handle `Ask`, and the inner one wins. A clause
runs outside its own handler, so an operation it performs reaches the next
handler outwards: handlers can intercept, observe and forward
([`examples/05_replay.elya`](../../examples/05_replay.elya) records the answers
another handler gives).

## 7. Multi-shot handlers

An ordinary continuation can be resumed once. Declared `effect multi` and
handled `with multi`, it can be resumed as often as the clause likes, each time
running the rest of the computation again with a different answer.

[`07_multi_shot.elya`](effects/07_multi_shot.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect multi Choice {
  fn choose() -> Int
}

fn square_choice() / {Choice} -> Int {
  let n = choose()
  n * n
}

pub fn main() {
  let result = handle {
    square_choice()
  } with multi {
    Choice.choose() -> {
      let a = resume(2)
      let b = resume(3)
      let c = resume(4)
      a + b + c
    }
    return(x) -> x
  }
  io.println(int.to_string(result))
}
```

Output:

```text
29
```

The clause explores three answers and adds the results, `4 + 9 + 16`. Search
and backtracking are written this way
([`examples/07_search.elya`](../../examples/07_search.elya), the N queens).
Both the declaration and the handler must allow it; resuming twice repeats
the resumed computation's work, and does not undo its output.

## 8. Operation-generic handlers: `with any`

A handler `with any` has one clause, `op(o)`, that receives every operation
(but `IO`'s) as a value `o`. Five builtins read it: `op.name(o)` (the
qualified name), `op.show(o)` (the operation and its arguments as text),
`op.perform(o)` (perform it again, outwards), `op.encode(o, value)` and
`op.decode(o, text)` (an answer to and from text, checked against the
operation's answer type).

[`08_any_handler.elya`](effects/08_any_handler.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Number {
  fn pick() -> Int
}

effect Switch {
  fn enabled() -> Bool
}

fn program() / {Number, Switch} -> Int {
  let n = pick()
  if enabled() { n * 2 } else { n }
}

fn fixed_answers(body) {
  handle {
    body()
  } with any {
    op(o) -> {
      let answer = if op.name(o) == "Number.pick" { "21" } else { "True" }
      resume(op.decode(o, answer))
    }
    return(x) -> x
  }
}

pub fn main() {
  let result = fixed_answers(fn() { program() })
  io.println(int.to_string(result))
}
```

Output:

```text
42
```

This handler answers an `Int` to one effect and a `Bool` to another. A generic
handler is one-shot and is meant for operations whose arguments and answers are
data. [`examples/09_record_any.elya`](../../examples/09_record_any.elya)
records every operation of a program this way.

## 9. `IO` and effect rows

`IO` is the built-in effect of talking to the host (`io.println` performs it).
The runtime handles it; a user handler cannot. A function's *effect row*
follows its parameters:

- `/ {Ask}` admits `Ask`; `/ {Ask, IO}` admits both;
- `/ {}` requires the function to be pure;
- `/ {e}` names a row variable, and `/ {Log | e}` is `Log` and whatever `e` is.

[`09_effect_rows.elya`](effects/09_effect_rows.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Ask {
  fn ask() -> Int
}

fn add_one(n: Int) / {} -> Int {
  n + 1
}

fn run(f: fn() / {e} -> Int) / {e} -> Int {
  add_one(f())
}

fn read_and_report() / {Ask, IO} -> Int {
  let n = ask()
  io.println("answer: " <> int.to_string(n))
  n
}

pub fn main() / {IO} -> Unit {
  let pure = run(fn() { 5 })
  io.println(int.to_string(pure))

  let result = handle {
    run(fn() { read_and_report() })
  } with {
    Ask.ask() -> resume(41)
    return(x) -> x
  }
  io.println(int.to_string(result))
}
```

Output:

```text
6
answer: 41
42
```

`run` does not fix what its argument may perform: its own row follows the
argument's, so it works with a pure callback and with one performing `Ask` and
`IO` (row polymorphism). The handler discharges `Ask`; `IO` remains. A
function with no row written has its effects inferred, which is not the same
as `/ {}`: write a row to document or constrain what a function may do.

## 10. Effect errors

Effects are checked before a program runs. This program performs `Log` with no
handler for it:

[`10_unhandled_error.elya`](effects/10_unhandled_error.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Log {
  fn log(message: String) -> Unit
}

fn greet() / {Log} -> Unit {
  log("hello")
}

pub fn main() {
  greet()
}
```


`elya check docs/guide/effects/10_unhandled_error.elya` rejects it:

```text
[E0420] Error: effect `Log` is never handled
```

followed by the place `Log` is performed and a hint: `main` may perform only
`IO`. Wrapping `greet()` in a handler for `Log` (say, `Log.log(message) -> {
io.println(message)  resume(Unit) }`) fixes it. Other effect errors you may
meet:

| Code | Meaning |
|------|---------|
| E0203 | A clause does not match a declared operation. |
| E0207 | A handler does not cover every operation of its effect. |
| E0420 | An effect is never handled. |
| E0421 | A function declared pure performs an effect. |
| E0423 | Two effect rows do not agree. |
| E0425 | A one-shot continuation was resumed twice (at run time). |
| E0427 | A one-shot effect handled `with multi`. |
| E0429 | A value that may be used once may be captured by a multi-shot handler. |
| E0434 | `IO` handled by `with any`. |
| E0435 | An operation's answer type escapes its clause. |

To find the cause of an effect error, start at the operation that introduces
the effect and follow its callers to the handler that should discharge it.

## Further reading

The repository's larger examples: [cooperative scheduling](../../examples/04_async.elya),
[recording and replay](../../examples/05_replay.elya),
[structured concurrency](../../examples/06_structured.elya),
[backtracking search](../../examples/07_search.elya),
[timers and virtual clocks](../../examples/08_timers.elya),
[operation-generic recording](../../examples/09_record_any.elya) and
[failure and cancellation](../../examples/10_failure.elya).
