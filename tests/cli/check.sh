# check: ok for a good program, the diagnostics and 1 for a bad one, 2 for a
# file that is not there.
printf 'pub fn main() { io.println("x") }\n' > good.elya
printf 'pub fn main() -> Int { "s" }\n' > bad.elya
"$ELYA" check good.elya
echo "status $?"
"$ELYA" check bad.elya
echo "status $?"
"$ELYA" check missing.elya > out 2> err
echo "status $? stdout $(wc -c < out | tr -d ' ') stderr-empty $([ -s err ] && echo no || echo yes)"
