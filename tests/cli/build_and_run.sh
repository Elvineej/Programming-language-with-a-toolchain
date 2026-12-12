# `build` makes a program next to the source by default (`.exe` on Windows),
# or at -o; it runs. ("built <path>" is printed without the `.exe`.)
mkdir out
printf 'pub fn main() { io.println("built and ran") }\n' > hello.elya
"$ELYA" build hello.elya > said
echo "status $?"
sed 's/\.exe$//' said
./hello$X
echo "status $?"
"$ELYA" build hello.elya -o out/named$X > said
echo "status $?"
sed 's/\.exe$//' said
./out/named$X
echo "status $?"
