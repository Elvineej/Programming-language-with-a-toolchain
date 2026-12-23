# --quick: the program not optimised, the same behaviour; deep tail calls too.
cat > deep.elya <<'P'
fn even(n: Int) -> Bool { if n == 0 { True } else { odd(n - 1) } }
fn odd(n: Int) -> Bool { if n == 0 { False } else { even(n - 1) } }
pub fn main() / {IO} { io.println(if even(10000000) { "even" } else { "odd" }) }
P
"$ELYA" run deep.elya --quick
echo "status $?"
"$ELYA" build deep.elya --quick -o deep$X | sed 's/\.exe$//'
./deep$X
echo "status $?"
"$ELYA" check deep.elya --quick
echo "status $?"
