# Constructors that say their type (spec 2026-12-24-elya-gadts): across files,
# and an effect whose operation takes one, recorded and replayed.
cat > q.elya <<'M'
type Q(a) { Age -> Q(Int), Name -> Q(String), Twice(Q(a)) }
pub fn text(q: Q(a), v: a) -> String { match q { Age -> int.to_string(v)  Name -> v  Twice(p) -> text(p, v) <> text(p, v) } }
M
cat > main.elya <<'M'
import q
effect Ask { fn ask(q: Q(Int)) -> Int }
fn size(q: Q(a)) -> Int { match q { Twice(p) -> 1 + size(p)  Age -> 0  Name -> 0 } }
pub fn main() / {IO} -> Unit {
  io.println(q.text(Twice(Age), 4) <> q.text(Name, "x") <> int.to_string(size(Twice(Twice(Name)))))
  io.println(int.to_string(handle ask(Twice(Age)) + 1 with { Ask.ask(p) -> resume(size(p) + 41) }))
}
M
"$ELYA" run main.elya
"$ELYA" run --record log main.elya
"$ELYA" run --replay log main.elya; echo "status $?"
cat > bad.elya <<'M'
import q
pub fn age(q: Q(Int)) -> Int { match q { Age -> 1 } }
pub fn main() -> Int { age(Age) }
M
"$ELYA" check bad.elya; echo "status $?"
