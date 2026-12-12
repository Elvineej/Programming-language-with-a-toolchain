# A 2,000-line main builds and runs.
{ echo 'pub fn main() {'; echo '  let s0 = 0'; i=1; while [ $i -le 2000 ]; do echo "  let s$i = s$((i-1)) + $i"; i=$((i+1)); done; echo '  io.println(int.to_string(s2000))'; echo '}'; } > long.elya
"$ELYA" run long.elya
echo "status $?"
