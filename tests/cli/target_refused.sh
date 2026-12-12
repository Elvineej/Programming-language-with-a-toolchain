# An unknown target is refused with 2 before anything is built.
printf 'pub fn main() { io.println("x") }\n' > t.elya
"$ELYA" build t.elya --target z80 > out 2> err
echo "status $? stdout $(wc -c < out | tr -d ' ') stderr-empty $([ -s err ] && echo no || echo yes)"
ls
