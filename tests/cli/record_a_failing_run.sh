# A failing run still writes its trace, and its replay fails the same way;
# what it printed first stays on stdout.
cat > f.elya <<'P'
pub fn main() -> Int {
  io.println("first")
  let t = time.now_ms()
  let z = t - t
  10 / z
}
P
"$ELYA" run --record t.txt f.elya 2> err
echo "status $?"
grep -c "division by zero" err
wc -l < t.txt | tr -d ' '
"$ELYA" run --replay t.txt f.elya 2> err
echo "status $?"
grep -c "division by zero" err
