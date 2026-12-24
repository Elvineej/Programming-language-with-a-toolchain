# `run --jit` (spec 2026-12-24-elya-jit): the same output, status and
# arguments as an ordinary run's; nothing left beside the program; a loop
# whose code is replaced while it runs; functions of every shape.
cat > p.elya <<'E'
type List(a) { Nil, Cons(a, List(a)) }
effect Ask { fn ask(n: Int) -> Int }
fn upto(n: Int, acc: List(Int)) -> List(Int) { if n == 0 { acc } else { upto(n - 1, Cons(n, acc)) } }
fn map(f: fn(a) -> b, xs: List(a)) -> List(b) { match xs { Nil -> Nil  Cons(x, r) -> Cons(f(x), map(f, r)) } }
fn sum(xs: List(Int), t: Int) -> Int { match xs { Nil -> t  Cons(x, r) -> sum(r, t + x) } }
fn turns(n: Int, t: Int) -> Int { if n == 0 { t } else { turns(n - 1, (t * 31 + sum(map(fn(x) { x * n }, upto(9, Nil)), 0)) % 1000003) } }
fn asked(n: Int, t: Int) / {Ask} -> Int { if n == 0 { t } else { asked(n - 1, (t + ask(n)) % 1000003) } }
fn even(n: Int) -> Bool { if n == 0 { True } else { odd(n - 1) } }
fn odd(n: Int) -> Bool { if n == 0 { False } else { even(n - 1) } }
fn half(n: Int, x: Float) -> Float { if n == 0 { x } else { half(n - 1, x *. 0.5 +. 1.0) } }
pub fn main() / {IO} {
  io.println(int.to_string(turns(300000, 7)))
  io.println(int.to_string(handle { asked(400000, 0) } with { Ask.ask(n) -> resume(n * 3) }))
  io.println((if even(3000001) { "even" } else { "odd" }) <> " " <> float.to_string(half(90000, 3.0)))
  io.println(if io.arg_count() == 2 { io.arg(0) <> "|" <> io.arg(1) } else { "no arguments" })
  io.eprintln("to stderr")
  io.exit(if io.arg_count() == 2 { 7 } else { 0 })
}
E
"$ELYA" run p.elya > a 2> ae; echo "status $?"; "$ELYA" run p.elya --jit > b 2> be; echo "status $?"
cat b be; cmp a b && cmp ae be && echo "as an ordinary run"
ELYA_JIT_OFTEN=1 "$ELYA" run p.elya --jit -- "one two" x > c 2>&1; echo "status $?"; tail -n 2 c
printf 'fn f(n: Int) -> Int { 10 / n }\npub fn main() { io.println(int.to_string(f(io.arg_count()))) }\n' > z.elya
"$ELYA" run z.elya --jit; echo "status $?"
printf 'pub fn main() { io.println(1) }\n' > bad.elya; "$ELYA" run bad.elya --jit 2> /dev/null; echo "status $?"
"$ELYA" build p.elya --jit > /dev/null 2>&1; echo "build: status $?"
"$ELYA" run p.elya --jit --link -lm; echo "status $?"
ls
