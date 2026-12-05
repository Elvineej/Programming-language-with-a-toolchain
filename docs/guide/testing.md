# Testing and debugging

A computation that performs an effect does not decide how its requests are
answered. That makes effects useful for testing: the same program can run
against the outside world, against a handler that gives known answers, or
against a recording of an earlier run.

A test double is an ordinary handler. There is no separate mocking mechanism,
and the program under test need not know that it is being tested.

See the [effects guide](effects.md) for the mechanics of handlers and
`resume`, and the [modules guide](modules.md) for effect grants on imports.

Every program below is a complete file in [`testing/`](testing/). Run one
from the repository root with

```sh
cargo run -p elya-cli -- run docs/guide/testing/01_test_double.elya
```

or `elya run docs/guide/testing/01_test_double.elya` with the `elya` binary.

The output shown is what the program prints. `elya run --value` also
prints the value returned by `main`.

## 1. A handler as a test double

A function that asks for a price need not know where the price comes from.
One handler can give it a known price; another can give it the same price
and remember what the function asked for.

[`01_test_double.elya`](testing/01_test_double.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Price {
  fn quote(quantity: Int) -> Int
}

type Requests {
  NoRequests,
  Request(Int, Requests)
}

type Observed {
  Observed(Int, Requests)
}

fn total(quantity: Int) / {Price} -> Int {
  quantity * quote(quantity)
}

fn print_requests(requests: Requests) / {IO} -> Unit {
  match requests {
    NoRequests -> Unit
    Request(n, rest) -> {
      io.println("asked for: " <> int.to_string(n))
      print_requests(rest)
    }
  }
}

pub fn main() {
  let result = handle {
    total(6)
  } with {
    Price.quote(quantity) -> resume(7)
    return(x) -> x
  }
  io.println(if result == 42 { "test: passed" } else { "test: FAILED" })

  let observed = handle {
    total(6)
  } with {
    Price.quote(quantity) -> {
      match resume(7) {
        Observed(x, rest) -> Observed(x, Request(quantity, rest))
      }
    }
    return(x) -> Observed(x, NoRequests)
  }

  match observed {
    Observed(x, requests) -> {
      io.println("result: " <> int.to_string(x))
      print_requests(requests)
    }
  }
}
```

Output:

```text
test: passed
result: 42
asked for: 6
```

The first handler gives `total` a known answer, so the test can check its
result without consulting a price service. The second answers the same
question but also returns the requests it received.

The handler's result need not have the body's type: the body returns an
`Int`, while the second handler returns an `Observed`. A test can therefore
check both what the program returned and what it asked the world to do.

## 2. Recording what a program did

A handler can observe an operation and then perform it again. Its clause runs
outside the handler itself, so the repeated operation reaches a handler
farther out.

This lets a recorder sit between a program and the handler that answers it,
without changing either one's meaning.

[`02_operation_log.elya`](testing/02_operation_log.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Store {
  fn stock(item: String) -> Int
  fn sell(item: String, quantity: Int) -> Unit
}

type Entries {
  End,
  Entry(String, Entries)
}

type Logged {
  Logged(Int, Entries)
}

fn buy(item: String, quantity: Int) / {Store} -> Int {
  let available = stock(item)
  let sold = if quantity < available { quantity } else { available }
  let _ = sell(item, sold)
  sold
}

fn record(body: fn() / {Store} -> Int) / {Store} -> Logged {
  handle {
    body()
  } with {
    Store.stock(item) -> {
      let n = stock(item)
      match resume(n) {
        Logged(x, rest) -> Logged(x, Entry("stock " <> item, rest))
      }
    }
    Store.sell(item, quantity) -> {
      let _ = sell(item, quantity)
      match resume(Unit) {
        Logged(x, rest) ->
          Logged(x, Entry("sell " <> item <> " " <> int.to_string(quantity), rest))
      }
    }
    return(x) -> Logged(x, End)
  }
}

fn print_log(entries: Entries) / {IO} -> Unit {
  match entries {
    End -> Unit
    Entry(line, rest) -> {
      io.println(line)
      print_log(rest)
    }
  }
}

pub fn main() {
  let logged = handle {
    record(fn() { buy("tea", 3) + buy("cake", 2) })
  } with {
    Store.stock(item) -> resume(if item == "tea" { 10 } else { 1 })
    Store.sell(item, quantity) -> resume(Unit)
    return(x) -> x
  }

  match logged {
    Logged(x, entries) -> {
      io.println("sold: " <> int.to_string(x))
      print_log(entries)
    }
  }
}
```

Output:

```text
sold: 4
stock tea
sell tea 3
stock cake
sell cake 1
```

The outer handler answers the stock requests and accepts the sales. The
inner handler forwards each operation and saves a description of it.

The return clause starts with an empty log. Each operation adds its entry
as the resumed computation returns, putting its own entry before the
entries of the rest of the computation. The resulting list is therefore
in the order the operations were performed, not the reverse.

There are no mutable variables here. The log is data returned by the
handler, so a test can inspect it without printing anything. This example
prints it to make the order visible.

## 3. Recording and replaying user effects

The standard module `elya/replay` does the same work generically. Its
`record` handler uses `with any` to observe a computation's user effects,
forward them to their handlers outside, and save their arguments and answers.

Its `replay` handler answers the operations from a trace instead. The
handlers that originally answered them are no longer needed.

[`03_replay_library.elya`](testing/03_replay_library.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import elya/replay

effect Input {
  fn read_number(key: Int) -> Int
}

fn calculate(key: Int) / {Input} -> Int {
  read_number(key) + 1
}

fn report(result: Replayed(Int)) / {IO} -> Unit {
  match result {
    Replayed(x) -> io.println("replayed: " <> int.to_string(x))
    Diverged(asked, held) ->
      io.println("diverged: asked " <> asked <> ", held " <> held)
    Unconsumed(x, rest) ->
      io.println("entries left: " <> int.to_string(replay.size(rest)))
  }
}

pub fn main() {
  let recorded = handle {
    replay.record(fn() { calculate(7) })
  } with {
    Input.read_number(key) -> resume(41)
    return(x) -> x
  }

  match recorded {
    Recorded(x, trace) -> {
      io.println("recorded: " <> int.to_string(x))
      io.println(replay.text(trace))
      report(replay.replay(fn() { calculate(7) }, trace))
      report(replay.replay(fn() { calculate(8) }, trace))
    }
  }
}
```

Output:

```text
recorded: 42
elya trace 1
Input.read_number(7) = 41

replayed: 42
diverged: asked Input.read_number(8), held Input.read_number(7)
```

`replay.record(body)` returns `Recorded(value, trace)`. The trace remembers
both the question and its answer. `replay.replay(body, trace)` returns one
of three constructors:

- `Replayed(value)`: the body finished and used every entry.
- `Diverged(asked, held)`: the next question did not match, or the trace
  ended before the body did.
- `Unconsumed(value, rest)`: the body finished with entries left over.

The second replay asks for key `8` instead of `7`. Even though the answer
would have the right type, it belongs to a different question and is
not used.

`replay.text(trace)` writes a trace as text, `replay.parse(text)` reads it
back, and `replay.size(trace)` counts its entries. The text already ends
with a newline, so printing it with `io.println` produces the blank line
shown above.

A library replay concerns user effects, not the built-in `IO` effect.
A `with any` handler cannot intercept `IO`. For recording the evaluator's
host operations, use the command-line recorder.

## 4. Recording and replaying a run from the command line

The evaluator can record answers from the host without the program
installing a recording handler. This is useful when investigating a
program whose behaviour depends on time, input, files or arguments.

[`04_host_trace.elya`](testing/04_host_trace.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn main() / {IO} -> Unit {
  let _ = time.sleep_ms(0)
  let n = io.arg_count()
  io.println("arguments: " <> int.to_string(n))
}
```

Output:

```text
arguments: 0
```

Record the run:

```sh
elya run --record testing.trace docs/guide/testing/04_host_trace.elya
```

The program runs against the real host and prints the output above.
A file named `testing.trace` is written in the current directory
(replacing a file of that name if one already exists).

Trace:

```text
elya trace 1
time.sleep_ms(0) = Unit
io.arg_count() = 0
```

Replay that run:

```sh
elya run --replay testing.trace docs/guide/testing/04_host_trace.elya
```

It prints the same output. Replay reads the existing trace; it does not
write another one or carry out the recorded sleep.

A trace starts with `elya trace 1`. Each following entry is a line of the
form `question = answer`, with the operation's arguments in the question.
Strings use quoted, escaped literals. Answers are decoded at their
operation's answer type.

The host recorder records `time.now_ms`, `time.sleep_ms`, `io.read_file`,
`io.file_exists`, `io.write_file`, `io.read_stdin`, `io.arg_count`, `io.arg`,
`io.run` and `io.os` when they return successfully. It does not record
`io.println` or `io.exit`.

Output is produced anew during replay. Recorded file writes, sleeps and
subprocess calls are not carried out again; their recorded answers are
used instead. The trace is not a recording of every instruction or of
everything written to standard output.

A recording can also take program arguments after `--`:

```sh
elya run --record testing.trace docs/guide/testing/04_host_trace.elya -- one two
elya run --replay testing.trace docs/guide/testing/04_host_trace.elya
```

Both runs now print `arguments: 2`. The second command must not supply
program arguments: the replay takes its answers from the trace.

To see a divergence, record the first run again (without arguments), then
change `time.sleep_ms(0)` to `time.sleep_ms(1)` in `testing.trace`, leaving
the program unchanged. Replaying it is refused:

Divergence:

```text
[E0300] Error: replay diverged at entry 1: the program asked `time.sleep_ms(0)`, the trace holds `time.sleep_ms(1)`
```

The diagnostic also points to the operation in the program. Entry numbers
start at one and do not count the trace's header.

Replay also refuses an exhausted trace, an answer of the wrong type,
or a normally completed run with unread entries.

Keep traces that contain input or file contents private when those
contents are private: a trace stores the answers themselves.

## 5. Testing with the standard clock and console

The standard library supplies effects for programs that need time or
text output without needing the host's full `IO` capability.

`elya/clock` declares `WallClock`, whose operation is `wall_clock_ms()`.
`elya/console` declares `Console`, whose operation is
`console_line(text: String)`.

The clock can be fixed at a known reading and the console's lines can
be captured as data.

[`05_fixed_clock.elya`](testing/05_fixed_clock.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import elya/clock / {WallClock}
import elya/console / {Console}

fn expired(deadline: Int) / {WallClock} -> Bool {
  wall_clock_ms() >= deadline
}

fn report(deadline: Int) / {WallClock, Console} -> Unit {
  let message = if expired(deadline) { "expired" } else { "not expired" }
  console_line(message)
}

pub fn main() {
  let captured = console.captured(fn() {
    clock.fixed(1000, fn() {
      let _ = report(1001)
      let _ = report(1000)
      report(999)
    })
  })

  match captured {
    ConsoleCaptured(x, text) ->
      io.println(if text == "not expired\nexpired\nexpired\n" {
        "deadline test: passed"
      } else {
        "deadline test: FAILED"
      })
  }

  let elapsed = clock.stepping(10, 5, fn() {
    let start = wall_clock_ms()
    wall_clock_ms() - start
  })
  io.println("elapsed: " <> int.to_string(elapsed))
}
```

Output:

```text
deadline test: passed
elapsed: 5
```

The fixed clock answers `1000` every time. The test covers a deadline
before, at and after that reading, without waiting for time to pass.

`console.captured(body)` returns `ConsoleCaptured(value, text)`, with
each captured line terminated by a newline. The test compares that
text with what the program should have written.

`clock.stepping(start, step, body)` answers the first reading with
`start`, the next with `start + step`, and so on. It can test a
computation that measures elapsed time without sleeping.

Other standard handlers include `clock.shifted(delta, body)`,
`console.silenced(body)`, `console.prefixed(prefix, body)`,
`console.limited(n, body)` and `console.counted(body)`.

For a real run, `elya/host` supplies `host.clock(body)` and
`host.console(body)`. Importing that module requires `/ {IO}`.
The functions under test can still be written against `WallClock`
and `Console` rather than the host itself.

The clock and console imports above grant their respective effects:
some of their exported handlers forward operations, even though the
fixed and capturing handlers used in this test do not.

## 6. Looking at what the compiler sees

When a program does not behave as expected, first check what the
compiler has understood. Three dump commands show different stages
of the compiler.

[`06_compiler_view.elya`](testing/06_compiler_view.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

fn twice(n: Int) -> Int {
  n * 2
}

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(twice(21)))
}
```

Output:

```text
42
```

Run the parser alone:

```sh
elya parse --dump docs/guide/testing/06_compiler_view.elya
```

It prints the syntax tree and parsing diagnostics. Use it when
investigating how an expression, pattern or declaration was parsed.
It does not load and check the program's imports.

Run the checker:

```sh
elya check --dump docs/guide/testing/06_compiler_view.elya
```

It prints each top-level function's generalized type, followed by
the types of individual nodes and the checker's diagnostics.

Check dump (first two lines):

```text
scheme main fn() / {IO} -> Unit
scheme twice fn(Int) -> Int
```

The first line says that `main` performs `IO`. The second says that
`twice` takes an `Int`, returns an `Int`, and is pure. A pure function's
printed type omits the empty effect row.

The following `type` lines have the form `type start end type`,
where `start` and `end` are byte offsets in the source (the resolved,
merged source when modules are involved).

Finally, look at the typed Core representation:

```sh
elya core --dump docs/guide/testing/06_compiler_view.elya
```

Core is the intermediate representation the compiler lowers a
checked program to. Its typed dump is useful when investigating
what the back end receives, rather than what the parser read.

None of these three commands runs `main`.

For ordinary testing, `elya check file.elya` is enough to find
front-end errors. Reach for the dumps when you need to see why.

## Further reading

The repository's larger examples:
[handler-based testing and replay](../../examples/05_replay.elya),
[virtual clocks and timers](../../examples/08_timers.elya) and
[operation-generic recording](../../examples/09_record_any.elya).

The standard modules
[`elya/replay`](../../src/std/replay.elya),
[`elya/clock`](../../src/std/clock.elya),
[`elya/console`](../../src/std/console.elya) and
[`elya/host`](../../src/std/host.elya) are themselves written in Elya.

The repository's tests include
[handler-based replay](../../tests/replay.rs),
[host traces](../../tests/trace.rs),
[standard replay](../../tests/std_replay.rs),
[standard capabilities](../../tests/std_capabilities.rs) and
[checker dumps](../../tests/check_dump.rs).
