# Vectors given to C as pointers to their elements, and one C makes written
# through a last pointer (spec 2026-12-23-elya-vectors-more).
cat > v.c <<'C'
#include <stdint.h>
double dot(const double *a, const double *b) { double s = 0; for (int i = 0; i < 4; i++) s += a[i] * b[i]; return s; }
void scale(const double *a, double k, double *out) { for (int i = 0; i < 4; i++) out[i] = a[i] * k; }
void upto(int64_t n, int64_t *out) { for (int i = 0; i < 3; i++) out[i] = n + i; }
void halves(float *out) { for (int i = 0; i < 5; i++) out[i] = i / 2.0f; }
int64_t total(const int64_t *a, const float *f) { return a[0] + a[1] + a[2] + (int64_t)f[4]; }
C
clang -c v.c -o v.o; echo "clang $?"
cat > use.elya <<'E'
extern fn dot(a: Vector(Float, 4), b: Vector(Float, 4)) -> Float
extern fn scale(a: Vector(Float, 4), k: Float) -> Vector(Float, 4)
extern fn upto(n: Int) -> Vector(Int, 3)
extern fn halves() -> Vector(Float32, 5)
extern fn total(a: Vector(Int, 3), f: Vector(Float32, 5)) -> Int
fn many(i: Int, acc: Vector(Float, 4)) / {IO} -> Vector(Float, 4) { if i == 0 { acc } else { many(i - 1, scale(acc, 1.0) +. vector.splat(1.0)) } }
pub fn main() / {IO} {
  let a = vector.of(1.0, 2.0, 3.0, 4.0)
  io.println(float.to_string(dot(a, a +. a)))
  io.println(float.to_string(vector.sum(scale(a, 10.0))))
  io.println(int.to_string(vector.sum(upto(5) * vector.splat(2))))
  io.println(int.to_string(total(upto(5), halves())))
  io.println(float.to_string(vector.sum(many(200000, a))))
}
E
"$ELYA" run use.elya --link v.o; echo "status $?"
# Collected at every allocation: what C reads is kept while its result is made.
sed 's/200000/300/' use.elya > less.elya
"$ELYA" build less.elya -o less --native --link v.o; ELYA_GC_STRESS=3 ./less; echo "status $?"
printf 'extern fn bad(a: Vector(Float16, 4)) -> Int\npub fn main() { io.println("x") }\n' > bad.elya
"$ELYA" check bad.elya; echo "status $?"
