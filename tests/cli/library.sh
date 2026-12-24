# Every module of the library in one program (spec 2026-12-24-elya-operation-names): no
# two may want the same name for a type, a constructor or an effect. A new module is added here.
cat > all.elya <<'E'
import elya/algebra / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/arena / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/async / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/async_host / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/bigfloat / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/bigint / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/bytes / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/chance / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/clock / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/complex / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/console / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/disk / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/draw / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/dual / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/fail / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/files / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/geometry / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/host / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/hull / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/imagine / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/interval / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/json / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/learn / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/many / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/map / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/math / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/matrix / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/mesh / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/motion / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/net / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/notebook / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/ode / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/physics / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/picture / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/piece / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/pinned / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/python / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/quantum / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/random / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/rational / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/replay / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/runs / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/scene / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/shader / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/shaped / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/shown / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/skeleton / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/stiff / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/symbolic / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/tensor / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/trace / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
import elya/window / {IO, Draw, Chance, WallClock, Console, Files, Learn, Many, Quantum}
pub fn main() { io.println("together") }
E
"$ELYA" check all.elya; echo "status $?"
