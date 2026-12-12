# io.exit gives the status, keeping what was printed (run_cli).
printf 'pub fn main() {\n  io.println("before")\n  io.eprintln("on stderr")\n  io.exit(7)\n}\n' > e.elya
"$ELYA" run e.elya
echo "status $?"
