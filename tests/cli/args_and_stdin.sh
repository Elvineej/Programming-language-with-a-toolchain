# Arguments after `--` reach the program, spaces and all; standard input too,
# and a second read finds it empty (from files_and_arguments, run_cli).
cat > main.elya <<'P'
fn show(i: Int, n: Int) -> Int {
  if i < n { io.println(int.to_string(i) <> ": " <> io.arg(i))  show(i + 1, n) } else { n }
}
pub fn main() {
  let n = show(0, io.arg_count())
  io.println("count " <> int.to_string(n))
  io.println("input: " <> io.read_stdin())
  io.println("again: [" <> io.read_stdin() <> "]")
}
P
printf 'from stdin\n' | "$ELYA" run main.elya -- one "two words" "-x" "ünï"
echo "status $?"
"$ELYA" run main.elya < /dev/null
echo "status $?"
