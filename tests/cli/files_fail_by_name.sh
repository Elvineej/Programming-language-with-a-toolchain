# Reading a file that is not there fails by name, after what came before.
cat > main.elya <<'P'
pub fn main() {
  io.println("before")
  io.println(io.read_file("no-such-file.txt"))
}
P
"$ELYA" run main.elya 2> err
echo "status $?"
grep -c "no-such-file.txt" err
