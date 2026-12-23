# Parameters that are generic functions (spec 2026-12-23-elya-rank-n) across
# files, and the build's refusal of a function that asks for ever more copies.
cat > m.elya <<'M'
type Pair(a, b) { Pair(a, b) }
pub fn both(f: forall a. fn(a) -> a, x: b, y: c) -> Pair(b, c) { Pair(f(x), f(y)) }
pub fn id(x: a) -> a { x }
M
cat > main.elya <<'M'
import m
fn mine(x: a) -> a { x }
fn on(f: forall z. fn(z) -> z) -> String { match m.both(f, "x", 2) { Pair(a, b) -> a <> int.to_string(b) } }
pub fn main() / {IO} -> Unit { io.println(on(m.id) <> on(mine) <> on(fn(x) { m.id(x) })) }
M
"$ELYA" run main.elya
cat > grow.elya <<'M'
fn grow(f: forall a. fn(a) -> a, n: Int) -> Int { if n == 0 { f(1) } else { grow(fn(x) { f(x) }, n - 1) } }
fn id(x: a) -> a { x }
pub fn main() -> Int { grow(id, 3) }
M
"$ELYA" build grow.elya; echo "status $?"
