# A file written, asked about, read back, emptied; a directory is not a file.
mkdir sub
cat > main.elya <<'P'
pub fn main() {
  let p = "a.txt"
  let before = io.file_exists(p)
  io.write_file(p, "line one\nline two\t\"quoted\" \\ é\n")
  io.println(if before { "there before" } else { "not there before" })
  io.println(if io.file_exists(p) { "there after" } else { "not there after" })
  io.println(io.read_file(p))
  io.write_file(p, "")
  io.println("[" <> io.read_file(p) <> "]")
  io.println(if io.file_exists("sub") { "a directory is a file" } else { "a directory is not a file" })
}
P
"$ELYA" run main.elya
echo "status $?"
wc -c < a.txt | tr -d ' '
