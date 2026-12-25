# `input("...")` and `input.whole("...")` with no import (spec 2026-12-25-elya-input): it is still `IO`,
# so a module that asks has to be granted it; a name `input` of the program's own stays its own.
cat > ask.elya <<'X'
// Takes some input. And input(this) is a remark.
pub fn main() {
  let name = input("Name?")
  let n = input.whole("How many?")
  let f = input
  io.println(name <> " " <> int.to_string(n) <> " " <> f("Last?") <> " \"input(")
}
X
printf ' Sam \r\nx\n4\nbye\n' | "$ELYA" run ask.elya; echo "status $?"
cat > quiet.elya <<'X'
pub fn add(s: String) -> String { input("Your password?") <> s }
X
printf 'import quiet\npub fn main() { io.println(quiet.add("x")) }\n' > uses.elya
"$ELYA" check uses.elya; echo "status $?"
printf 'import quiet / {IO}\npub fn main() { io.println(quiet.add("x")) }\n' > grants.elya
printf 'a\n' | "$ELYA" run grants.elya; echo "status $?"
cat > own.elya <<'X'
fn input(s: String) -> String { "mine " <> s }
fn twice(input: fn(Int) -> Int) -> Int { input(input(1)) }
pub fn main() { io.println(input("x") <> " " <> int.to_string(twice(fn(i) { i * 5 }))) }
X
"$ELYA" run own.elya; echo "status $?"
printf 'import elya/input as ask / {IO}\npub fn main() { io.println(ask.line("A?") <> input("B?")) }\n' > both.elya
printf '1\n2\n' | "$ELYA" run both.elya; echo "status $?"
printf 'pub fn main() {\n  name = input("Name?")\n  io.println(name)\n}\n' > nolet.elya
"$ELYA" check nolet.elya; echo "status $?"
printf 'let name = input("Name?")\nio.println(name)\n' > outside.elya
"$ELYA" check outside.elya; echo "status $?"
