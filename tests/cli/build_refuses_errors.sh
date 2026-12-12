# A front-end error: its diagnostics on stderr, status 1, nothing built.
printf 'pub fn main() { io.println(nope) }\n' > bad.elya
"$ELYA" build bad.elya
echo "status $?"
ls
