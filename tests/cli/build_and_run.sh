# `build` makes a program next to the source by default, or at -o; it runs.
mkdir out
printf 'pub fn main() { io.println("built and ran") }\n' > hello.elya
"$ELYA" build hello.elya
echo "status $?"
./hello$X
echo "status $?"
"$ELYA" build hello.elya -o out/named$X
echo "status $?"
./out/named$X
echo "status $?"
