# What `gpu.build` cannot do is said when the program is built (spec
# 2026-12-24-elya-kernels N5); `array.build` of the same is a loop.
cat > a.elya <<'E'
fn go(n: Int) -> Int { if n == 0 { 0 } else { 1 + go(n - 1) } }
pub fn main() { io.println(int.to_string(array.get(HOW.build(3, fn(i) { go(i) }), 2))) }
E
cat > b.elya <<'E'
pub fn main() { io.println(array.get(HOW.build(3, fn(i) { int.to_string(i) }), 2)) }
E
cat > c.elya <<'E'
fn made(f: fn(Int) -> Int) -> Array(Int) { HOW.build(3, f) }
pub fn main() { io.println(int.to_string(array.get(made(fn(i) { i + 1 }), 2))) }
E
# One picked while the program runs; c's is written out where it is called
# (spec 2026-12-24-elya-shader S2).
cat > d.elya <<'E'
fn made(f: fn(Int) -> Int) -> Array(Int) { HOW.build(3, f) }
fn pick(n: Int) -> fn(Int) -> Int { if n > 0 { fn(i: Int) { i + n } } else { fn(i: Int) { i * n } } }
pub fn main() { io.println(int.to_string(array.get(made(pick(io.arg_count() + 1)), 2))) }
E
for f in a b c d; do for how in gpu array; do sed "s/HOW/$how/" $f.elya > p.elya; "$ELYA" run p.elya 2>&1; echo "$how: status $?"; done; done
