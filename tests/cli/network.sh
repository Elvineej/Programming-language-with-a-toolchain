# Two programs in touch, a small web server, and work shared out among copies
# (spec 2026-12-24-elya-net, 2026-12-24-elya-many).
cat > talk.elya <<'E'
import elya/net / {IO}
fn echo(l: Link) / {IO} -> Unit { match net.hear(l, 10000) { Got(s) -> { net.tell(l, "you said " <> s)  echo(l) }  GotLate -> io.println("late")  GotEnd -> io.println("end") } }
fn said(g: Got(String)) -> String { match g { Got(s) -> s  GotLate -> "late"  GotEnd -> "end" } }
fn port_of() / {IO} -> Int { net.whole(io.arg(1), 0, 0) }
pub fn main() {
  if io.arg_count() == 2 && io.arg(0) == "talk" {
    match net.connect("localhost", port_of(), 5000) { NoLink -> io.println("no link")  Linked(l) -> {
      net.tell(l, "héllo\nthere")
      io.println("heard: " <> said(net.hear(l, 10000)))
      net.send_floats(l, array.build(2, fn(i: Int) { if i == 0 { 1.5 } else { -0.1 } }))
      net.close(l)
    } }
  } else { if io.arg_count() == 2 {
    io.println(said(net.get("127.0.0.1", port_of(), "/a?b=c", 10000)))
    io.println(said(net.get("127.0.0.1", port_of(), "/stop", 10000)))
  } else {
    let d = net.listen(0)
    let c = net.start_into("child.txt", Word(io.exe_path(), Word("talk", Word(int.to_string(net.port(d)), WordsEnd))))
    match net.accept(d, 20000) { NoLink -> io.println("nobody came")  Linked(l) -> {
      match net.hear(l, 10000) { Got(s) -> net.tell(l, s <> "!")  _ -> False }
      match net.take_floats(l, 2, 10000) { GotFloats(xs) -> io.println(float.to_string(array.get(xs, 0) +. array.get(xs, 1)))  GotNoFloats -> io.println("?") }
      echo(l)
      net.close(l)
    } }
    match net.accept(d, 100) { Linked(_) -> io.println("?")  NoLink -> io.println("nobody else") }
    ended(c)
    io.println(io.read_file("child.txt"))
    let e = net.start_into("asks.txt", Word(io.exe_path(), Word("ask", Word(int.to_string(net.port(d)), WordsEnd))))
    net.serve(d, fn(r: Request) { match r { Request(how, path, _) -> { io.println(how <> " " <> path)  if path == "/stop" { Last(Reply(200, "text/plain", "bye")) } else { Reply(200, "text/plain", "é for " <> path) } } } })
    ended(e)
    io.println(io.read_file("asks.txt"))
    io.println(int.to_string(string.length(net.secret())))
  } }
}
fn ended(b: Beside) / {IO} -> Unit { if net.status(b) < 0 { time.sleep_ms(10)  ended(b) } else { io.println("status " <> int.to_string(net.status(b))) } }
E
"$ELYA" run talk.elya; echo "status $?"
cat > many.elya <<'E'
import elya/many / {Many, IO}
fn steps(n: Int, k: Int) -> Int { if n == 1 { k } else { steps(if n % 2 == 0 { n / 2 } else { 3 * n + 1 }, k + 1) } }
fn sum(a: Int, b: Int, s: Int) -> Int { if a == b { s } else { sum(a + 1, b, s + steps(a, 0)) } }
fn total(xs: Frozen(Float), i: Int, t: Float) -> Float { if i == frozen.length(xs) { t } else { total(xs, i + 1, t +. frozen.get(xs, i)) } }
fn body() / {Many} -> String {
  let a = many.numbers(30, fn(i: Int) { float.of_int(sum(i * 1000 + 1, i * 1000 + 1001, 0)) })
  let b = many.texts(4, fn(i: Int) { int.to_string(i) <> ": " <> float.to_string(total(a, 0, 0.0)) })
  frozen.get(b, 3)
}
pub fn main() {
  io.println(many.alone(body))
  io.println(many.work(2, 0, body))
}
E
"$ELYA" run many.elya; echo "status $?"
