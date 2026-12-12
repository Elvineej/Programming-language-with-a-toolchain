# `run` leaves nothing beside the program, and never takes a file of the
# user's named like what `build` makes.
printf 'pub fn main() { io.println("ran") }\n' > p.elya
printf 'mine\n' > p
"$ELYA" run p.elya
echo "status $?"
ls
cat p
