# What goes wrong while code is made is said when the program is built (spec
# 2026-12-24-elya-stages S6).
try() { printf "$1" > p.elya; "$ELYA" run p.elya 2>&1; echo "status $?"; }
try 'pub fn main() { let c = code.of(1 + 2)\n  io.println("x") }\n'
try 'fn up(n: Int) -> Code(Int) { let m = n * 4611686018427387904\n  code.of(m) }\npub fn main() { io.println(int.to_string(code.splice(up(2)))) }\n'
try 'fn up(n: Int) -> Code(Int) { let m = 5 / n\n  code.of(m) }\npub fn main() { io.println(int.to_string(code.splice(up(0)))) }\n'
try 'fn up(n: Int) -> Code(Int) { up(n + 0) }\npub fn main() { io.println(int.to_string(code.splice(up(2)))) }\n'
try 'fn f(n: Int) -> Code(Int) { let g = fn(x: Int) { x + n }\n  code.of(g(2)) }\npub fn main() { io.println(int.to_string(code.splice(f(3)))) }\n'
