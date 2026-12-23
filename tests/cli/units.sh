# Units of another module, in its types and functions.
cat > geo.elya <<'P'
unit Metre
type Leg(u) { Leg(Float(u), Float(u)) }
pub fn len(l: Leg(u)) -> Float(u) { match l { Leg(a, b) -> float.sqrt(a *. a +. b *. b) } }
P
cat > main.elya <<'P'
import geo
unit Second
type Trip { Trip(Leg(Metre), Leg(Second * Metre)) }
fn both(t: Trip) -> Float(Metre * Second) { match t { Trip(a, b) -> geo.len(a) *. Second(1.0) +. geo.len(b) } }
pub fn main() / {IO} {
  let t = Trip(Leg(Metre(3.0), Metre(4.0)), Leg(Metre(6.0) *. Second(1.0), Second(8.0) *. Metre(1.0)))
  io.println(float.to_string(float.value(both(t))))
}
P
"$ELYA" run main.elya
echo "status $?"
"$ELYA" check main.elya
echo "status $?"
