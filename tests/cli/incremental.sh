# `--incremental` (spec 2026-12-23-elya-incremental): the same program from
# parts kept between builds; those no longer used are removed.
cat > m.elya <<'E'
type Shape { Dot, Box(Int, String) }
pub fn shape(n: Int) -> Shape { if n == 0 { Dot } else { Box(n, "box" <> int.to_string(n)) } }
E
cat > p.elya <<'E'
import m / {IO}
effect Ask { fn ask(s: String) -> Int }
fn asked(s: String) / {Ask} -> Int { ask(s) * 2 }
fn all(f: fn(Int) -> Int, n: Int, acc: Int) -> Int { if n == 0 { acc } else { all(f, n - 1, acc + f(n)) } }
pub fn main() / {IO} {
  match m.shape(3) { Dot -> io.println("dot")  Box(n, s) -> io.println(s <> " " <> int.to_string(n)) }
  let k = handle { asked("one") + asked("three") } with { Ask.ask(s) -> resume(string.length(s)) }
  io.println(int.to_string(all(fn(x: Int) { x * k }, 1000, 0)))
  io.println(if Box(1, "a") == m.shape(0) { "same" } else { "not" })
}
E
objects() { ls p.part-*.o | wc -l | tr -d ' '; }
"$ELYA" build p.elya -o p --incremental; echo "status $?"; ./p; n=$(objects); ls p.part-*.o > first
"$ELYA" build p.elya -o p --incremental; echo "status $?"; ls p.part-*.o | cmp - first && echo "nothing new"
sed 's/"box"/"crate"/' m.elya > t && mv t m.elya
"$ELYA" build p.elya -o p --incremental; echo "status $?"; ./p; [ "$(objects)" = "$n" ] && echo "as many"; ls p.part-*.o | cmp -s - first || echo "one new"
"$ELYA" build p.elya -o p --incremental --quick; echo "status $?"; ./p
printf 'pub fn main() { io.println(1) }\n' > bad.elya; "$ELYA" build bad.elya -o bad --incremental > /dev/null 2>&1; echo "status $?"; ls bad.part* 2>/dev/null | wc -l | tr -d ' '
"$ELYA" run p.elya --incremental; echo "status $?"
