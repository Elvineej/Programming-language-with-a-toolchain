# elya/input: what is typed, without the blanks around it; what is no answer is asked again.
cat > ask.elya <<'X'
import elya/input / {IO}
pub fn main() {
  let name = input.line("Name?")
  let n = input.whole("How many?")
  let x = input.number("How long?")
  let ok = input.yes("Sure?")
  io.println("[" <> name <> "] " <> int.to_string(n) <> " " <> float.to_string(x) <> (if ok { " yes" } else { " no" }))
  io.println(int.to_string(input.whole("Less?")))
  io.println(input.line("More?"))
}
X
printf '  Sam Smith \r\ntwo\n\n12x\n 12 \n.5\n1.\n-2.50\nperhaps\ny\n-7\n' | "$ELYA" run ask.elya; echo "status $?"
