# io.remove_file removes a file; a missing one and a directory fail by name.
mkdir d
cat > main.elya <<'P'
pub fn main() {
  io.write_file("gone.txt", "x")
  io.remove_file("gone.txt")
  io.println(if io.file_exists("gone.txt") { "still there" } else { "removed" })
  if io.arg_count() > 0 { io.remove_file(io.arg(0)) } else { Unit }
}
P
"$ELYA" run main.elya
echo "status $?"
"$ELYA" run main.elya -- missing.txt 2> err
echo "status $?"
grep -c 'cannot remove `missing.txt`' err
"$ELYA" run main.elya -- d 2> err
echo "status $?"
grep -c 'cannot remove `d`: it is a directory' err
ls
