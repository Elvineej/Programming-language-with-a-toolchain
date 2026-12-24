# A window, with no screen (spec 2026-12-24-elya-window): as many frames as
# ELYA_HEADLESS says, each given what the last one gave; the same on a page.
cat > p.elya <<'E'
import elya/draw / {Draw}
import elya/window / {Draw, IO}
type Trail { Start, Dot(Int, Trail) }
fn add(t: Trail, n: Int) -> Int { match t { Start -> n  Dot(x, r) -> add(r, n + x) } }
fn dots(t: Trail) / {Draw} -> Unit { match t { Start -> Unit  Dot(x, r) -> { pixel(x % 16, x / 16, Rgb(1.0, 1.0, 1.0))  dots(r) } } }
fn waste(n: Int, t: Trail) -> Trail { if n == 0 { t } else { waste(n - 1, Dot(n, t)) } }
pub fn main() {
  io.println("before")
  window.run("Test", 16, 16, Start, fn(t: Trail, f: Frame) {
    clear(Rgb(0.0, 0.0, 0.5))
    dots(t)
    let n = add(t, 0)
    if n % 50 == 0 { io.println(int.to_string(n) <> (if window.held(f, "a") || window.left_button(f) { " ?" } else { "" })) } else { Unit }
    if add(waste(20000, Start), 0) == 0 { t } else { Dot(match t { Start -> 1  Dot(x, _) -> x % 200 + 1 }, t) }
  })
  // On a page this is done first, and the first frame's work is not lost by it.
  io.println("after " <> int.to_string(add(waste(300000, Start), 0)))
}
E
ELYA_HEADLESS=60 "$ELYA" run p.elya; echo "status $?"
"$ELYA" build p.elya --target wasm32 -o p.wasm | sed 's/built .*/built/'
lib=$(dirname "$(dirname "$ELYA")")/lib/boards
[ -d "$lib" ] || lib=$(dirname "$ELYA")/../../runtime/boards
ELYA_HEADLESS=60 node "$lib/wasm32/run.mjs" p.wasm; echo "status $?"
node "$lib/wasm32/run.mjs" p.wasm; echo "status $?"
