# Arrays given to C (spec 2026-12-15-elya-arrays-to-c): an Array(Float) as
# a `double *` and an Array(Int) as an `int64_t *`, not copied; a `borrow`
# array read by C and kept; an owned one written by C and given back as an
# Array result; refusals by name.
cat > arr.c <<'C'
#include <stdint.h>
double sum(const double *xs, int64_t n) { double s = 0; for (int64_t i = 0; i < n; i++) s += xs[i]; return s; }
void scale(double *xs, int64_t n, double k) { for (int64_t i = 0; i < n; i++) xs[i] *= k; }
int64_t isum(const int64_t *xs, int64_t n) { int64_t s = 0; for (int64_t i = 0; i < n; i++) s += xs[i]; return s; }
float fsum(const float *xs, int64_t n) { float s = 0; for (int64_t i = 0; i < n; i++) s += xs[i]; return s; }
C
clang -c arr.c -o arr.o
echo "clang $?"
cat > use.elya <<'E'
extern fn sum(borrow xs: Array(Float), n: Int) -> Float
extern fn scale(xs: Array(Float), n: Int, k: Float) -> Array(Float)
extern fn isum(borrow xs: Array(Int), n: Int) -> Int
extern fn fsum(borrow xs: Array(Float32), n: Int) -> Float32
fn fill(xs: Array(Int), i: Int, n: Int) -> Array(Int) { if i == n { xs } else { fill(array.push(xs, i), i + 1, n) } }
pub fn main() {
  let xs: Array(Float) = array.new()
  let xs = array.push(array.push(array.push(xs, 1.5), 2.0), 4.0)
  io.println(float.to_string(sum(xs, array.length(xs))))
  let xs = scale(xs, array.length(xs), 2.0)
  io.println(float.to_string(sum(xs, array.length(xs))))
  io.println(float.to_string(array.get(xs, 2)))
  let ys = fill(array.new(), 0, 100000)
  io.println(int.to_string(isum(ys, array.length(ys))))
  let zs: Array(Float32) = array.push(array.push(array.new(), float32.of_float(0.5)), float32.of_float(2.25))
  io.println(float32.to_string(fsum(zs, array.length(zs))))
}
E
"$ELYA" run use.elya --link arr.o
echo "status $?"
printf 'extern fn bad(borrow xs: Array(Float)) -> Array(Float)\npub fn main() { io.println("x") }\n' > lent.elya
"$ELYA" check lent.elya > /dev/null 2>&1
echo "a borrowed array given back: status $?"
printf 'extern fn bad(xs: Array(Float16)) -> Int\npub fn main() { let a: Array(Float16) = array.new()\n  io.println(int.to_string(bad(a))) }\n' > f16.elya
"$ELYA" run f16.elya
echo "status $?"
