# elya debug, what is typed coming from a file: steps, breakpoints, values, who called whom, a failure.
cat > part.elya <<'X'
pub fn twice(n: Int) -> Int {
  let d = n + n
  d
}
X
cat > a.elya <<'X'
import part
linear type Box { Box(Array(Int)) }
effect Ask { fn ask(q: String) -> Int }
type List(a) { Nil, Cons(a, List(a)) }
fn sum(xs: List(Int), acc: Int) -> Int {
  match xs {
    Nil -> acc
    Cons(x, rest) -> {
      let next = acc + x
      sum(rest, next)
    }
  }
}
fn fact(n: Int) -> Int {
  if n == 0 {
    1
  } else {
    let r = fact(n - 1)
    n * r
  }
}
fn total() / {Ask} -> Int {
  let a = ask("one")
  let b = ask("three")
  a + b
}
pub fn main() {
  let xs = Cons(1, Cons(2, Nil))
  let s = sum(xs, 0)
  let word = "a\tb\"c\" é"
  let half = 0.5
  let small = float32.of_float(0.1)
  let box = Box(array.push(array.push(array.new(), 7), 8))
  let got = handle { total() } with {
    Ask.ask(q) -> {
      io.println(q)
      resume(string.length(q))
    }
  }
  let add = fn(k: Int) {
    let m = k + got
    m
  }
  io.println(int.to_string(add(part.twice(s))))
  io.println(int.to_string(fact(3)))
  match box { Box(a) -> io.println(int.to_string(array.get(a, 2))) }
}
X
steps() { printf "$1" | "$ELYA" debug a.elya 2>&1; echo "status $?"; }
echo "== steps, a call in tail position, out"
steps 'n\nn\ns\np\n\n\ns\ns\nw\no\nn\np\nb 1\nb 999\nzz\np nope\nq\n'
echo "== breakpoints, deep calls, an effect"
steps 'b 19\nb part:2\nb 36\nb\nc\nw\np q\nc\nw\nd 36\nc\nw\np\nc\nw\np\nc\np\nd\nl 3\nc\nw\np\nc\n'
echo "== the values, next over calls"
steps 'b 34\nc\np\nn\nn\nn\nn\nn\nn\np\nq\n'
