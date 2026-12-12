# The passes' dumps print, each with status 0 for a good program.
printf 'type T { A, B(Int) }\nfn f(t: T) -> Int { match t { A -> 0  B(n) -> n } }\npub fn main() { io.println(int.to_string(f(B(2)))) }\n' > d.elya
for pass in parse resolve check exhaust affine; do
  "$ELYA" $pass --dump d.elya > out 2> err
  echo "$pass: status $? stdout-empty $([ -s out ] && echo no || echo yes) stderr $(wc -c < err | tr -d ' ')"
done
