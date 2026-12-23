# Classes, instances and `any` types across files.
cat > shape.elya <<'P'
pub class Area(a) { fn area(x: a) -> Float }
type Shape = any(Area)
type Dot { Dot }
instance Area(Dot) { fn area(x) { 0.0 } }
pub fn dot() -> Shape { Shape(Dot) }
P
cat > main.elya <<'P'
import shape
type Sq { Sq(Float) }
instance Area(Sq) { fn area(x) { match x { Sq(s) -> s *. s } } }
type Mine = any(Area)
pub fn main() / {IO} { io.println(float.to_string(shape.area(Shape(Sq(3.0))) +. shape.area(shape.dot()) +. shape.area(Mine(Sq(2.0))))) }
P
"$ELYA" run main.elya
echo "status $?"
cat > s.elya <<'P'
pub class Show(a) { fn show(x: a) -> String  fn twice(x: a) -> String { show(x) <> show(x) } }
instance Show(Int) { fn show(x) { int.to_string(x) } }
pub fn both(x: a) -> String where Show(a) { show(x) }
P
cat > bad.elya <<'P'
import s
pub fn main() / {IO} { io.println(s.twice(True))  io.println(s.both(1.5)) }
P
"$ELYA" check bad.elya
echo "status $?"
