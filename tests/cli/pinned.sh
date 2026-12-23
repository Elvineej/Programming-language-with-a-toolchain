# Arrays C keeps between calls (spec 2026-12-23-elya-pinned): written by C
# after its first call has returned and the heap has been collected many
# times; read back when unpinned; one forgotten refused.
cat > keep.c <<'C'
#include <stdint.h>
static double *kept; static int64_t kept_n;
static float *kf;
void keep(double *xs, int64_t n) { kept = xs; kept_n = n; }
void bump(double by) { for (int64_t i = 0; i < kept_n; i++) kept[i] += by; }
double first(void) { return kept[0]; }
void keepf(float *xs) { kf = xs; }
void bumpf(void) { kf[0] *= 2; }
C
clang -c keep.c -o keep.o
echo "clang $?"
cat > use.elya <<'E'
import elya/pinned / {IO}
type List(a) { Nil, Cons(a, List(a)) }
extern fn keep(borrow xs: Pinned(Float), n: Int)
extern fn bump(by: Float)
extern fn keepf(borrow xs: Pinned(Float32))
extern fn bumpf()
fn fill(xs: Array(Float), i: Int, n: Int) -> Array(Float) { if i == n { xs } else { fill(array.push(xs, float.of_int(i)), i + 1, n) } }
fn list(n: Int, acc: List(Int)) -> List(Int) { if n == 0 { acc } else { list(n - 1, Cons(n, acc)) } }
fn len(xs: List(Int), n: Int) -> Int { match xs { Nil -> n  Cons(_, r) -> len(r, n + 1) } }
fn churn(k: Int, s: Int) -> Int { if k == 0 { s } else { churn(k - 1, s + len(list(20000, Nil), 0)) } }
fn sum(borrow xs: Array(Float), i: Int, s: Float) -> Float { if i == array.length(xs) { s } else { sum(xs, i + 1, s +. array.get(xs, i)) } }
pub fn main() / {IO} {
  let p = pinned.pin(fill(array.new(), 0, 1000))
  let q = pinned.pin(array.push(array.new(), float32.of_float(1.5)))
  keep(p, 1000)
  keepf(q)
  io.println(int.to_string(churn(100, 0)))
  bump(2.0)
  bumpf()
  io.println(int.to_string(churn(100, 0)))
  bump(1.0)
  let xs = pinned.unpin(p)
  io.println(float.to_string(sum(xs, 0, 0.0)))
  let ys = pinned.unpin(q)
  io.println(float32.to_string(array.get(ys, 0)))
}
E
"$ELYA" run use.elya --link keep.o; echo "status $?"
# Nothing reads what is given back: C still may, until then.
cat > last.elya <<'E'
import elya/pinned / {IO}
type List(a) { Nil, Cons(a, List(a)) }
extern fn keep(borrow xs: Pinned(Float), n: Int)
extern fn bump(by: Float)
extern fn first() -> Float
fn list(n: Int, acc: List(Int)) -> List(Int) { if n == 0 { acc } else { list(n - 1, Cons(n, acc)) } }
fn len(xs: List(Int), n: Int) -> Int { match xs { Nil -> n  Cons(_, r) -> len(r, n + 1) } }
fn churn(k: Int, s: Int) -> Int { if k == 0 { s } else { churn(k - 1, s + len(list(20000, Nil), 0)) } }
pub fn main() / {IO} {
  let p = pinned.pin(array.push(array.new(), 1.0))
  keep(p, 1)
  let n = churn(100, 0)
  bump(1.0)
  io.println(int.to_string(n + churn(100, 0)))
  io.println(float.to_string(first()))
  let _ = pinned.unpin(p)
  io.println("done")
}
E
"$ELYA" run last.elya --link keep.o; echo "status $?"
printf 'import elya/pinned / {IO}\npub fn main() / {IO} {\n  let p = pinned.pin(array.push(array.new(), 1.0))\n  io.println("x")\n}\n' > lost.elya
"$ELYA" check lost.elya; echo "status $?"
printf 'type Pinned(a) { Mine(a), Yours }\npub fn main() / {IO} { io.println("x") }\n' > own.elya
"$ELYA" check own.elya; echo "status $?"
printf 'import elya/pinned / {IO}\nextern fn k(borrow p: Pinned(String))\npub fn main() / {IO} { let p = pinned.pin(array.push(array.new(), "a"))\n  k(p)\n  let _ = pinned.unpin(p)\n  io.println("x") }\n' > text.elya
"$ELYA" run text.elya; echo "status $?"
