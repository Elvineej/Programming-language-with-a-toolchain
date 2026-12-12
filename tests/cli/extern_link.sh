# Extern functions from a C file of the user's (spec
# 2026-12-12-elya-extern-functions): compiled by clang, given to `build` and
# `run` by --link; a Unit result, a Float and Int mixed, a Float32 as C's
# float, state kept in C.
cat > mine.c <<'C'
#include <stdint.h>
static int64_t total = 0;
int64_t add3(int64_t a, int64_t b, int64_t c) { return a + b + c; }
double scale(double x, int64_t k) { return x * (double)k; }
void bump(int64_t n) { total += n; }
int64_t total_now(void) { return total; }
float halve(float x) { return x / 2.0f; }
C
clang -c mine.c -o mine.o
echo "clang $?"
cat > use.elya <<'E'
extern fn add3(a: Int, b: Int, c: Int) -> Int
extern fn scale(x: Float, k: Int) -> Float
extern fn bump(n: Int)
extern fn total_now() -> Int
extern fn halve(x: Float32) -> Float32
pub fn main() {
  io.println(int.to_string(add3(1, 2, 3)))
  io.println(float.to_string(scale(1.5, 4)))
  bump(5)
  bump(20)
  io.println(int.to_string(total_now()))
  io.println(float32.to_string(halve(float32.of_float(5.0))))
}
E
"$ELYA" run use.elya --link mine.o
echo "status $?"
"$ELYA" build use.elya --link mine.o > said
echo "status $?"
sed 's/\.exe$//' said
./use$X
echo "status $?"
"$ELYA" run use.elya > /dev/null 2>&1
echo "without the object: status $?"
# Int, Float and String, and a Unit result: anything else is refused by name.
printf 'extern fn isatty(fd: Bool) -> Int\npub fn main() { io.println(int.to_string(isatty(True))) }\n' > flag.elya
"$ELYA" run flag.elya
echo "status $?"
