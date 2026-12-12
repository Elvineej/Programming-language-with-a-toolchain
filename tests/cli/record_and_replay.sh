# A recorded run writes the world's answers; a replay gives the same output
# with no world (files gone, other input, no arguments).
cat > main.elya <<'P'
pub fn main() {
  let p = "t.txt"
  io.write_file(p, "a \"b\"\nc")
  let here = io.file_exists(p)
  let t = io.read_file(p)
  let s = io.read_stdin()
  io.println(t <> "|" <> s <> "|" <> io.arg(0))
  io.println(if here { int.to_string(io.arg_count()) } else { "0" })
}
P
printf 'in\n' | "$ELYA" run --record trace.txt main.elya -- "x y"
echo "status $?"
cat trace.txt
rm t.txt
"$ELYA" run --replay trace.txt main.elya < /dev/null
echo "status $?"
ls
