# Type classes refused (spec 2026-12-15-elya-type-classes): a method used
# at a type with no instance (E0440 when checked); the same inside a generic
# function, found only when built; an instance whose method has another
# type (a type error when the class is in its file, C6; refused by name when
# built when it is not); `class` and `instance` still names.
printf 'class Show(a) { fn show(x: a) -> String }\ninstance Show(Int) { fn show(x) { int.to_string(x) } }\npub fn main() { io.println(show("hi")) }\n' > none.elya
"$ELYA" run none.elya > /dev/null 2>&1
echo "status $?"
printf 'class Show(a) { fn show(x: a) -> String }\ninstance Show(Int) { fn show(x) { int.to_string(x) } }\nfn twice(x: a) -> String { show(x) <> show(x) }\npub fn main() { io.println(twice(True)) }\n' > generic.elya
"$ELYA" check generic.elya
echo "status $?"
"$ELYA" run generic.elya
echo "status $?"
printf 'class Num(a) { fn add(x: a, y: a) -> a }\ninstance Num(String) { fn add(x, y) { 1 } }\npub fn main() { io.println(add("a", "b")) }\n' > wrong.elya
"$ELYA" run wrong.elya > /dev/null 2>&1
echo "status $?"
mkdir -p two
printf 'pub class Num(a) { fn add(x: a, y: a) -> a }\n' > two/num.elya
printf 'import num\ninstance Num(String) { fn add(x, y) { 1 } }\npub fn main() { io.println(num.add("a", "b")) }\n' > two/main.elya
"$ELYA" run two/main.elya
echo "status $?"
printf 'fn instance(class: Int) -> Int { class + 1 }\npub fn main() {\n  let class = 41\n  io.println(int.to_string(instance(class)))\n}\n' > words.elya
"$ELYA" run words.elya
echo "status $?"
