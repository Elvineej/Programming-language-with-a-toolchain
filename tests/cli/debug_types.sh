# elya debug: values of every kind of type, stepped through; nothing they do to the program shows.
cat > t.elya <<'X'
import elya/bigint
type List(a) { Nil, Cons(a, List(a)) }
type Vec(n: Int, a) { VNil -> Vec(0, a), VCons(a, Vec(n, a)) -> Vec(n + 1, a) }
type Ex(a) { Num(Int) -> Ex(Int), Is(Ex(Int)) -> Ex(Bool), If(Ex(Bool), Ex(a), Ex(a)) }
type Nest(a) { NNil, NCons(a, Nest(List(a))) }
type P { P(Float32, Float16, Float128, Bool, Unit, String) }
class Show(a) { fn show(x: a) -> String }
instance Show(Int) {
  fn show(x: Int) -> String {
    let t = int.to_string(x)
    t
  }
}
fn count(n: Int, xs: List(Int)) -> List(Int) { if n == 0 { xs } else { count(n - 1, Cons(n, xs)) } }
fn eval(e: Ex(a)) -> a {
  match e {
    Num(n) -> n
    Is(x) -> eval(x) == 0
    If(c, x, y) -> if eval(c) { eval(x) } else { eval(y) }
  }
}
pub fn main() {
  let a = VCons(1, VCons(2, VNil))
  let e = If(Is(Num(1)), Num(2), Num(3))
  let n = NCons(1, NCons(Cons(2, Nil), NNil))
  let p = P(float32.of_float(0.1), float16.of_float(1.5), float128.of_float(2.0) +. float128.of_float(1.0), True, Unit, "x")
  let v = vector.of(1.0, 2.0) +. vector.of(0.5, 0.5)
  let long = count(3000, Nil)
  let s = float32.of_float(1.5) +. float32.of_float(0.25)
  let words = array.push(array.push(array.new(), "one"), "two")
  io.println(show(eval(e)))
  io.println(float32.to_string(s) <> array.get(words, 0) <> float.to_string(vector.sum(v)))
}
X
printf 'b 11\nc\np\nw\nd\nb 32\nc\np\nc\n' | "$ELYA" debug t.elya 2>&1 | cut -c1-300; "$ELYA" run t.elya
