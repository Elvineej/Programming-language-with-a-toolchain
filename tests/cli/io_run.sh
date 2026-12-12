# io.run answers the child's exit status; the child's output comes first.
# The child is the program itself, so no shell is needed on any platform.
cat > main.elya <<'P'
pub fn main() {
  if io.arg_count() > 0 {
    io.println("child " <> io.arg(0))
    io.exit(if io.arg(0) == "three" { 3 } else { 0 })
  } else {
    io.println(int.to_string(io.run(io.exe_path() <> "\nzero")))
    io.println(int.to_string(io.run(io.exe_path() <> "\nthree")))
    io.println("after")
  }
}
P
"$ELYA" run main.elya
echo "status $?"
