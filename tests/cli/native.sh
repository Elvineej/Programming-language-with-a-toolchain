# `--native`: this processor's instructions, the same results.
cat > p.elya <<'E'
pub fn main() / {IO} {
  let a = vector.of(1.5, 2.5, 3.5, 4.5)
  io.println(float.to_string(vector.sum(vector.sqrt(a *. a +. a))))
  io.println(int.to_string(vector.sum(vector.of(3, 4, 5, 6) * vector.splat(7))))
}
E
"$ELYA" run p.elya > one; echo "status $?"
"$ELYA" run p.elya --native > two; echo "status $?"
cat one; cmp one two && echo same
