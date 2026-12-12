# io.eprintln goes to stderr, io.println to stdout, each in order.
printf 'pub fn main() {\n  io.println("out 1")\n  io.eprintln("err 1")\n  io.println("out 2")\n  io.eprintln("err 2")\n}\n' > s.elya
"$ELYA" run s.elya
echo "status $?"
