# Conditions across files, on an extern function, and a method's refused
# (spec 2026-12-24-elya-refinement).
cat > m.elya <<'M'
pub fn limit() -> Int where result == 10 { 10 }
pub fn small(n: Int) -> Int where n >= 0, n < limit(), result > n { n + 1 }
type Pct { Pct(n: Int) where n >= 0 && n <= 100, None(Int) }
pub fn pct(p: Pct) -> Int where result <= 100 { match p { Pct(n) -> n  None(_) -> 0 } }
pub extern "labs" fn magnitude(n: Int) -> Int where n > -1000, result >= 0
M
cat > main.elya <<'M'
import m / {IO}
pub fn main() / {IO} -> Unit {
  let n = m.magnitude(-7)
  if n < m.limit() { io.println(int.to_string(m.small(n) + m.pct(Pct(40)))) } else { Unit }
}
M
"$ELYA" run main.elya; echo "status $?"
cat > bad.elya <<'M'
import m / {IO}
pub fn main() / {IO} -> Int { m.magnitude(-1000) + m.small(m.limit()) + m.pct(Pct(400)) }
M
"$ELYA" check bad.elya; echo "status $?"
cat > method.elya <<'M'
class C(a) { fn m(x: a) -> Int }
instance C(Int) { fn m(x) -> Int where x > 0 { 1 } }
pub fn main() -> Int { m(1) }
M
"$ELYA" check method.elya; echo "status $?"
