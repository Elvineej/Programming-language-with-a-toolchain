# The network, and many computers

## Work shared out

`elya/many` runs a program as several copies, here or on several computers:

```elya
import elya/many / {Many, IO}

fn body() / {Many} -> Frozen(Float) { many.numbers(1000, fn(i: Int) { simulate(i) }) }
pub fn main() {
  let xs = many.work(8, 0, body)     // eight more copies on this computer
  …
}
```

`many.numbers(n, f)` gives `f(0)` to `f(n - 1)`, and `many.texts` does it for texts. `f` can have no effects, so
it does not matter which copy finds which, or if two do: the answer is always the same.

For more computers, give a port: `many.work(8, 7345, body)` prints a line such as

```
to join, on another computer: ELYA_JOIN="<this computer's name or address>:7345 3f…" and this program
```

Start the same program there with `ELYA_JOIN` set to that, whenever you like. A computer that is switched off or
hangs costs time and nothing else: what it had is given to another. The answers come to the first copy, which alone
goes on after `work`.

- What is before `work` in the program happens in every copy.
- It pays when each `f(i)` takes a millisecond or more. On one computer, `array.build` already uses every core for
  plain numbers ([parallel](parallel.md)).
- The key keeps strangers out but nothing is encrypted: use it in a network you trust.
- `many.alone(body)` does it all in one program, for a test.

## A small web server

```elya
import elya/net / {IO}
pub fn main() {
  let d = net.listen(8000)
  net.serve(d, fn(r: Request) { match r { Request(how, path, body) -> Reply(200, "text/html", "<p>You asked for " <> path) } })
}
```

`Last(reply)` answers and ends `serve`; `net.serve_from(d, start, f)` hands something on from one answer to the next.
`serve` answers this computer only; `net.listen_far` and `net.serve_far` are for others too. It answers one at a time,
which is right for a tool's page and not for a public site. `net.get(host, port, path, ms)` asks another such server;
there is no `https`.

## Two programs in touch

`net.connect(host, port, ms)` and `net.accept(door, ms)` give a `Link`. `net.tell(l, text)` sends a text and
`net.hear(l, ms)` gets one whole: `Got(text)`, `GotLate` when nothing came in that time, `GotEnd` when the other has
gone. `net.send` and `net.next_line` are for programs that speak in lines, `net.send_floats` and `net.take_floats`
for numbers as they are.

`net.start(Word("program", Word("argument", WordsEnd)))` starts a program and goes on; `net.status` is -1 while it
runs, and `net.stop` ends it.
