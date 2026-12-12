# A replay stops by name: a diverging entry, a trace that ends early, unread
# entries, an answer of the wrong type, and a file that is not a trace.
cat > c.elya <<'P'
pub fn main() {
  let a = time.now_ms()
  let _ = time.sleep_ms(5)
  let b = time.now_ms()
  io.println(if b - a >= 5 { "slept" } else { "woke early" })
  io.println(int.to_string(b - a))
}
P
try() {
  printf "$1" > t.txt
  "$ELYA" run --replay t.txt c.elya > out 2> err
  echo "status $?: $(cat out | tr '\n' ' ')"
  for w in "$2" "$3"; do [ -z "$w" ] || { grep -qF "$w" err && echo "  says: $w" || echo "  MISSING: $w"; }; done
}
try 'elya trace 1\ntime.now_ms() = 100\ntime.sleep_ms(5) = Unit\ntime.now_ms() = 250\n' "" ""
try 'elya trace 1\ntime.now_ms() = 100\ntime.now_ms() = 101\ntime.now_ms() = 102\n' "replay diverged at entry 2" "time.sleep_ms(5)"
try 'elya trace 1\ntime.now_ms() = 100\n' "the trace has ended" ""
try 'elya trace 1\ntime.now_ms() = 100\ntime.sleep_ms(5) = Unit\ntime.now_ms() = 250\ntime.now_ms() = 300\n' "1 unread trace entry, from entry 4" "time.now_ms() = 300"
try 'elya trace 1\ntime.now_ms() = Unit\n' "not an answer of type Int" ""
try 'not a trace\n' "elya trace 1" ""
