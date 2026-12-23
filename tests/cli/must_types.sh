# A must type of another module: used, and lost.
cat > file.elya <<'P'
must type File { File(Int) }
pub fn open(n: Int) -> File { File(n) }
pub fn close(f: File) -> Int { match f { File(n) -> n } }
pub fn forget(x: a) -> Int { 0 }
P
cat > good.elya <<'P'
import file
pub fn main() / {IO} { io.println(int.to_string(file.close(file.open(3)))) }
P
"$ELYA" run good.elya
echo "status $?"
cat > bad.elya <<'P'
import file
pub fn main() -> Int { let f = file.open(3)  file.forget(file.open(4)) }
P
"$ELYA" check bad.elya
echo "status $?"
