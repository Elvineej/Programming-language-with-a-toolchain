# An unknown target is refused with 2 before anything is built.
printf 'pub fn main() { io.println("x") }\n' > t.elya
"$ELYA" build t.elya --target z80 > out 2> err
echo "status $? stdout $(wc -c < out | tr -d ' ') stderr-empty $([ -s err ] && echo no || echo yes)"
ls
# --board-io takes semihosting or uart, and only with a board.
"$ELYA" build t.elya --target riscv32 --board-io bogus > out 2> err
echo "bogus: status $? stdout $(wc -c < out | tr -d ' ') stderr-empty $([ -s err ] && echo no || echo yes)"
"$ELYA" build t.elya --board-io uart > out 2> err
echo "no board: status $? stdout $(wc -c < out | tr -d ' ') stderr-empty $([ -s err ] && echo no || echo yes)"
