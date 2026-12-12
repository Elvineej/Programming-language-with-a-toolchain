# io.run fails by name: a program that is not there, an empty command.
printf 'pub fn main() { io.println("x")\n let r = io.run("elya-no-such-program-here")\n io.println(int.to_string(r)) }\n' > missing.elya
printf 'pub fn main() { io.println(int.to_string(io.run(""))) }\n' > empty.elya
"$ELYA" run missing.elya 2> err
echo "status $?"
grep -c 'cannot run `elya-no-such-program-here`' err
"$ELYA" run empty.elya 2> err
echo "status $?"
grep -c 'cannot run ``: an empty command' err
