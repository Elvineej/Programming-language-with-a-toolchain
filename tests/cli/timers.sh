# The clock advances by at least the sleep.
cat > c.elya <<'P'
pub fn main() {
  let a = time.now_ms()
  let _ = time.sleep_ms(20)
  let b = time.now_ms()
  io.println(if b - a >= 20 { "slept" } else { "woke early" })
}
P
"$ELYA" run c.elya
echo "status $?"
