# Python from Elya and Elya from Python (spec 2026-12-24-elya-python), without
# NumPy, which either way does without.
py=python3; command -v $py > /dev/null 2>&1 || py=python
export PYTHONDONTWRITEBYTECODE=1
cat > a.elya <<'E'
import elya/json
import elya/python / {IO}
import elya/tensor
pub fn main() {
  let r = python.session(fn(p: Python) {
    python.run(p, "print('hello from', 'Python')\ndef f(x): return x * 2")
    python.give(p, "a", tensor.matrix(2, 2, fn(i: Int, j: Int) { float.of_int(i * 2 + j) }))
    io.println(tensor.to_string(python.numbers(p, "[x + 0.5 for x in [1, 2, 3]]")))
    io.println(python.text(p, "f('né')"))
    io.println(float.to_string(python.number(p, "2 ** 0.5")))
    io.println(json.to_string(python.json(p, "{'x': [1, None, True], 'y': 'z'}")))
    7
  })
  io.println(int.to_string(r))
  python.session(fn(p: Python) { python.run(p, "x = 1\nraise ValueError('no such thing')") })
}
E
"$ELYA" run a.elya 2> err | tr -d '\r'; grep -c "ValueError: no such thing" err
cat > shapes.elya <<'E'
pub fn area(r: Float) -> Float { 3.0 *. r *. r }
pub fn add(a: Int, b: Int) -> Int { a + b }
pub fn greet(name: String, loud: Bool) -> String { "hello " <> name <> (if loud { "!" } else { "" }) }
pub fn sum(borrow xs: Array(Float)) -> Float { total(xs, 0, 0.0) }
fn total(borrow xs: Array(Float), i: Int, t: Float) -> Float { if i == array.length(xs) { t } else { total(xs, i + 1, t +. array.get(xs, i)) } }
pub fn doubled(xs: Array(Int)) -> Array(Int) { array.build(array.length(xs), fn(i: Int) { array.get(xs, i) * 2 }) }
pub fn divide(a: Int, b: Int) -> Int { a / b }
E
cat > t.py <<'E'
import sys
sys.path.insert(0, sys.argv[1])
sys.stdout.reconfigure(encoding="utf-8")
import elya
m = elya.load("shapes.elya", elya=sys.argv[2])
print(m.area(2.0), m.add(2**62, -5), m.greet("Zoë", True), m.sum([1, 2, 3.5]), [int(x) for x in m.doubled([1, 2, -3])])
try: m.divide(1, 0)
except elya.ElyaError as e: print("error:", e)
print(m.divide(7, 2))
open("bad.elya", "w").write("pub fn f(x: Int) -> Int { x +. 1 }\n")
try: elya.load("bad.elya", elya=sys.argv[2])
except elya.ElyaError as e: print("E0" in str(e))
E
lib=$(dirname "$(dirname "$ELYA")")/lib/std
$py t.py "$lib" "$ELYA" | tr -d '\r'
