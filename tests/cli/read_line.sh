# io.read_line (spec 2026-12-19-elya-read-line): a line at a time, its newline
# kept, a blank line "\n", the end ""; a last line with no newline still a
# line; then io.read_stdin takes the rest. And a recorded run replays.
cat > main.elya <<'P'
fn lines(n: Int) / {IO} -> Int {
  let l = io.read_line()
  if l == "" { n } else { io.println(int.to_string(n) <> " [" <> l <> "]")  lines(n + 1) }
}
pub fn main() / {IO} {
  io.println("first: " <> io.read_line())
  io.println("lines: " <> int.to_string(lines(0)))
  io.println("rest: [" <> io.read_stdin() <> "]")
}
P
printf 'one\ntwo\n\nlast' | "$ELYA" run main.elya
echo "status $?"
"$ELYA" run main.elya < /dev/null
echo "status $?"
printf 'a\nb\n' | "$ELYA" run --record trace main.elya > /dev/null
"$ELYA" run --replay trace main.elya < /dev/null
echo "status $?"
