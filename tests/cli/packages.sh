# elya new, add, remove, install, update, with a folder in GitHub's place.
hub=$PWD/hub
case $(uname -s) in MINGW*|MSYS*) ELYA_GITHUB=file:///$(cygpath -m "$hub") ;; *) ELYA_GITHUB=file://$hub ;; esac
export ELYA_GITHUB
# release <user/repo> <tag> <folder>: that folder as the repository's version
release() {
  mkdir -p "hub/$1/info" "hub/$1/archive/refs/tags" pack
  cp -r "$3" "pack/${1#*/}-$2"
  (cd pack && tar -czf p.tgz "${1#*/}-$2") && mv pack/p.tgz "hub/$1/archive/refs/tags/$2.tar.gz"
  rm -r "pack/${1#*/}-$2"
  echo "003f0123456789012345678901234567890123456789 refs/tags/$2" >> "hub/$1/info/refs"
}
lib() { mkdir -p src/$1; printf '[package]\nname = "%s"\n%s' "$1" "$3" > src/$1/elya.toml; printf "$2" > src/$1/$1.elya; }
say() { echo "\$ elya $*"; out=$("$ELYA" "$@" 2>&1); s=$?; [ -z "$out" ] || echo "$out" | grep -v "^curl:"; [ $s = 0 ] || echo "status $s"; }

lib numbers 'pub fn twice(n: Int) -> Int { n * 2 }\n'
release ann/numbers v1.0.0 src/numbers
lib numbers 'import more/deep\npub fn twice(n: Int) -> Int { deep.two() * n }\n'
mkdir -p src/numbers/more src/numbers/.hidden; echo 'pub fn two() -> Int { 2 }' > src/numbers/more/deep.elya; echo x > src/numbers/run.sh
release ann/numbers v1.2.0 src/numbers
release ann/numbers v2.0.0 src/numbers
release ann/numbers next src/numbers
lib talk 'import numbers\npub fn say(n: Int) / {IO} -> Unit { io.println("twice is " <> int.to_string(numbers.twice(n))) }\npub fn quiet(n: Int) -> Int { numbers.twice(n) }\n' '
[dependencies]
numbers = "github:ann/numbers@v1.2.0"
'
release bob/talk v0.3.1 src/talk
mkdir -p src/plain; echo 'hello' > src/plain/notes.txt; release bob/plain v1.0.0 src/plain
lib far 'import numbers\npub fn f() -> Int { 1 }\n' '
[dependencies]
numbers = "github:ann/numbers@v2.0.0"
'
release bob/far v1.0.0 src/far

say new app
cat app/elya.toml app/main.elya app/.gitignore
say new app
say new My-app
cd app
say run main.elya
say add ann/numbers@v1.0.0
say add bob/talk
cat elya.toml elya.lock
find .elya -type f | sort
printf 'import numbers\nimport talk\npub fn main() { talk.say(numbers.twice(5)) }\n' > main.elya
say run main.elya
printf 'import numbers\nimport talk / {IO}\npub fn main() { talk.say(numbers.twice(5)) }\n' > main.elya
say run main.elya
say add bob/plain
say add bob/far
say add bob/nothing
find .elya -type f | sort
say add ann/numbers@v3.0.0
say add 'ann/numbers@v1; rm'
say add ../../x
say update
say update numbers
cat elya.toml
mv .elya away
say run main.elya
say install
say run main.elya
echo 'pub fn twice(n: Int) -> Int { 666 }' > .elya/packages/numbers/numbers.elya
say install
say run main.elya
echo "== a version that was changed by its author"
echo 'pub fn twice(n: Int) -> Int { 666 }' > ../src/numbers/numbers.elya
(cd .. && release ann/numbers v1.2.0 src/numbers)
mv .elya away2
say install
rm -rf .elya; mv away .elya
say remove talk
cat elya.toml elya.lock
find .elya -type f | sort
say remove talk
cd ..
echo "== a folder"
say new shapes --lib
cd shapes; say run try.elya; cd ../app
say add path:../shapes
printf 'import shapes\npub fn main() { io.println(int.to_string(shapes.twice(4))) }\n' > main.elya
say run main.elya
echo 'pub fn twice(n: Int) -> Int { n + n + 1 }' > ../shapes/shapes.elya
say run main.elya
cat elya.lock
say add
say install now
