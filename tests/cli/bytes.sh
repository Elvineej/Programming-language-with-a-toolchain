# Files of bytes, and a drawing kept as one (spec 2026-12-24-elya-draw).
cat > p.elya <<'E'
import elya/bytes / {IO}
import elya/draw / {Draw}
fn sum(borrow xs: Array(Int), i: Int, t: Int) -> Int { if i == array.length(xs) { t } else { sum(xs, i + 1, (t * 31 + array.get(xs, i)) % 1000003) } }
pub fn main() {
  let xs = array.build(10000, fn(i: Int) { i * 7 % 256 })
  let before = sum(xs, 0, 0)
  bytes.write_file("b.bin", xs)
  let ys = bytes.read_file("b.bin")
  io.println(int.to_string(array.length(ys)) <> " bytes, " <> (if sum(ys, 0, 0) == before { "the same" } else { "others" }))
  let i = draw.image(8, 8, fn() { clear(Rgb(0.0, 0.5, 1.0))  pixel(3, 3, Rgb(1.0, 1.0, 1.0)) })
  bytes.write_file("p.png", draw.png(i))
  let zs = bytes.read_file("nothing.bin")
  io.println(int.to_string(array.length(zs)))
}
E
"$ELYA" run p.elya 2>&1; echo "status $?"
wc -c < b.bin | tr -d ' '
od -An -tx1 p.png | tr -d ' \n'; echo
