# A module beside the program is read by run, build and check.
cat > util.elya <<'P'
pub fn twice(n: Int) -> Int { n * 2 }
P
cat > main.elya <<'P'
import util
pub fn main() { io.println(int.to_string(util.twice(21))) }
P
"$ELYA" run main.elya
echo "status $?"
"$ELYA" check main.elya
echo "status $?"
"$ELYA" build main.elya > said
echo "status $?"
sed 's/\.exe$//' said
./main$X
echo "status $?"
