# Sizes in types: a sized type of another module, and `int.of_size` where
# nothing says the size, which the build refuses by name.
cat > vec.elya <<'P'
type Vec(n: Int) { Vec(Int) }
pub fn size(v: Vec(n)) -> Int { int.of_size(n) }
pub fn make() -> Vec(n) { Vec(int.of_size(n) * 10) }
P
cat > main.elya <<'P'
import vec
type Two(n: Int) { Two(Vec(n), Vec(n)) }
fn seven() -> Vec(7) { vec.make() }
fn both(t: Two(n)) -> Int { match t { Two(a, b) -> vec.size(a) + int.of_size(n) } }
pub fn main() / {IO} { io.println(int.to_string(both(Two(seven(), seven())))) }
P
"$ELYA" run main.elya
echo "status $?"
cat > unknown.elya <<'P'
import vec
pub fn main() -> Int { vec.size(vec.make()) }
P
"$ELYA" check unknown.elya
echo "status $?"
"$ELYA" build unknown.elya 2>&1
echo "status $?"
# A vector whose size nothing says: refused by name at the build too.
cat > lanes.elya <<'P'
pub fn main() -> Float { vector.sum(vector.splat(1.0)) }
P
"$ELYA" build lanes.elya 2>&1
echo "status $?"
