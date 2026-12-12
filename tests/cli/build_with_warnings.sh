# Warnings alone do not stop a build; they go to stderr, the program runs.
cat > w.elya <<'P'
type Option(a) { None, Some(a) }
fn f(o) { match o { Some(x) -> x  Some(y) -> y  None -> 0 } }
pub fn main() { io.println(int.to_string(f(Some(4)))) }
P
"$ELYA" build w.elya > out 2> err
echo "status $?"
sed 's/\.exe$//' out
grep -c "Warning" err
./w$X
