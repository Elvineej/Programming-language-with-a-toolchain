// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//! The back end in Elya's focused programs, stage by stage (spec
//! docs/superpowers/specs/2026-11-27-elya-backend-in-elya-design.md D6).

/// The corpus programs the back end must agree on, at least (156 programs
/// were compared in all, focused included, when it was written).
#[allow(dead_code)]
pub const FLOOR: usize = 110;

/// The focused programs refused on purpose, by index; every other one must
/// be built and compared (a refusal is never a pass).
#[allow(dead_code)]
pub const REFUSED: &[usize] = &[35, 65, 97, 98, 106];

/// A program of one constructor of `fields` strings, each read back: 62 is
/// the widest a row's one mask word holds, 63 is refused by name.
#[allow(dead_code)]
pub fn wide_ctor(fields: usize) -> String {
    let tys = vec!["String"; fields].join(", ");
    let args: Vec<String> = (0..fields).map(|i| format!("\"s{i}\" <> \"\"")).collect();
    let pats: Vec<String> = (0..fields).map(|i| format!("x{i}")).collect();
    let last = fields - 1;
    format!(
        "type Big {{ Big({tys}) }}\nfn mk() -> Big {{ Big({}) }}\npub fn main() / {{IO}} {{ match mk() {{ Big({}) -> io.println(x0 <> x{last}) }} }}\n",
        args.join(", "),
        pats.join(", ")
    )
}

/// A program whose lambda captures `caps` strings: 61 is the most a closure's
/// row holds, 62 is refused by name.
#[allow(dead_code)]
pub fn wide_closure(caps: usize) -> String {
    let ps: Vec<String> = (0..caps).map(|i| format!("a{i}: String")).collect();
    let uses: Vec<String> = (0..caps).map(|i| format!("a{i}")).collect();
    let args: Vec<String> = (0..caps).map(|i| format!("\"c{i}\" <> \"\"")).collect();
    format!(
        "fn mk({}) -> fn(Int) -> String {{ fn(x) {{ {} }} }}\npub fn main() / {{IO}} {{ io.println(mk({})(0)) }}\n",
        ps.join(", "),
        uses.join(" <> "),
        args.join(", ")
    )
}

#[allow(dead_code)]
pub const FOCUSED: &[&str] = &[
    // B1: arithmetic, tail calls, `if` as a value and in tail position.
    "fn fact(n: Int, acc: Int) -> Int { if n == 0 { acc } else { fact(n - 1, acc * n) } }\npub fn main() / {IO} { io.println(int.to_string(fact(20, 1))) }\n",
    // B1: `if` as a value, comparisons, `Bool` parameters and results.
    "fn pick(b: Bool, x: Int, y: Int) -> Int { let v = if b { x } else { y }\n v + 1 }\nfn lt(a: Int, b: Int) -> Bool { a < b }\npub fn main() / {IO} { io.println(int.to_string(pick(lt(3, 2), 10, 20) + pick(3 >= 3, 1, 2) + pick(4 != 4, 100, 200))) }\n",
    // B1: mutual recursion a million deep in tail position.
    "fn ev(n: Int) -> Bool { if n == 0 { True } else { od(n - 1) } }\nfn od(n: Int) -> Bool { if n == 0 { False } else { ev(n - 1) } }\npub fn main() -> Bool { ev(1000000) }\n",
    // B1: division and remainder, negative operands.
    "pub fn main() / {IO} { io.println(int.to_string(-7 / 2)) \n io.println(int.to_string(-7 % 2))\n io.println(int.to_string(7 % -1))\n io.println(int.to_string(-9223372036854775807 - 1 / 1)) }\n",
    // B1: a zero divisor stops the program.
    "fn f(n: Int) -> Int { 10 / n }\npub fn main() -> Int { f(0) }\n",
    // B1: a zero remainder divisor stops it.
    "fn f(n: Int) -> Int { 10 % n }\npub fn main() -> Int { f(0) }\n",
    // B1: `MIN / -1` overflows.
    "fn f(a: Int, b: Int) -> Int { a / b }\npub fn main() -> Int { f(-9223372036854775807 - 1, -1) }\n",
    // B1: addition overflows.
    "fn f(a: Int) -> Int { a + 1 }\npub fn main() -> Int { f(9223372036854775807) }\n",
    // B1: negation overflows at MIN.
    "fn f(a: Int) -> Int { -a }\npub fn main() -> Int { f(-9223372036854775807 - 1) }\n",
    // B1: `&&` and `||` short-circuit past a failing operand.
    "fn f(n: Int) -> Bool { n != 0 && 10 / n > 1 || n == 0 }\npub fn main() -> Bool { f(0) }\n",
    // B1: `!`, `Unit` values and statements.
    "fn u(x: Unit) -> Unit { x }\nfn g(b: Bool) -> Bool { !b == False }\npub fn main() / {IO} { u(Unit)\n io.println(\"a\\tb\\\"c\\\\\")\n if g(True) { io.println(\"yes\") } else { io.println(\"no\") } }\n",
    // B1: `Unit` compared and printed by main.
    "fn f() -> Unit { Unit }\npub fn main() / {IO} { if f() == Unit { io.println(\"same\") } else { io.println(\"not\") } }\n",
    // B1: `MIN % -1` is 0, not a trap.
    "fn f(a: Int, b: Int) -> Int { a % b }\npub fn main() -> Int { f(-9223372036854775807 - 1, -1) }\n",
    // B1: a loop of a hundred million tail calls runs in constant stack.
    "fn count(n: Int, acc: Int) -> Int { if n == 0 { acc } else { count(n - 1, acc + 2) } }\npub fn main() -> Int { count(100000000, 0) }\n",
    // B1: orderings are signed.
    "fn lt(a: Int, b: Int) -> Bool { a < b }\nfn ge(a: Int, b: Int) -> Bool { a >= b }\npub fn main() -> Bool { lt(-1, 1) && ge(1, -1) }\n",
    // B1: multiplication overflows.
    "fn f(a: Int) -> Int { a * 3 }\npub fn main() -> Int { f(4611686018427387904) }\n",
    // B2: strings built across calls, an operand rooted while the next one allocates.
    "fn two(a: String, b: String) -> String { a <> \"|\" <> b }\nfn f(x: String) -> String { two(x <> \"a\", int.to_string(42)) }\nfn loop(n: Int, acc: String) -> String { if n == 0 { acc } else { loop(n - 1, two(acc, f(int.to_string(n)))) } }\npub fn main() / {IO} { io.println(loop(30, \"\")) }\n",
    // B2: equality, length, bytes and slices, UTF-8 included.
    "fn same(a: String, b: String) -> Bool { a == b }\npub fn main() / {IO} { let s = \"héllo wörld\"\n io.println(int.to_string(string.length(s)) <> \" \" <> int.to_string(string.byte_at(s, 1)) <> \" \" <> string.slice(s, 0, 3) <> string.slice(s, 7, 13))\n if same(s, \"héllo\" <> \" wörld\") && s != \"x\" { io.println(\"eq\") } else { io.println(\"ne\") } }\n",
    // B2: a byte out of range stops the program by name.
    "pub fn main() -> Int { string.byte_at(\"abc\", 3) }\n",
    // B2: a slice splitting a character stops it.
    "pub fn main() / {IO} { io.println(string.slice(\"é\", 0, 1)) }\n",
    // B2: shifts, bitwise and wrapping arithmetic.
    "fn f(a: Int, b: Int) -> Int { int.shl(a, b) + int.shr(-a, b) + int.ushr(-1, 60) + int.and(a, 6) + int.or(a, 8) + int.xor(a, 3) }\npub fn main() / {IO} { io.println(int.to_string(f(5, 2)))\n io.println(int.to_string(int.wrapping_add(9223372036854775807, 1)))\n io.println(int.to_string(int.wrapping_mul(4611686018427387904, 4) + int.wrapping_sub(-9223372036854775807 - 1, 1))) }\n",
    // B2: a shift out of range stops the program by name.
    "fn f(n: Int) -> Int { int.ushr(1, n) }\npub fn main() -> Int { f(64) }\n",
    // B2: a negative shift too.
    "fn f(n: Int) -> Int { int.shl(1, n) }\npub fn main() -> Int { f(-1) }\n",
    // B2: many short-lived strings, the live ones kept.
    "fn spin(n: Int, keep: String) -> String { if n == 0 { keep } else { let junk = int.to_string(n) <> \"junk\"\n spin(n - 1, if n % 1000 == 0 { keep <> string.slice(junk, 0, 1) } else { keep }) } }\npub fn main() / {IO} { io.println(spin(20000, \"k\")) }\n",
    // B2: a slice of a value nothing else holds: its argument rooted.
    "fn f(n: Int) -> String { string.slice(int.to_string(n) <> \"abcdef\", 2, 6) }\npub fn main() / {IO} { io.println(f(12345)) }\n",
    // B3: a ground list built and folded, its nodes kept across collections.
    "type L { N, C(Int, L) }\nfn build(n: Int, acc: L) -> L { if n == 0 { acc } else { build(n - 1, C(n, acc)) } }\nfn sum(l: L, acc: Int) -> Int { match l { N -> acc  C(x, rest) -> sum(rest, acc + x) } }\npub fn main() -> Int { sum(build(5000, N), 0) }\n",
    // B3: nested patterns, first match wins, a match as a value.
    "type T { A, B(Int, String), C(Bool, T) }\nfn f(t: T) -> Int { let v = match t { A -> 0  B(1, _) -> 10  B(n, \"x\") -> n + 100  B(n, _) -> n  C(True, B(m, _)) -> m + 1  C(False, C(_, A)) -> 7  C(_, rest) -> f(rest) }\n v * 2 }\npub fn main() / {IO} { io.println(int.to_string(f(A)) <> \" \" <> int.to_string(f(B(1, \"y\"))) <> \" \" <> int.to_string(f(B(5, \"x\"))) <> \" \" <> int.to_string(f(B(5, \"z\"))) <> \" \" <> int.to_string(f(C(True, B(3, \"\")))) <> \" \" <> int.to_string(f(C(False, C(True, A)))) <> \" \" <> int.to_string(f(C(True, C(False, B(9, \"q\")))))) }\n",
    // B3: literal scrutinees: Int, Bool, String, Unit.
    "fn i(n: Int) -> String { match n { 0 -> \"zero\"  1 -> \"one\"  _ -> \"many\" } }\nfn b(x: Bool) -> Int { match x { True -> 1  False -> 0 } }\nfn s(x: String) -> Int { match x { \"\" -> 0  \"é\" -> 2  _ -> 9 } }\nfn u(x: Unit) -> Int { match x { Unit -> 5 } }\npub fn main() / {IO} { io.println(i(0) <> i(1) <> i(7) <> int.to_string(b(True) + s(\"é\") + s(\"\") + s(\"zz\") + u(Unit))) }\n",
    // B3: structural equality on data.
    "type P { P(Int, String), Q(P, Bool) }\nfn same(a: P, b: P) -> Bool { a == b }\npub fn main() / {IO} { let x = Q(P(1, \"a\"), True)\n if same(x, Q(P(1, \"a\"), True)) && x != Q(P(1, \"b\"), True) && !same(P(2, \"c\"), P(3, \"c\")) { io.println(\"ok\") } else { io.println(\"bad\") } }\n",
    // B3: binders bound only once their arm's test passes.
    "type T { A(Int), B(Int, Int) }\nfn f(t: T, x: Int) -> Int { match t { B(x, 0) -> x  A(_) -> x  B(_, y) -> x + y } }\npub fn main() -> Int { f(B(5, 1), 100) + f(A(2), 10) }\n",
    // B3: a tree of strings kept while building another.
    "type Tr { Leaf, Node(Tr, String, Tr) }\nfn ins(t: Tr, s: String) -> Tr { match t { Leaf -> Node(Leaf, s, Leaf)  Node(l, v, r) -> if string.length(s) < string.length(v) { Node(ins(l, s), v, r) } else { Node(l, v, ins(r, s)) } } }\nfn go(n: Int, t: Tr) -> Tr { if n == 0 { t } else { go(n - 1, ins(t, int.to_string(n * 7919 % 1000))) } }\nfn show(t: Tr) -> String { match t { Leaf -> \".\"  Node(l, v, r) -> \"(\" <> show(l) <> v <> show(r) <> \")\" } }\npub fn main() / {IO} { io.println(show(go(60, Leaf))) }\n",
    // B4: a generic list at three types, its functions cloned per instance.
    "type List(a) { Nil, Cons(a, List(a)) }\nfn len(xs: List(a), n: Int) -> Int { match xs { Nil -> n  Cons(_, r) -> len(r, n + 1) } }\nfn rev(xs: List(a), acc: List(a)) -> List(a) { match xs { Nil -> acc  Cons(x, r) -> rev(r, Cons(x, acc)) } }\nfn heads(xs: List(List(String))) -> String { match xs { Nil -> \"\"  Cons(Cons(s, _), r) -> s <> heads(r)  Cons(Nil, r) -> \"-\" <> heads(r) } }\npub fn main() / {IO} { let a = rev(Cons(1, Cons(2, Nil)), Nil)\n let b = rev(Cons(\"x\", Cons(\"y\", Nil)), Nil)\n let c = Cons(b, Cons(Nil, Cons(Cons(\"z\", Nil), Nil)))\n io.println(int.to_string(len(a, 0) + len(b, 0) + len(c, 0)) <> heads(c)) }\n",
    // B4: two parameters swapped, a Maybe of a pair, equality on instances.
    "type Pair(a, b) { Pair(a, b) }\ntype Maybe(a) { No, Yes(a) }\nfn swap(p: Pair(a, b)) -> Pair(b, a) { match p { Pair(x, y) -> Pair(y, x) } }\nfn get(m: Maybe(a), d: a) -> a { match m { No -> d  Yes(x) -> x } }\npub fn main() / {IO} { let p = swap(Pair(1, \"one\"))\n let q = get(Yes(p), Pair(\"none\", 0))\n match q { Pair(s, n) -> io.println(s <> int.to_string(n)) }\n if Yes(Pair(1, True)) == Yes(Pair(1, True)) && Yes(2) != No { io.println(\"eq\") } else { io.println(\"ne\") } }\n",
    // B4: an unconstrained variable is Unit.
    "type List(a) { Nil, Cons(a, List(a)) }\nfn len(xs: List(a)) -> Int { match xs { Nil -> 0  Cons(_, r) -> 1 + len(r) } }\npub fn main() -> Int { len(Nil) }\n",
    // B4: a generic list built and folded by tail calls.
    "type List(a) { Nil, Cons(a, List(a)) }\nfn range(n: Int, acc: List(Int)) -> List(Int) { if n == 0 { acc } else { range(n - 1, Cons(n, acc)) } }\nfn fold(xs: List(a), acc: Int, f: Int) -> Int { match xs { Nil -> acc  Cons(_, r) -> fold(r, acc + f, f) } }\npub fn main() -> Int { fold(range(3000, Nil), 0, 3) }\n",
    // B4: a generic `let` used at two types is refused, not miscompiled.
    "type List(a) { Nil, Cons(a, List(a)) }\nfn len(xs: List(a)) -> Int { match xs { Nil -> 0  Cons(_, r) -> 1 + len(r) } }\npub fn main() -> Int { let n = Nil\n let a = Cons(1, n)\n let b = Cons(\"s\", Cons(\"t\", n))\n len(a) * 10 + len(b) }\n",
    // B5: closures capturing an Int, a String and a Bool, nested captures.
    "fn mk(n: Int, s: String, b: Bool) -> fn(Int) -> String { fn(x) { let inner = fn(y) { if b { s <> int.to_string(n + y) } else { s } }\n inner(x * 2) } }\npub fn main() / {IO} { let f = mk(10, \"v\", True)\n let g = mk(0, \"w\", False)\n io.println(f(1) <> g(5) <> f(2)) }\n",
    // B5: functions in data, a computed callee, a constructor as a value.
    "type List(a) { Nil, Cons(a, List(a)) }\ntype Box { Box(Int) }\nfn inc(x: Int) -> Int { x + 1 }\nfn dbl(x: Int) -> Int { x * 2 }\nfn apply_all(fs: List(fn(Int) -> Int), x: Int) -> Int { match fs { Nil -> x  Cons(f, r) -> apply_all(r, f(x)) } }\nfn map(xs: List(Int), f: fn(Int) -> Box) -> List(Box) { match xs { Nil -> Nil  Cons(h, t) -> Cons(f(h), map(t, f)) } }\nfn sum(xs: List(Box)) -> Int { match xs { Nil -> 0  Cons(Box(n), t) -> n + sum(t) } }\npub fn main() / {IO} { let c = True\n io.println(int.to_string(apply_all(Cons(inc, Cons(dbl, Cons(fn(x) { x - 3 }, Nil))), 5) + (if c { inc } else { dbl })(100) + sum(map(Cons(1, Cons(2, Nil)), Box)))) }\n",
    // B5: a loop through a closure in tail position, a hundred million deep.
    "type K { K(fn(K, Int, Int) -> Int) }\nfn go(k: K, n: Int, acc: Int) -> Int { if n == 0 { acc } else { match k { K(f) -> f(k, n - 1, acc + 1) } } }\npub fn main() -> Int { go(K(go), 100000000, 0) }\n",
    // B5: captured strings kept across collections.
    "fn adder(s: String) -> fn(String) -> String { fn(t) { s <> t <> s } }\nfn loop(n: Int, f: fn(String) -> String, acc: String) -> String { if n == 0 { acc } else { loop(n - 1, adder(int.to_string(n)), f(string.slice(acc, 0, 1))) } }\npub fn main() / {IO} { io.println(loop(300, adder(\"x\"), \"start\")) }\n",
    // B6: arrays of words and of heap values, grown, set and read back.
    "fn fill(a: Array(Int), i: Int, n: Int) -> Array(Int) { if i == n { a } else { fill(array.push(a, i * i), i + 1, n) } }\nfn names(a: Array(String), i: Int) -> Array(String) { if i == 0 { a } else { names(array.push(a, \"n\" <> int.to_string(i)), i - 1) } }\nfn sum(borrow a: Array(Int), i: Int, acc: Int) -> Int { if i == array.length(a) { acc } else { sum(a, i + 1, acc + array.get(a, i)) } }\npub fn main() / {IO} { let a = array.set(fill(array.new(), 0, 200), 3, 1000)\n let s = names(array.new(), 50)\n io.println(int.to_string(sum(a, 0, 0)) <> array.get(s, 7) <> int.to_string(array.length(s))) }\n",
    // B6: an index out of range stops the program by name.
    "pub fn main() -> Int { let a = array.push(array.new(), 1)\n array.get(a, 1) }\n",
    // B6: a buffer built in pieces, its length, its text.
    "fn build(b: Buffer, n: Int) -> Buffer { if n == 0 { b } else { build(buffer.push(b, int.to_string(n) <> \",\"), n - 1) } }\npub fn main() / {IO} { let b = build(buffer.new(), 300)\n let n = buffer.length(b)\n io.println(int.to_string(n) <> \":\" <> string.slice(buffer.finish(b), 0, 20)) }\n",
    // B6: arrays of Bool and of data in a record.
    "type R { R(Array(Bool), Array(String)) }\nfn mk() -> R { R(array.push(array.push(array.new(), True), False), array.push(array.new(), \"x\")) }\npub fn main() / {IO} { match mk() { R(bs, ss) -> if array.get(bs, 1) { io.println(\"t\") } else { io.println(array.get(ss, 0) <> int.to_string(array.length(bs))) } } }\n",
    // B6: a missing argument and a missing file stop the program by name.
    "pub fn main() / {IO} { if io.file_exists(\"/nonexistent/elya\") { io.println(\"odd\") } else { io.println(int.to_string(io.arg_count())) }\n io.println(io.read_file(\"/nonexistent/elya\")) }\n",
    // B6: reading an argument that is not there.
    "pub fn main() / {IO} { io.println(io.arg(0)) }\n",
    // B3: a string pattern allocated with the computed scrutinee rooted.
    "type T { B(String, String), C(T, Int) }\nfn mk(s: String) -> T { B(s, s <> \"!\") }\nfn f(n: Int) -> String { match mk(int.to_string(n)) { B(\"x\", _) -> \"no\"  B(_, t) -> t  C(_, _) -> \"c\" } }\npub fn main() / {IO} { io.println(f(12)) }\n",
    // B3: a string pattern inside a constructor, its enclosing objects rooted.
    "type T { B(String, String), C(T, Int) }\nfn g(t: T) -> Int { match t { C(B(\"k\", _), n) -> n  C(B(_, s), n) -> string.length(s) + n  _ -> 0 } }\npub fn main() -> Int { g(C(B(\"a\" <> \"b\", \"cd\" <> \"e\"), 4)) }\n",
    // B3: a string pattern with a pending operand rooted.
    "fn g(s: String) -> String { int.to_string(string.length(s)) <> match s { \"a\" -> \"A\"  \"b\" -> \"B\"  _ -> \"?\" } }\npub fn main() / {IO} { io.println(g(\"zz\") <> g(\"b\")) }\n",
    // B5: a computed callee rooted while its arguments allocate.
    "fn adder(s: String) -> fn(String) -> String { fn(t) { s <> t } }\npub fn main() / {IO} { io.println(adder(\"a\" <> \"b\")(int.to_string(7) <> \"c\")) }\n",
    // B5: the closure-tag bound counts lambdas.
    "fn k() -> fn(Int) -> Int { if 1 < 2 { fn(x) { 1 } } else { fn(x) { 2 } } }\npub fn main() -> Int { k()(0) }\n",
    // B5: the closure-tag bound counts constructors used as values.
    "type B { B(Int) }\nfn k() -> fn(Int) -> B { if 1 < 2 { B } else { B } }\npub fn main() -> Int { match k()(3) { B(_) -> 7 } }\n",
    // B5: a parameter shadowing a top-level function, as a value and as a callee.
    "fn inc(x: Int) -> Int { x + 1 }\nfn ap(f: fn(Int) -> Int, x: Int) -> Int { f(x) }\nfn g(inc: fn(Int) -> Int) -> Int { ap(inc, 10) + inc(1) }\nfn h(inc: fn(Int) -> Int) -> Int { inc(5) }\npub fn main() -> Int { g(fn(x) { x * 3 }) * 100 + h(fn(x) { x - 7 }) }\n",
    // B4: a local named like a generic function is not instantiated.
    "type List(a) { Nil, Cons(a, List(a)) }\nfn len(xs: List(a)) -> Int { match xs { Nil -> 0  Cons(_, r) -> 1 + len(r) } }\nfn f(len: Int) -> Int { len + 1 }\npub fn main() -> Int { f(41) + len(Cons(1, Nil)) }\n",
    // B1: dividing by -1, and dividing MIN, are not overflows.
    "fn f(a: Int, b: Int) -> Int { a / b }\npub fn main() -> Int { f(7, -1) + f(-9223372036854775807 - 1, 2) }\n",
    // B3: a non-tail match's binders bound only in their own arm.
    "type T { A(Int), B(Int, Int) }\nfn f(t: T, x: Int) -> Int { let v = match t { B(x, 0) -> x  A(_) -> x  B(_, y) -> x + y }\n v * 2 }\npub fn main() -> Int { f(B(5, 1), 100) + f(A(2), 10) }\n",
    // B5: a capture read only as a match's scrutinee.
    "type T { A, B(Int) }\nfn mk(t: T) -> fn(Int) -> Int { fn(x) { match t { A -> x  B(n) -> n } } }\npub fn main() -> Int { mk(B(7))(1) * 10 + mk(A)(3) }\n",
    // Effects (E2): a handler in an `else` branch.
    "effect Ask { fn ask() -> Int }\nfn f(b: Bool) -> Int { if b { 1 } else { handle { ask() + 1 } with { Ask.ask() -> resume(41) } } }\npub fn main() -> Int { f(False) }\n",
    // Effects (E2): a handler in a match arm.
    "effect Ask { fn ask() -> Int }\nfn f(n: Int) -> Int { match n { 0 -> 1  _ -> handle { ask() + 1 } with { Ask.ask() -> resume(41) } } }\npub fn main() -> Int { f(5) }\n",
    // Effects (E2): a handler in a lambda's body.
    "effect Ask { fn ask() -> Int }\nfn ap(f: fn(Int) -> Int) -> Int { f(1) }\npub fn main() -> Int { ap(fn(x) { handle { ask() + x } with { Ask.ask() -> resume(41) } }) }\n",
    // Records: a six-parameter tail loop.
    "fn loop(a: Int, b: Int, c: Int, d: Int, e: Int, f: Int) -> Int { if a == 0 { b + c + d + e + f } else { loop(a - 1, b + 1, c, d * 1, e, f + a) } }\npub fn main() -> Int { loop(2000, 0, 1, 2, 3, 4) }\n",
    // Records: a lambda of five parameters through a higher-order function, strings in the record.
    "fn ap(f: fn(String, Int, String, Int, String) -> String) -> String { f(\"a\", 1, \"b\" <> \"c\", 2, int.to_string(3)) }\npub fn main() / {IO} { let s = \"!\" <> \"?\"\n io.println(ap(fn(a, b, c, d, e) { a <> int.to_string(b) <> c <> int.to_string(d) <> e <> s })) }\n",
    // Records: a constructor of five fields as a value; a field of a four-parameter function.
    "type R { R(Int, String, Int, String, Int) }\ntype H { H(fn(Int, Int, Int, Int) -> Int) }\nfn mk(f: fn(Int, String, Int, String, Int) -> R) -> R { f(1, \"x\", 2, \"y\", 3) }\nfn sum4(a: Int, b: Int, c: Int, d: Int) -> Int { a * 1000 + b * 100 + c * 10 + d }\npub fn main() / {IO} { match mk(R) { R(a, s, b, t, c) -> match H(sum4) { H(g) -> io.println(s <> t <> int.to_string(a + b + c + g(1, 2, 3, 4))) } } }\n",
    // Records: an instance of a parametric type holding four-parameter functions.
    "type List(a) { Nil, Cons(a, List(a)) }\nfn run(fs: List(fn(Int, Int, Int, Int) -> Int), acc: Int) -> Int { match fs { Nil -> acc  Cons(f, r) -> run(r, acc + f(1, 2, 3, 4)) } }\nfn add4(a: Int, b: Int, c: Int, d: Int) -> Int { a + b + c + d }\npub fn main() -> Int { run(Cons(add4, Cons(fn(a, b, c, d) { a * b * c * d }, Nil)), 0) }\n",
    // Records: mutual tail calls of eight parameters.
    "fn ping(n: Int, a: Int, b: Int, c: Int, d: Int, e: Int, f: Int, g: Int) -> Int { if n == 0 { a + b + c + d + e + f + g } else { pong(n - 1, b, c, d, e, f, g, a + 1) } }\nfn pong(n: Int, a: Int, b: Int, c: Int, d: Int, e: Int, f: Int, g: Int) -> Int { ping(n, g, a, b, c, d, e, f) }\npub fn main() -> Int { ping(3000, 1, 2, 3, 4, 5, 6, 7) }\n",
    // Refused: a parametric type's field of a four-parameter function.
    "type Box(a) { Box(fn(a, a, a, a) -> a) }\nfn get(b: Box(Int)) -> Int { match b { Box(f) -> f(1, 2, 3, 4) } }\npub fn main() -> Int { get(Box(fn(a, b, c, d) { a + b + c + d })) }\n",
    // Records: a function of four parameters never called is still written.
    "type T { A(Int) }\nfn unused(a: Int, b: Int, t: T, d: String) -> Int { match t { A(n) -> a + b + n + string.length(d) } }\npub fn main() -> Int { 7 }\n",
    // Floats: arithmetic and its text, inf, NaN and -0.0 from arithmetic.
    "pub fn main() / {IO} {\n  let z = 0.0\n  io.println(float.to_string(0.1 +. 0.2))\n  io.println(float.to_string(1.0 /. z))\n  io.println(float.to_string(z /. z))\n  io.println(float.to_string(-.z))\n  io.println(float.to_string(2.5e-310 *. 0.5 -. 1.0e300 *. 1.0e10))\n}\n",
    // Floats: comparisons, NaN unequal to itself, -0.0 equal to 0.0.
    "fn b(x: Bool) -> String { if x { \"T\" } else { \"F\" } }\npub fn main() / {IO} {\n  let n = 0.0 /. 0.0\n  io.println(b(n == n) <> b(n != n) <> b(n <. 1.0) <> b(0.0 == -0.0) <> b(1.5 >=. 1.5) <> b(2.0 >. 1.0) <> b(1.0 <=. 0.5))\n}\n",
    // Floats: the conversions, the bits both ways, parse.
    "pub fn main() / {IO} -> Int {\n  io.println(float.to_string(float.of_int(7) *. 0.5))\n  io.println(int.to_string(float.round(2.5) + float.truncate(-2.7)))\n  io.println(int.to_string(float.to_bits(1.0)))\n  io.println(float.to_string(float.of_bits(4611686018427387904)))\n  io.println(float.to_string(float.parse(\"1_000.125e-2\")))\n  float.round(-0.5)\n}\n",
    // Floats: == on data compares a Float field as a float.
    "type P { P(Float, Int) }\npub fn main() -> Bool { P(0.0, 1) == P(-0.0, 1) && P(0.0 /. 0.0, 1) != P(0.0 /. 0.0, 1) }\n",
    // Floats: main answers a Float.
    "pub fn main() -> Float { 1.5 *. 3.0 }\n",
    // Floats: parse fails by name.
    "pub fn main() -> Float { float.parse(\"1.5x\") }\n",
    // Floats: in data, captured by a closure, summed in a tail loop.
    "type L { N, C(Float, L) }\nfn sum(l: L, acc: Float) -> Float { match l { N -> acc  C(x, r) -> sum(r, acc +. x) } }\npub fn main() / {IO} {\n  let k = 0.25\n  let f = fn(x) { x *. k }\n  io.println(float.to_string(sum(C(f(2.0), C(1.0e-3, N)), 0.0)))\n}\n",
    // Effects (E2): a perform's answer named and used, a return clause.
    "effect Ask { fn ask(n: Int) -> Int }\nfn twice(x: Int) / {Ask} -> Int {\n  let a = ask(x)\n  a + ask(a)\n}\npub fn main() -> Int {\n  handle { twice(3) } with {\n    Ask.ask(n) -> resume(n * 10)\n    return(v) -> v + 1\n  }\n}\n",
    // Effects (E2): a frame saving strings across a perform, a list built.
    "effect Ask { fn ask() -> String }\ntype List(a) { Nil, Cons(a, List(a)) }\nfn build(n: Int, acc: List(String)) / {Ask} -> List(String) {\n  if n == 0 { acc } else {\n    let s = ask()\n    build(n - 1, Cons(s <> int.to_string(n), acc))\n  }\n}\nfn len(xs: List(String)) -> Int { match xs { Nil -> 0  Cons(_, t) -> 1 + len(t) } }\nfn join(xs: List(String)) -> String { match xs { Nil -> \"\"  Cons(h, t) -> h <> \",\" <> join(t) } }\npub fn main() / {IO} -> Unit {\n  let xs = handle { build(20, Nil) } with { Ask.ask() -> resume(\"x\") }\n  io.println(join(xs))\n  io.println(int.to_string(len(xs)))\n}\n",
    // Effects (E2): a clause that does not resume (an exception), IO in it.
    "effect Fail { fn fail(msg: String) -> Int }\nfn safe_div(a: Int, b: Int) / {Fail} -> Int { if b == 0 { fail(\"div by zero\") } else { a / b } }\nfn calc(x: Int) / {Fail} -> Int { safe_div(100, x) + safe_div(10, x - 1) }\nfn try(x: Int) / {IO} -> Int {\n  handle { calc(x) } with {\n    Fail.fail(m) -> { io.println(\"failed: \" <> m)\n      0 - 1 }\n    return(v) -> v * 2\n  }\n}\npub fn main() / {IO} -> Int { try(5) + try(0) + try(1) }\n",
    // Effects (E2): a non-tail resume (a generator summing after it).
    "effect Gen { fn yield(n: Int) -> Unit }\nfn gen(i: Int, n: Int) / {Gen} -> Unit { if i > n { Unit } else { yield(i * i)\n  gen(i + 1, n) } }\npub fn main() / {IO} -> Int {\n  let total = handle { gen(1, 10)\n    0 } with {\n    Gen.yield(n) -> { io.println(int.to_string(n))\n      let rest = resume(Unit)\n      rest + n }\n  }\n  total\n}\n",
    // Effects (E2): sites in `if` and `match` and a five-parameter effectful function (records and the continuation).
    "effect E { fn e(x: Int, y: Int) -> Int }\nfn f(a: Int, b: Int, c: Int, d: Int, s: String) / {E} -> String {\n  let p = e(a, b)\n  let q = if p > 3 { e(c, d) } else { 0 }\n  let r = match q { 0 -> e(1, 1)  n -> n + e(n, 0) }\n  s <> \":\" <> int.to_string(p) <> \":\" <> int.to_string(q) <> \":\" <> int.to_string(r)\n}\npub fn main() / {IO} -> Unit {\n  io.println(handle { f(1, 2, 3, 4, \"A\") } with { E.e(x, y) -> resume(x + y) })\n  io.println(handle { f(1, 1, 3, 4, \"B\") } with { E.e(x, y) -> resume(x * y + 1) })\n}\n",
    // Effects (E2): the handle's saved values in a clause, `&&` over effectful calls, a `Bool` handle.
    "effect Ask { fn ask(n: Int) -> Int }\nfn g(n: Int) / {Ask} -> Bool { ask(n) > 10 }\npub fn main() / {IO} -> Bool {\n  let base = 5\n  let label = \"base\"\n  let b = handle { g(3) && g(4) } with {\n    Ask.ask(n) -> { io.println(label <> int.to_string(base + n))\n      resume(n * base) }\n    return(v) -> if v { False } else { True }\n  }\n  b\n}\n",
    // Effects (E2): a second resume stops by name.
    "effect Once { fn once() -> Int }\npub fn main() -> Int {\n  handle { once() + 1 } with { Once.once() -> { let a = resume(1)\n    a + resume(2) } }\n}\n",
    // Effects (E2): a clause's `if` resuming in one branch only, a frame's saved list.
    "effect Ask { fn ask(s: String) -> String }\ntype List(a) { Nil, Cons(a, List(a)) }\ntype Pair { Pair(String, Int) }\nfn names(xs: List(String)) / {Ask} -> List(Pair) {\n  match xs {\n    Nil -> Nil\n    Cons(h, t) -> Cons(Pair(ask(h), string.length(h)), names(t))\n  }\n}\nfn show(ps: List(Pair)) -> String { match ps { Nil -> \".\"  Cons(Pair(s, n), t) -> s <> int.to_string(n) <> \" \" <> show(t) } }\nfn outer(xs: List(String), tag: String) / {IO} -> String {\n  let prefix = tag <> \"-\"\n  let r = handle { show(names(xs)) } with {\n    Ask.ask(s) -> if string.length(s) > 2 { resume(prefix <> s) } else { \"short:\" <> s }\n    return(v) -> \"[\" <> v <> \"]\"\n  }\n  io.println(prefix)\n  r\n}\npub fn main() / {IO} -> Unit {\n  io.println(outer(Cons(\"abc\", Cons(\"defg\", Cons(\"hij\", Nil))), \"T\"))\n  io.println(outer(Cons(\"abc\", Cons(\"de\", Cons(\"hij\", Nil))), \"U\"))\n}\n",
    // Effects (E2): a site as a scrutinee, two thousand frames deep.
    "effect Choose { fn pick(a: Int, b: Int) -> Int }\nfn sum4(a: Int, b: Int, c: Int, d: Int) / {Choose} -> Int {\n  let x = pick(a, b)\n  let y = match pick(c, d) { 0 -> 100  n -> n }\n  x + y + pick(x, y)\n}\nfn deep(n: Int) / {Choose} -> Int { if n == 0 { 0 } else { pick(n, 1) + deep(n - 1) } }\npub fn main() / {IO} -> Int {\n  let a = handle { sum4(1, 2, 3, 4) } with { Choose.pick(a, b) -> resume(if a > b { a } else { b }) }\n  let b = handle { sum4(1, 2, 0, 0) } with { Choose.pick(a, b) -> resume(a) }\n  let c = handle { deep(2000) } with { Choose.pick(a, b) -> resume(a - b) return(v) -> v + 1 }\n  io.println(int.to_string(a))\n  io.println(int.to_string(b))\n  c\n}\n",
    // Effects (E2): a non-tail resume inside a string concatenation, a `Bool` region.
    "effect Log { fn log(s: String) -> Unit }\nfn work(n: Int) / {Log} -> Bool {\n  log(\"work \" <> int.to_string(n))\n  let ok = n % 2 == 0\n  log(if ok { \"even\" } else { \"odd\" })\n  ok\n}\nfn collect(n: Int) -> String {\n  handle { if work(n) { \"yes\" } else { \"no\" } } with {\n    Log.log(s) -> s <> \"; \" <> resume(Unit)\n    return(v) -> v\n  }\n}\npub fn main() / {IO} -> Unit {\n  io.println(collect(3))\n  io.println(collect(4))\n}\n",
    // Effects (E2): a handle inside an effectful function, the outer handler current again after it.
    "effect Ask { fn ask() -> Int }\nfn add(n: Int) / {Ask} -> Int { n + ask() }\nfn twice(n: Int) / {Ask} -> Int {\n  let inner = handle { add(n) * 10 } with { Ask.ask() -> resume(1) }\n  inner + ask()\n}\npub fn main() -> Int { handle { twice(5) } with { Ask.ask() -> resume(1000) } }\n",
    // Effects (E2): sites as a constructor's fields.
    "effect Rd { fn rd() -> Int }\ntype Tree { Leaf, Node(Tree, Int, Tree) }\nfn build(d: Int) / {Rd} -> Tree { if d == 0 { Leaf } else { Node(build(d - 1), rd(), build(d - 1)) } }\nfn sum(t: Tree) -> Int { match t { Leaf -> 0  Node(l, v, r) -> sum(l) + v + sum(r) } }\npub fn main() -> Int {\n  let t = handle { build(6) } with { Rd.rd() -> resume(3) }\n  sum(t)\n}\n",
    // Effects (E2): the operands before a site evaluated before it.
    "effect Ask { fn ask() -> Int }\nfn trace(s: String, n: Int) / {IO} -> Int { io.println(s)\n  n }\nfn pair(a: Int, b: Int, c: Int) -> Int { a * 100 + b * 10 + c }\nfn g() / {Ask, IO} -> Int { pair(trace(\"left\", 1), ask(), trace(\"right\", 3)) }\npub fn main() / {IO} -> Int { handle { g() } with { Ask.ask() -> { io.println(\"ask\")\n  resume(2) } } }\n",
    // Effects (E3): a handle that leaks an effect to an outer one.
    "effect Out { fn out(s: String) -> Unit }\neffect In { fn get() -> Int }\nfn prog() / {Out, In} -> Int {\n  out(\"start\")\n  let a = get()\n  out(\"got \" <> int.to_string(a))\n  let b = get()\n  out(\"got \" <> int.to_string(b))\n  a * b\n}\npub fn main() / {IO} -> Int {\n  handle {\n    handle { prog() } with {\n      In.get() -> resume(7)\n      return(v) -> v + 1\n    }\n  } with {\n    Out.out(s) -> { io.println(s)\n      resume(Unit) }\n    return(v) -> v * 10\n  }\n}\n",
    // Effects (E3): a handle that leaks an effect, inside an effectful function.
    "effect A { fn a(n: Int) -> Int }\neffect B { fn b(n: Int) -> Int }\nfn both(n: Int) / {A, B} -> Int { a(n) + b(n) + a(b(n)) }\nfn inner(n: Int) / {B} -> Int { handle { both(n) } with { A.a(x) -> resume(x + 100) } }\npub fn main() -> Int { handle { inner(1) * 2 } with { B.b(x) -> resume(x * 3)  return(v) -> v - 1 } }\n",
    // Refused: a multi-shot handler in an `else` branch (the stage checker reads every branch).
    "effect multi Pick { fn pick() -> Bool }\nfn f(b: Bool) -> Int { if b { 1 } else { handle { if pick() { 1 } else { 2 } } with multi { Pick.pick() -> resume(True) + resume(False) } } }\npub fn main() -> Int { f(False) }\n",
    // Refused: a multi-shot handler in a match arm.
    "effect multi Pick { fn pick() -> Bool }\nfn f(n: Int) -> Int { match n { 0 -> 1  _ -> handle { if pick() { 1 } else { 2 } } with multi { Pick.pick() -> resume(True) + resume(False) } } }\npub fn main() -> Int { f(5) }\n",
    // Refused: a multi-shot handler in a lambda's body.
    "effect multi Pick { fn pick() -> Bool }\nfn ap(f: fn(Int) -> Int) -> Int { f(1) }\npub fn main() -> Int { ap(fn(x) { handle { if pick() { x } else { 2 } } with multi { Pick.pick() -> resume(True) + resume(False) } }) }\n",
    // Effects (E2, review): a site as a call's callee.
    "effect Ask { fn ask() -> Int }\nfn get() / {Ask} -> fn(Int) -> Int { let n = ask()\n  fn(x) { x + n } }\nfn g() / {Ask} -> Int { get()(1) }\npub fn main() -> Int { handle { g() } with { Ask.ask() -> resume(41) } }\n",
    // Effects (E2, review): a site in a resume's argument, in a handle inside a clause.
    "effect Ask { fn ask() -> Int }\neffect Oth { fn oth() -> Int }\nfn f() / {Ask} -> Int { ask() * 2 }\npub fn main() -> Int { handle { f() } with { Ask.ask() -> handle { resume(oth() + 1) } with { Oth.oth() -> resume(10) } } }\n",
    // Effects (E2, review): a callee evaluated before a site among the arguments.
    "effect Ask { fn ask() -> Int }\nfn pick(s: String) / {IO} -> fn(Int) -> Int { io.println(s)\n  fn(x) { x + 1 } }\nfn g() / {Ask, IO} -> Int { pick(\"callee\")(ask()) }\npub fn main() / {IO} -> Int { handle { g() } with { Ask.ask() -> { io.println(\"ask\")\n  resume(2) } } }\n",
    // Effects (E2): a site frame of 60 saved values, the most its mask word holds.
    "effect Ask { fn ask() -> Int }\nfn f() / {Ask} -> String {\n  let s0 = int.to_string(0)\n  let s1 = int.to_string(1)\n  let s2 = int.to_string(2)\n  let s3 = int.to_string(3)\n  let s4 = int.to_string(4)\n  let s5 = int.to_string(5)\n  let s6 = int.to_string(6)\n  let s7 = int.to_string(7)\n  let s8 = int.to_string(8)\n  let s9 = int.to_string(9)\n  let s10 = int.to_string(10)\n  let s11 = int.to_string(11)\n  let s12 = int.to_string(12)\n  let s13 = int.to_string(13)\n  let s14 = int.to_string(14)\n  let s15 = int.to_string(15)\n  let s16 = int.to_string(16)\n  let s17 = int.to_string(17)\n  let s18 = int.to_string(18)\n  let s19 = int.to_string(19)\n  let s20 = int.to_string(20)\n  let s21 = int.to_string(21)\n  let s22 = int.to_string(22)\n  let s23 = int.to_string(23)\n  let s24 = int.to_string(24)\n  let s25 = int.to_string(25)\n  let s26 = int.to_string(26)\n  let s27 = int.to_string(27)\n  let s28 = int.to_string(28)\n  let s29 = int.to_string(29)\n  let s30 = int.to_string(30)\n  let s31 = int.to_string(31)\n  let s32 = int.to_string(32)\n  let s33 = int.to_string(33)\n  let s34 = int.to_string(34)\n  let s35 = int.to_string(35)\n  let s36 = int.to_string(36)\n  let s37 = int.to_string(37)\n  let s38 = int.to_string(38)\n  let s39 = int.to_string(39)\n  let s40 = int.to_string(40)\n  let s41 = int.to_string(41)\n  let s42 = int.to_string(42)\n  let s43 = int.to_string(43)\n  let s44 = int.to_string(44)\n  let s45 = int.to_string(45)\n  let s46 = int.to_string(46)\n  let s47 = int.to_string(47)\n  let s48 = int.to_string(48)\n  let s49 = int.to_string(49)\n  let s50 = int.to_string(50)\n  let s51 = int.to_string(51)\n  let s52 = int.to_string(52)\n  let s53 = int.to_string(53)\n  let s54 = int.to_string(54)\n  let s55 = int.to_string(55)\n  let s56 = int.to_string(56)\n  let s57 = int.to_string(57)\n  let s58 = int.to_string(58)\n  let s59 = int.to_string(59)\n  let y = ask()\n  s0 <> s1 <> s2 <> s3 <> s4 <> s5 <> s6 <> s7 <> s8 <> s9 <> s10 <> s11 <> s12 <> s13 <> s14 <> s15 <> s16 <> s17 <> s18 <> s19 <> s20 <> s21 <> s22 <> s23 <> s24 <> s25 <> s26 <> s27 <> s28 <> s29 <> s30 <> s31 <> s32 <> s33 <> s34 <> s35 <> s36 <> s37 <> s38 <> s39 <> s40 <> s41 <> s42 <> s43 <> s44 <> s45 <> s46 <> s47 <> s48 <> s49 <> s50 <> s51 <> s52 <> s53 <> s54 <> s55 <> s56 <> s57 <> s58 <> s59 <> int.to_string(y)\n}\npub fn main() / {IO} { io.println(handle { f() } with { Ask.ask() -> resume(7) }) }\n",
    // Effects (E2): a handler frame of 58 saved values, the most its mask word holds.
    "effect Ask { fn ask() -> Int }\npub fn main() / {IO} {\n  let s0 = int.to_string(0)\n  let s1 = int.to_string(1)\n  let s2 = int.to_string(2)\n  let s3 = int.to_string(3)\n  let s4 = int.to_string(4)\n  let s5 = int.to_string(5)\n  let s6 = int.to_string(6)\n  let s7 = int.to_string(7)\n  let s8 = int.to_string(8)\n  let s9 = int.to_string(9)\n  let s10 = int.to_string(10)\n  let s11 = int.to_string(11)\n  let s12 = int.to_string(12)\n  let s13 = int.to_string(13)\n  let s14 = int.to_string(14)\n  let s15 = int.to_string(15)\n  let s16 = int.to_string(16)\n  let s17 = int.to_string(17)\n  let s18 = int.to_string(18)\n  let s19 = int.to_string(19)\n  let s20 = int.to_string(20)\n  let s21 = int.to_string(21)\n  let s22 = int.to_string(22)\n  let s23 = int.to_string(23)\n  let s24 = int.to_string(24)\n  let s25 = int.to_string(25)\n  let s26 = int.to_string(26)\n  let s27 = int.to_string(27)\n  let s28 = int.to_string(28)\n  let s29 = int.to_string(29)\n  let s30 = int.to_string(30)\n  let s31 = int.to_string(31)\n  let s32 = int.to_string(32)\n  let s33 = int.to_string(33)\n  let s34 = int.to_string(34)\n  let s35 = int.to_string(35)\n  let s36 = int.to_string(36)\n  let s37 = int.to_string(37)\n  let s38 = int.to_string(38)\n  let s39 = int.to_string(39)\n  let s40 = int.to_string(40)\n  let s41 = int.to_string(41)\n  let s42 = int.to_string(42)\n  let s43 = int.to_string(43)\n  let s44 = int.to_string(44)\n  let s45 = int.to_string(45)\n  let s46 = int.to_string(46)\n  let s47 = int.to_string(47)\n  let s48 = int.to_string(48)\n  let s49 = int.to_string(49)\n  let s50 = int.to_string(50)\n  let s51 = int.to_string(51)\n  let s52 = int.to_string(52)\n  let s53 = int.to_string(53)\n  let s54 = int.to_string(54)\n  let s55 = int.to_string(55)\n  let s56 = int.to_string(56)\n  let s57 = int.to_string(57)\n  io.println(handle { int.to_string(ask()) } with { Ask.ask() -> { let t = s0 <> s1 <> s2 <> s3 <> s4 <> s5 <> s6 <> s7 <> s8 <> s9 <> s10 <> s11 <> s12 <> s13 <> s14 <> s15 <> s16 <> s17 <> s18 <> s19 <> s20 <> s21 <> s22 <> s23 <> s24 <> s25 <> s26 <> s27 <> s28 <> s29 <> s30 <> s31 <> s32 <> s33 <> s34 <> s35 <> s36 <> s37 <> s38 <> s39 <> s40 <> s41 <> s42 <> s43 <> s44 <> s45 <> s46 <> s47 <> s48 <> s49 <> s50 <> s51 <> s52 <> s53 <> s54 <> s55 <> s56 <> s57\n    resume(string.length(t)) } })\n}\n",
    // Refused: a site frame of 61 saved values.
    "effect Ask { fn ask() -> Int }\nfn f() / {Ask} -> String {\n  let s0 = int.to_string(0)\n  let s1 = int.to_string(1)\n  let s2 = int.to_string(2)\n  let s3 = int.to_string(3)\n  let s4 = int.to_string(4)\n  let s5 = int.to_string(5)\n  let s6 = int.to_string(6)\n  let s7 = int.to_string(7)\n  let s8 = int.to_string(8)\n  let s9 = int.to_string(9)\n  let s10 = int.to_string(10)\n  let s11 = int.to_string(11)\n  let s12 = int.to_string(12)\n  let s13 = int.to_string(13)\n  let s14 = int.to_string(14)\n  let s15 = int.to_string(15)\n  let s16 = int.to_string(16)\n  let s17 = int.to_string(17)\n  let s18 = int.to_string(18)\n  let s19 = int.to_string(19)\n  let s20 = int.to_string(20)\n  let s21 = int.to_string(21)\n  let s22 = int.to_string(22)\n  let s23 = int.to_string(23)\n  let s24 = int.to_string(24)\n  let s25 = int.to_string(25)\n  let s26 = int.to_string(26)\n  let s27 = int.to_string(27)\n  let s28 = int.to_string(28)\n  let s29 = int.to_string(29)\n  let s30 = int.to_string(30)\n  let s31 = int.to_string(31)\n  let s32 = int.to_string(32)\n  let s33 = int.to_string(33)\n  let s34 = int.to_string(34)\n  let s35 = int.to_string(35)\n  let s36 = int.to_string(36)\n  let s37 = int.to_string(37)\n  let s38 = int.to_string(38)\n  let s39 = int.to_string(39)\n  let s40 = int.to_string(40)\n  let s41 = int.to_string(41)\n  let s42 = int.to_string(42)\n  let s43 = int.to_string(43)\n  let s44 = int.to_string(44)\n  let s45 = int.to_string(45)\n  let s46 = int.to_string(46)\n  let s47 = int.to_string(47)\n  let s48 = int.to_string(48)\n  let s49 = int.to_string(49)\n  let s50 = int.to_string(50)\n  let s51 = int.to_string(51)\n  let s52 = int.to_string(52)\n  let s53 = int.to_string(53)\n  let s54 = int.to_string(54)\n  let s55 = int.to_string(55)\n  let s56 = int.to_string(56)\n  let s57 = int.to_string(57)\n  let s58 = int.to_string(58)\n  let s59 = int.to_string(59)\n  let s60 = int.to_string(60)\n  let y = ask()\n  s0 <> s1 <> s2 <> s3 <> s4 <> s5 <> s6 <> s7 <> s8 <> s9 <> s10 <> s11 <> s12 <> s13 <> s14 <> s15 <> s16 <> s17 <> s18 <> s19 <> s20 <> s21 <> s22 <> s23 <> s24 <> s25 <> s26 <> s27 <> s28 <> s29 <> s30 <> s31 <> s32 <> s33 <> s34 <> s35 <> s36 <> s37 <> s38 <> s39 <> s40 <> s41 <> s42 <> s43 <> s44 <> s45 <> s46 <> s47 <> s48 <> s49 <> s50 <> s51 <> s52 <> s53 <> s54 <> s55 <> s56 <> s57 <> s58 <> s59 <> s60 <> int.to_string(y)\n}\npub fn main() / {IO} { io.println(handle { f() } with { Ask.ask() -> resume(7) }) }\n",
    // Refused: a handler frame of 59 saved values.
    "effect Ask { fn ask() -> Int }\npub fn main() / {IO} {\n  let s0 = int.to_string(0)\n  let s1 = int.to_string(1)\n  let s2 = int.to_string(2)\n  let s3 = int.to_string(3)\n  let s4 = int.to_string(4)\n  let s5 = int.to_string(5)\n  let s6 = int.to_string(6)\n  let s7 = int.to_string(7)\n  let s8 = int.to_string(8)\n  let s9 = int.to_string(9)\n  let s10 = int.to_string(10)\n  let s11 = int.to_string(11)\n  let s12 = int.to_string(12)\n  let s13 = int.to_string(13)\n  let s14 = int.to_string(14)\n  let s15 = int.to_string(15)\n  let s16 = int.to_string(16)\n  let s17 = int.to_string(17)\n  let s18 = int.to_string(18)\n  let s19 = int.to_string(19)\n  let s20 = int.to_string(20)\n  let s21 = int.to_string(21)\n  let s22 = int.to_string(22)\n  let s23 = int.to_string(23)\n  let s24 = int.to_string(24)\n  let s25 = int.to_string(25)\n  let s26 = int.to_string(26)\n  let s27 = int.to_string(27)\n  let s28 = int.to_string(28)\n  let s29 = int.to_string(29)\n  let s30 = int.to_string(30)\n  let s31 = int.to_string(31)\n  let s32 = int.to_string(32)\n  let s33 = int.to_string(33)\n  let s34 = int.to_string(34)\n  let s35 = int.to_string(35)\n  let s36 = int.to_string(36)\n  let s37 = int.to_string(37)\n  let s38 = int.to_string(38)\n  let s39 = int.to_string(39)\n  let s40 = int.to_string(40)\n  let s41 = int.to_string(41)\n  let s42 = int.to_string(42)\n  let s43 = int.to_string(43)\n  let s44 = int.to_string(44)\n  let s45 = int.to_string(45)\n  let s46 = int.to_string(46)\n  let s47 = int.to_string(47)\n  let s48 = int.to_string(48)\n  let s49 = int.to_string(49)\n  let s50 = int.to_string(50)\n  let s51 = int.to_string(51)\n  let s52 = int.to_string(52)\n  let s53 = int.to_string(53)\n  let s54 = int.to_string(54)\n  let s55 = int.to_string(55)\n  let s56 = int.to_string(56)\n  let s57 = int.to_string(57)\n  let s58 = int.to_string(58)\n  io.println(handle { int.to_string(ask()) } with { Ask.ask() -> { let t = s0 <> s1 <> s2 <> s3 <> s4 <> s5 <> s6 <> s7 <> s8 <> s9 <> s10 <> s11 <> s12 <> s13 <> s14 <> s15 <> s16 <> s17 <> s18 <> s19 <> s20 <> s21 <> s22 <> s23 <> s24 <> s25 <> s26 <> s27 <> s28 <> s29 <> s30 <> s31 <> s32 <> s33 <> s34 <> s35 <> s36 <> s37 <> s38 <> s39 <> s40 <> s41 <> s42 <> s43 <> s44 <> s45 <> s46 <> s47 <> s48 <> s49 <> s50 <> s51 <> s52 <> s53 <> s54 <> s55 <> s56 <> s57 <> s58\n    resume(string.length(t)) } })\n}\n",
    // Effects (E3): an effectful lambda passed and called twice.
    "effect Ask { fn ask(n: Int) -> Int }\nfn twice(f: fn(Int) / {Ask} -> Int, x: Int) / {Ask} -> Int { f(f(x)) }\npub fn main() -> Int { handle { twice(fn(n) { ask(n) + 1 }, 3) } with { Ask.ask(n) -> resume(n * 2) } }\n",
    // Effects (E3): an effectful function as a value, called through it.
    "effect Ask { fn ask(n: Int) -> Int }\nfn step(n: Int) / {Ask} -> Int { ask(n) + 10 }\nfn apply(f: fn(Int) / {Ask} -> Int, n: Int) / {Ask} -> Int { let a = f(n)\n  f(a) * 2 }\npub fn main() / {IO} -> Int {\n  let g = step\n  let r = handle { apply(g, 1) } with { Ask.ask(n) -> resume(n + 100) }\n  io.println(int.to_string(r))\n  r\n}\n",
    // Effects (E3): a leaking handle's clause resuming in the middle and performing the outer effect around it.
    "effect Ask { fn ask() -> Int }\neffect Log { fn log(s: String) -> Unit }\nfn body() / {Ask, Log} -> Int { log(\"start\")\n  let a = ask()\n  log(\"got \" <> int.to_string(a))\n  a * 3 }\npub fn main() / {IO} -> Int {\n  handle {\n    handle { body() } with {\n      Ask.ask() -> { log(\"asked\")\n        let r = resume(7)\n        log(\"after resume\")\n        r + 1 }\n      return(v) -> v * 10\n    }\n  } with { Log.log(s) -> { io.println(s)\n    resume(Unit) } }\n}\n",
    // Effects (E3): a generator whose body performs an outer effect: a CPS resume inside a lambda.
    "effect Emit { fn emit(v: Int) -> Unit }\neffect Log { fn log(s: String) -> Unit }\ntype Step { Done(Int), More(Int, fn() / {Log} -> Step) }\nfn gen() / {Emit, Log} -> Int { emit(1)\n  log(\"between\")\n  emit(2)\n  log(\"end\")\n  99 }\nfn drive(s: Step, acc: Int) / {Log} -> Int {\n  match s { Done(r) -> acc + r  More(v, next) -> { log(\"emitted \" <> int.to_string(v))\n    drive(next(), acc + v) } }\n}\npub fn main() / {IO} -> Int {\n  handle {\n    let s = handle { gen() } with { Emit.emit(v) -> More(v, fn() { resume(Unit) })  return(r) -> Done(r) }\n    drive(s, 0)\n  } with { Log.log(m) -> { io.println(m)\n    resume(Unit) } }\n}\n",
    // Effects (E3): an effectful closure over strings mapped over a list (collecting often).
    "effect Ask { fn ask(s: String) -> String }\ntype List(a) { Nil, Cons(a, List(a)) }\nfn map(f: fn(String) / {Ask} -> String, xs: List(String)) / {Ask} -> List(String) {\n  match xs { Nil -> Nil  Cons(h, t) -> { let y = f(h)\n    Cons(y, map(f, t)) } }\n}\nfn join(xs: List(String)) -> String { match xs { Nil -> \".\"  Cons(h, t) -> h <> \",\" <> join(t) } }\nfn build(n: Int, acc: List(String)) -> List(String) { if n == 0 { acc } else { build(n - 1, Cons(\"w\" <> int.to_string(n), acc)) } }\npub fn main() / {IO} -> Unit {\n  let suffix = \"!\"\n  io.println(join(handle { map(fn(s) { ask(s) <> suffix }, build(30, Nil)) } with { Ask.ask(s) -> resume(s <> s) }))\n}\n",
    // Effects (E3): two nested handles, the inner one leaking, its return clause after the outer's resumes.
    "effect Ask { fn ask() -> Int }\neffect Tell { fn tell(n: Int) -> Unit }\nfn inner() / {Ask, Tell} -> Int { let a = ask()\n  tell(a)\n  let b = ask()\n  tell(b)\n  a + b }\npub fn main() / {IO} -> Int {\n  let total = handle {\n    handle { inner() } with { Ask.ask() -> resume(5)  return(v) -> v * 100 }\n  } with { Tell.tell(n) -> { io.println(\"told \" <> int.to_string(n))\n    resume(Unit) } }\n  total + 1\n}\n",
    // Effects (E3): a CPS handle's saved values read in its clause after its caller has gone (the E2 control X9, observable here).
    "effect Ask { fn ask() -> Int }\neffect Log { fn log(s: String) -> Unit }\nfn body() / {Ask, Log} -> Int { log(\"one\")\n  let a = ask()\n  log(\"two\")\n  a + ask() }\nfn run(tag: String, n: Int) / {Log} -> Int {\n  handle { body() } with { Ask.ask() -> { log(tag <> \"-\" <> int.to_string(n))\n    resume(string.length(tag <> tag)) } }\n}\npub fn main() / {IO} -> Int {\n  handle { run(\"t\" <> int.to_string(7), 3) + run(\"u\", 4) } with { Log.log(s) -> { io.println(s)\n    resume(Unit) } }\n}\n",
    // Effects (E3, refused): a resume of a leaking handle in an inner handle's return clause (the E3 review's first defect: printed `outer ret` twice).
    "effect Ask { fn ask() -> Int }\neffect Log { fn log(s: String) -> Unit }\neffect Tick { fn tick() -> Unit }\nfn body() / {Ask, Log} -> Int { log(\"start\")\n  let a = ask()\n  log(\"got \" <> int.to_string(a))\n  a * 3 }\npub fn main() / {IO} -> Int {\n  handle {\n    handle { body() } with {\n      Ask.ask() -> {\n        let r = handle { tick() } with { Tick.tick() -> { log(\"tick\")\n          resume(Unit) }  return(u) -> resume(7) }\n        log(\"after\")\n        r + 1 }\n      return(v) -> v * 10\n    }\n  } with { Log.log(s) -> { io.println(s)\n    resume(Unit) }  return(v) -> { io.println(\"outer ret \" <> int.to_string(v))\n    v + 1000 } }\n}\n",
    // Effects (E3, refused): a let-bound lambda coded direct (its row open), used at an effectful type (the E3 review's second defect: printed 10, not 105).
    "effect Ask { fn ask(n: Int) -> Int }\nfn apply(f: fn(Int) / {Ask} -> Int, n: Int) / {Ask} -> Int { let a = f(n)\n  f(a) * 2 }\npub fn main() / {IO} -> Int {\n  let g = fn(m) { m * 5 }\n  let r = handle { apply(g, 2) + g(1) } with { Ask.ask(n) -> resume(n + 100) }\n  io.println(int.to_string(r))\n  r\n}\n",
    // Effects (E3): a let-bound callee (core names it `$k`) called in a resumption's frame; the
    // back end's own continuation name clashed with it (Windows crashed on corpus c626; this one
    // segfaults on Linux too).
    "effect S { fn get() -> Int }\neffect T { fn t() -> Int }\nfn g() -> Int {\n  let f = handle { get() + t() } with {\n    S.get() -> fn(s) { let y = (resume(s))(s)\n      y * 2 + 1 }\n    return(x) -> fn(s) { x + s * 100 + 0 * t() }\n  }\n  f(5) + 1000\n}\npub fn main() / {IO} -> Int {\n  let r = handle { g() } with { T.t() -> resume(10)  return(r) -> r }\n  io.println(int.to_string(r))\n  r\n}\n",
    // Effects (E4, multi-shot): two choices, each resumed twice in a value position (the copy on resume).
    "effect multi Choose { fn choose() -> Bool }\nfn pick() / {Choose} -> Int {\n  let a = if choose() { 1 } else { 2 }\n  let b = if choose() { 10 } else { 20 }\n  a + b\n}\npub fn main() / {IO} -> Int {\n  let total = handle { pick() } with multi {\n    Choose.choose() -> resume(True) + resume(False)\n  }\n  io.println(int.to_string(total))\n  total\n}\n",
    // Effects (E4, multi-shot): a `with multi` handle leaking `Log` (a CPS handle): the copy keeps its next.
    "effect multi Choose { fn choose() -> Bool }\neffect Log { fn log(s: String) -> Unit }\nfn pick() / {Choose, Log} -> Int {\n  let a = if choose() { 1 } else { 2 }\n  log(\"a=\" <> int.to_string(a))\n  let b = if choose() { 10 } else { 20 }\n  a + b\n}\npub fn main() / {IO} -> Int {\n  let total = handle {\n    handle { pick() } with multi {\n      Choose.choose() -> { let x = resume(True)\n        let y = resume(False)\n        x * 100 + y }\n      return(v) -> v + 1\n    }\n  } with {\n    Log.log(s) -> { io.println(s)\n      resume(Unit) }\n  }\n  io.println(int.to_string(total))\n  total\n}\n",
    // Effects (E4, multi-shot): a resume inside a lambda of a multi-shot clause, run n times (all solutions).
    "effect multi Amb { fn amb(n: Int) -> Int }\ntype List(a) { Nil, Cons(a, List(a)) }\nfn len(xs: List(Int), n: Int) -> Int { match xs { Nil -> n  Cons(_, t) -> len(t, n + 1) } }\nfn append(xs: List(Int), ys: List(Int)) -> List(Int) { match xs { Nil -> ys  Cons(h, t) -> Cons(h, append(t, ys)) } }\nfn all(n: Int, k: fn(Int) / {} -> List(Int), i: Int) -> List(Int) {\n  if i == n { Nil } else { append(k(i), all(n, k, i + 1)) }\n}\nfn triples() / {Amb} -> Int {\n  let a = amb(4)\n  let b = amb(4)\n  let c = amb(4)\n  if a + b + c == 6 { a * 100 + b * 10 + c } else { 0 - 1 }\n}\nfn keep(xs: List(Int)) -> List(Int) { match xs { Nil -> Nil  Cons(h, t) -> if h < 0 { keep(t) } else { Cons(h, keep(t)) } } }\nfn show(xs: List(Int)) / {IO} -> Unit { match xs { Nil -> Unit  Cons(h, t) -> { io.println(int.to_string(h))\n  show(t) } } }\npub fn main() / {IO} -> Int {\n  let r = handle { Cons(triples(), Nil) } with multi {\n    Amb.amb(n) -> all(n, fn(i) { resume(i) }, 0)\n  }\n  let k = keep(r)\n  show(k)\n  len(k, 0)\n}\n",
    // Effects (E4, multi-shot): 4,096 paths of twelve flips: a copy of a deep chain each time.
    "effect multi Flip { fn flip() -> Bool }\nfn count(n: Int, acc: Int) / {Flip} -> Int {\n  if n == 0 { acc } else { count(n - 1, if flip() { acc + 1 } else { acc }) }\n}\npub fn main() / {IO} -> Int {\n  let r = handle { count(12, 0) } with multi {\n    Flip.flip() -> resume(True) + resume(False)\n  }\n  io.println(int.to_string(r))\n  r\n}\n",
    // Effects (E4, multi-shot): a multi-shot handle inside a one-shot one whose clause runs
    // between the two resumptions.
    "effect multi Choose { fn choose() -> Bool }\neffect Pause { fn pause(n: Int) -> Unit }\nfn inner() / {Pause} -> Int {\n  handle {\n    let a = if choose() { 1 } else { 2 }\n    pause(a)\n    let b = if choose() { 10 } else { 20 }\n    pause(b)\n    a + b\n  } with multi {\n    Choose.choose() -> resume(True) * 1000 + resume(False)\n    return(v) -> v\n  }\n}\npub fn main() / {IO} -> Int {\n  let r = handle { inner() } with {\n    Pause.pause(n) -> { io.println(\"pause \" <> int.to_string(n))\n      resume(Unit) }\n  }\n  io.println(int.to_string(r))\n  r\n}\n",
    // Main's value by the reflection table (E5, step 1): a `String` main: its literal, escaped.
    "pub fn main() -> String { \"hi \\\"there\\\"\" }\n",
    // Main's value by the reflection table (E5, step 1): a recursive type's value as main's.
    "type Shape { Circle(Int), Rect(Int, Int), Dot }\ntype Tree { Leaf, Node(Tree, Int, Tree) }\npub fn main() -> Tree { Node(Node(Leaf, 1, Leaf), 2, Leaf) }\n",
    // Main's value by the reflection table (E5, step 1): instances of parametric types, a `Float` and a `Bool` inside.
    "type Pair(a, b) { Pair(a, b) }\ntype Opt(a) { None, Some(a) }\npub fn main() -> Pair(Opt(String), List3) { Pair(Some(\"x\"), L3(Some(1.5), True)) }\ntype List3 { L3(Opt(Float), Bool) }\n",
    // Main's value by the reflection table (E5, step 1): a function as main's value: stops by name.
    "pub fn main() { fn(x) { x + 1 } }\n",
    // Main's value by the reflection table (E5, step 1): an array as main's value: stops by name.
    "pub fn main() -> Array(Int) { array.push(array.new(), 1) }\n",
    // Effect polymorphism (E5a, convention specialization): one function at a pure and at an effectful lambda.
    "effect L { fn lg(x: Int) -> Int }\nfn apply(f) { f(1) + 1 }\npub fn main() -> Int {\n  let a = apply(fn(x) { x * 7 })\n  let b = handle { apply(fn(x) { lg(x) }) } with { L.lg(x) -> resume(x + 40)  return(r) -> r }\n  a * 100 + b\n}\n",
    // Effect polymorphism (E5a, convention specialization): a recursive function specialized: its clone calls itself.
    "effect L { fn lg(x: Int) -> Int }\nfn mapl(f, n) { if n == 0 { 0 } else { f(n) + mapl(f, n - 1) } }\npub fn main() -> Int {\n  let pure = mapl(fn(x) { x }, 10)\n  let eff = handle { mapl(fn(x) { lg(x) }, 10) } with { L.lg(x) -> resume(x * 2)  return(r) -> r }\n  pure * 1000 + eff\n}\n",
    // Effect polymorphism (E5a, convention specialization): a let-bound polymorphic lambda specialized locally.
    "effect S { fn get() -> Int }\npub fn main() -> Int {\n  handle {\n    let app = fn(g) { g() + 1 }\n    let h = fn() { get() }\n    app(h) * 2 + app(fn() { 3 })\n  } with { S.get() -> resume(7)  return(r) -> r }\n}\n",
    // Effect polymorphism (E5a, convention specialization): a specialization requesting another (transitive).
    "effect L { fn lg(x: Int) -> Int }\nfn apply(f: fn(Int) -> Int) -> Int { f(1) }\nfn apply2(f: fn(Int) -> Int) -> Int { apply(f) + apply(f) * 10 }\npub fn main() -> Int {\n  let a = apply2(fn(x) { x + 1 })\n  let b = handle { apply2(fn(x) { lg(x) + 2 }) } with { L.lg(x) -> resume(x * 5)  return(r) -> r }\n  a * 1000 + b\n}\n",
    // Effect polymorphism (E5a, convention specialization): three substitutions: {L}, {M}, {L, M}.
    "effect L { fn lg(x: Int) -> Int }\neffect M { fn mm(x: Int) -> Int }\nfn apply(f: fn(Int) -> Int) -> Int { f(2) + 1 }\npub fn main() -> Int {\n  let a = handle { apply(fn(x) { lg(x) }) } with { L.lg(x) -> resume(x * 5)  return(r) -> r }\n  let b = handle { apply(fn(x) { mm(x) }) } with { M.mm(x) -> resume(x * 7)  return(r) -> r }\n  let c = handle {\n    handle { apply(fn(x) { mm(x) + lg(x) }) } with { M.mm(x) -> resume(x * 7)  return(r) -> r }\n  } with { L.lg(x) -> resume(x * 100)  return(r) -> r }\n  a * 10000 + b * 100 + c\n}\n",
    // Effect polymorphism (E5a, convention specialization): a handle inside a specialized function leaking a user effect.
    "effect E { fn e() -> Int }\neffect L { fn lg(x: Int) -> Int }\nfn guard(f) { handle { f() } with { E.e() -> resume(5)  return(r) -> r + 1 } }\npub fn main() -> Int {\n  let a = guard(fn() { e() * 2 })\n  let b = handle { guard(fn() { e() + lg(4) }) } with { L.lg(x) -> resume(x * 10)  return(r) -> r }\n  a * 1000 + b\n}\n",
    // Effect polymorphism (E5a, convention specialization): a local clone bound before the original (the outer `x` captured).
    "effect S { fn get() -> Int }\npub fn main() -> Int {\n  let x = 10\n  let x = fn(g) { g() + x }\n  handle { x(fn() { get() }) } with { S.get() -> resume(7)  return(r) -> r }\n}\n",
    // Effect polymorphism (E5a, convention specialization): two one-label substitutions, a handle inside each clone.
    "effect E { fn e() -> Int }\neffect L { fn lg(x: Int) -> Int }\nfn guard(f) { handle { f() } with { E.e() -> resume(5)  return(r) -> r + 1 } }\npub fn main() -> Int {\n  let a = guard(fn() { e() * 2 })\n  let b = handle { guard(fn() { lg(4) }) } with { L.lg(x) -> resume(x * 10)  return(r) -> r }\n  a * 1000 + b\n}\n",
    // Upcasts (E5a, the adapter): a pure closure joined with an effectful one by an `if`: adapted.
    "effect T { fn t() -> Int }\nfn pick(c) {\n  let f = fn(x) { x + 1 }\n  let g = if c { f } else { fn(x) { t() + x } }\n  g(10)\n}\npub fn main() -> Int { handle { pick(True) + pick(False) } with { T.t() -> resume(2)  return(r) -> r } }\n",
    // Upcasts (E5a, the adapter): a returned closure's type upcast: the result adapted.
    "effect T { fn t() -> Int }\nfn h(c) {\n  let f = fn() { fn(x) { x + 1 } }\n  let g = if c { f } else { fn() { fn(x) { t() + x } } }\n  let k = g()\n  k(1) * 3\n}\npub fn main() -> Int { handle { h(True) + h(False) * 100 } with { T.t() -> resume(10)  return(r) -> r } }\n",
    // Upcasts (E5a, the adapter): pure and effectful closures in one list literal.
    "effect T { fn t() -> Int }\ntype L(a) { N, C(a, L(a)) }\nfn run(xs: L(fn(Int) / {T} -> Int), acc: Int) / {T} -> Int { match xs { N -> acc  C(f, rest) -> run(rest, acc + f(acc)) } }\npub fn main() -> Int {\n  let pure = fn(x) { x + 1 }\n  let fs = C(pure, C(fn(x) { t() * x }, C(pure, N)))\n  handle { run(fs, 1) } with { T.t() -> resume(3)  return(r) -> r }\n}\n",
    // Upcasts (E5a, the adapter): a callee whose result is upcast: the call keeps its convention.
    "effect T { fn t() -> Int }\nfn h(c) {\n  let f = fn() { fn(x) { x + 1 } }\n  let k = if c { f() } else { fn(x) { t() + x } }\n  k(10)\n}\npub fn main() -> Int { handle { h(True) * 100 + h(False) } with { T.t() -> resume(5)  return(r) -> r } }\n",
    // Upcasts (E5a, the adapter): a row-polymorphic function returning closures in data (specialized, not adapted).
    "effect T { fn t() -> Int }\ntype L(a) { N, C(a, L(a)) }\nfn run(xs: L(fn(Int) / {T} -> Int), acc: Int) / {T} -> Int { match xs { N -> acc  C(f, rest) -> run(rest, acc + f(acc)) } }\nfn pures(n: Int) -> L(fn(Int) -> Int) { if n == 0 { N } else { C(fn(x) { x * 2 }, pures(n - 1)) } }\npub fn main() -> Int {\n  let fs = pures(3)\n  let a = handle { run(fs, 1) } with { T.t() -> resume(3)  return(r) -> r }\n  let b = handle { run(C(fn(x) { t() }, fs), 1) } with { T.t() -> resume(3)  return(r) -> r }\n  a * 1000 + b\n}\n",
    // Upcasts (E5a, the adapter): a list of pure closures rebuilt by `$coerce`.
    "effect E { fn e() -> Int }\ntype Option(a) { None, Some(a) }\ntype L(a) { Nil, Cons(a, L(a)) }\nfn sum(xs: L(fn() / {E} -> Int)) / {E} -> Int { match xs { Nil -> e()  Cons(k, r) -> k() + 10 * sum(r) } }\npub fn main() -> Int {\n  let mk = fn() { Cons(fn() { 1 }, Cons(fn() { 20 }, Nil)) }\n  handle { sum(mk()) } with { E.e() -> resume(3) }\n}\n",
    // Upcasts (E5a, the adapter): nested data rebuilt, printing before the upcast kept in place.
    "effect E { fn e() -> Int }\ntype Option(a) { None, Some(a) }\ntype Box(a) { Box(Option(a), Option(a)) }\nfn run(b: Box(fn() / {E} -> Int)) / {E} -> Int {\n  match b { Box(Some(k), None) -> k() * e()  Box(_, _) -> 0 }\n}\npub fn main() -> Int {\n  let mk = fn() { io.println(\"made\")\n    Box(Some(fn() { 7 }), None) }\n  handle { run(mk()) } with { E.e() -> resume(6) }\n}\n",
    // Local let-polymorphism (a lambda cloned per use type): a local generic lambda used through another at two conventions.
    "effect L { fn lg(x: Int) -> Int }\npub fn main() -> Int {\n  let f = fn(g) { g(1) }\n  let h = fn(g) { f(g) * 10 }\n  let a = h(fn(y) { y + 1 })\n  let b = handle { h(fn(y) { lg(y) }) } with { L.lg(q) -> resume(q + 7)  return(r) -> r }\n  a * 1000 + b\n}\n",
    // Local let-polymorphism (a lambda cloned per use type): one local generic called at two types inside another local generic.
    "effect L { fn lg(x: Int) -> Int }\npub fn main() -> Int {\n  let f = fn(g) { g(1) }\n  let h = fn(g) { f(g) + f(fn(y) { y * 100 }) }\n  let a = h(fn(y) { y + 1 })\n  let b = handle { h(fn(y) { lg(y) }) } with { L.lg(q) -> resume(q + 7)  return(r) -> r }\n  a * 1000 + b\n}\n",
    // Local let-polymorphism (a lambda cloned per use type): a shadowing local generic inside a handle: its uses are not the outer one's.
    "effect L { fn lg(x: Int) -> Int }\npub fn main() -> Int {\n  let f = fn(g) { g(1) }\n  let r = handle { let f = fn(g) { g(2) * 100 }\n    f(fn(y) { lg(y) }) } with { L.lg(q) -> resume(q + 7)  return(r) -> r }\n  r + handle { f(fn(y) { lg(y) }) } with { L.lg(q) -> resume(q + 3)  return(r) -> r }\n}\n",
    // Local let-polymorphism (a lambda cloned per use type): a local generic inside a recursive function specialized by convention.
    "effect L { fn lg(x: Int) -> Int }\nfn go(f, n) {\n  let step = fn(g, m) { g(m) * 2 }\n  if n == 0 { 0 } else { step(f, n) + go(f, n - 1) }\n}\npub fn main() -> Int {\n  let a = go(fn(x) { x }, 4)\n  let b = handle { go(fn(x) { lg(x) }, 4) } with { L.lg(q) -> resume(q * 100)  return(r) -> r }\n  a * 100000 + b\n}\n",
    // Local let-polymorphism (a lambda cloned per use type): local generics nested three deep, each instantiated at its own type.
    "type T(a, b, c) { T(a, b, c) }\npub fn main() -> Int {\n  let outer = fn(a) {\n    let inner = fn(b) { let three = fn(c) { T(a, b, c) }  three }\n    inner\n  }\n  let t = outer(1)(\"x\")(True)\n  match t { T(x, _, _) -> x }\n}\n",
    // Local let-polymorphism (a lambda cloned per use type): a local generic closing over a generic function's parameter.
    "type P(a, b) { P(a, b) }\nfn keep(x: a) -> a {\n  let g = fn() { x }\n  let both = fn(y) { P(g(), y) }\n  match both(1) { P(z, _) -> z }\n}\npub fn main() -> Int { keep(7) }\n",
    // Local let-polymorphism (a lambda cloned per use type): an alias of a local generic, eta-expanded.
    "effect L { fn lg(x: Int) -> Int }\npub fn main() -> Int {\n  let f = fn(g) { g(1) }\n  let f2 = f\n  handle { f2(fn(y) { lg(y) }) } with { L.lg(q) -> resume(q + 7)  return(r) -> r }\n}\n",
    // Local let-polymorphism (a lambda cloned per use type): an alias of a local generic used at two conventions, the original used too.
    "effect L { fn lg(x: Int) -> Int }\npub fn main() -> Int {\n  let f = fn(g) { g(1) }\n  let f2 = f\n  let a = f2(fn(y) { y + 1 })\n  let b = handle { f2(fn(y) { lg(y) }) } with { L.lg(q) -> resume(q + 7)  return(r) -> r }\n  let c = f(fn(y) { y * 3 })\n  a * 10000 + b * 100 + c\n}\n",
    // `with any` (E5b): op.show and op.decode in one clause.
    "effect A { fn ask(n: Int) -> Int }\npub fn main() -> Int {\n  handle { ask(1) + ask(2) } with any {\n    op(o) -> { io.println(op.show(o))  resume(op.decode(o, \"5\")) }\n    return(x) -> x\n  }\n}\n",
    // `with any` (E5b): op.name, op.show, op.encode and `==` over two effects, a Float and an escaped String.
    "effect A { fn ask(n: Int, s: String) -> Bool }\neffect B { fn put(x: Float) -> Unit }\nfn log(body) {\n  handle { body() } with any {\n    op(o) -> { io.println(op.name(o) <> \" \" <> op.show(o))  let v = op.perform(o)  io.println(op.encode(o, v))  if o == o { resume(v) } else { resume(v) } }\n    return(x) -> x\n  }\n}\npub fn main() -> Int {\n  handle {\n    handle { log(fn() { put(1.5)  if ask(3, \"q\\n\") { 1 } else { 2 } }) } with { A.ask(n, s) -> resume(n > 2) }\n  } with { B.put(x) -> resume(Unit) }\n}\n",
    // `with any` (E5b): a generic function at the answer type, cloned per answer (R1).
    "effect A { fn ask(n: Int) -> Int }\neffect B { fn say(s: String) -> String }\nfn id(x) { x }\nfn twice(f, x) { f(f(x)) }\npub fn main() -> Int {\n  handle {\n    handle {\n      handle { string.length(say(\"hi\")) + ask(2) } with any { op(o) -> resume(id(op.perform(o))) }\n    } with { A.ask(n) -> resume(n * 10) }\n  } with { B.say(s) -> resume(s <> \"!\") }\n}\n",
    // `with any` (E5b): functions taking the operation, cloned per operation (R1), two arguments shown.
    "effect A { fn ask(n: Int) -> Int }\neffect B { fn say(s: String, k: Int) -> String }\nfn describe(o) { op.name(o) <> \" \" <> op.show(o) }\nfn same(o) { o == o }\npub fn main() -> Int {\n  handle {\n    handle {\n      handle { string.length(say(\"hi\", 3)) + ask(2) } with any { op(o) -> { io.println(describe(o))  if same(o) { resume(op.perform(o)) } else { resume(op.perform(o)) } } }\n    } with { A.ask(n) -> resume(n * 10) }\n  } with { B.say(s, k) -> resume(s <> \"!\") }\n}\n",
    // `with any` (E5b): one function taking two operations of one answer type: a clone each.
    "effect A { fn ask(n: Int) -> Int  fn count() -> Int }\nfn describe(o) { op.name(o) }\npub fn main() -> Int {\n  handle {\n    handle { ask(5) + count() } with any { op(o) -> { io.println(describe(o))  resume(op.perform(o)) } }\n  } with { A.ask(n) -> resume(n * 2)  A.count() -> resume(100) }\n}\n",
    // `with any` (E5b): `!=` on an operation, data arguments shown, a Float answer encoded.
    "type Shape { Dot, Box(Int, Int) }\ntype L { E, C(Shape, L) }\neffect D { fn draw(s: L, t: String) -> Bool  fn scale(x: Float) -> Float }\npub fn main() -> Int {\n  handle {\n    handle { if draw(C(Box(1, 2), C(Dot, E)), \"a\\\"b\") { float.truncate(scale(0.5)) } else { 2 } } with any {\n      op(o) -> { io.println(op.show(o))  if o != o { resume(op.perform(o)) } else { let v = op.perform(o)  io.println(op.encode(o, v))  resume(v) } }\n    }\n  } with { D.draw(s, t) -> resume(t == \"a\\\"b\")  D.scale(x) -> resume(x *. 7.0) }\n}\n",
    // `with any` (E5b): op.decode refusing a literal of the wrong type.
    "type Shape { Dot, Box(Int, Int) }\neffect S { fn shape() -> Shape }\npub fn main() -> Int {\n  handle { match shape() { Box(a, b) -> a * b  Dot -> 0 } } with any { op(o) -> resume(op.decode(o, \"Box(2, \\\"x\\\")\")) }\n}\n",
    // `with any` (E5b): a multi-declared effect resumed twice through a one-shot `with any`.
    "effect multi Pick { fn pick() -> Bool }\nfn all(body) {\n  handle { body() } with any { op(o) -> { io.println(op.show(o))  resume(op.decode(o, \"True\")) + resume(op.decode(o, \"False\")) } }\n}\npub fn main() -> Int { all(fn() { if pick() { if pick() { 1 } else { 10 } } else { 100 } }) }\n",
    // `with any` (E5b): op.decode at an effect parameter fails by name.
    "effect Hold(s) { fn peek() -> s }\npub fn main() -> Int {\n  handle { peek() + 1 } with any { op(o) -> resume(op.decode(o, \"4\")) }\n}\n",
    // `with any` (E5b): two effects in one expanded handle, the clause a lambda (a function per operation).
    "type Log { End, Ent(String, String, Log) }\neffect Dice { fn roll(s: Int) -> Int }\neffect Shop { fn price(item: String) -> Int }\nfn answer(o, a) { op.decode(o, a) }\nfn replay(body, log) {\nlet run = handle { body() } with any {\nop(o) -> fn(l) {\nmatch l {\nEnt(q, a, rest) -> resume(answer(o, a))(rest)\nEnd -> 0 - 2\n}\n}\nreturn(x) -> fn(l) { x }\n}\nrun(log)\n}\npub fn main() -> Int {\nreplay(fn() { roll(6) + price(\"t\") }, Ent(\"Dice.roll(6)\", \"4\", Ent(\"Shop.price(\\\"t\\\")\", \"30\", End)))\n}\n",
    // `with any` (E5b): an operation type made at a rigid answer type, made again (F3).
    "effect Hold(s) { fn peek() -> s }\neffect W { fn roll(s: Int) -> Int  fn now() -> Int }\nfn spy(body) { handle { body() } with any { op(b) -> { io.println(\"spy \" <> op.name(b) <> \" \" <> op.show(b))  resume(op.perform(b)) } } }\nfn rec(body) { handle { body() } with any { op(o) -> {\nlet v = handle { spy(fn() { peek() }) } with { Hold.peek() -> resume(op.perform(o)) }\nresume(v) } } }\npub fn main() -> Int { handle { rec(fn() { roll(6) + now() }) } with { W.roll(s) -> resume(s)  W.now() -> resume(7) } }\n",
    // `with any` (E5b): op.decode building instances no source constructs.
    "type Opt(a) { No, Yes(a) }\ntype L(a) { Nil, Cons(a, L(a)) }\ntype P(a, b) { P(a, b) }\neffect E { fn e() -> P(Opt(Int), L(String)) }\nfn replay(body) { handle { body() } with any { op(o) -> resume(op.decode(o, \"P(Yes(4), Cons(\\\"x\\\", Nil))\")) } }\npub fn main() -> Int { match replay(fn() { e() }) { P(Yes(n), Cons(s, Nil)) -> n + string.length(s)  _ -> 0 } }\n",
    // `with any` (E5b): F3 with fields: the operation type at the answer declared.
    "effect Hold(s) { fn put(x: s, y: s) -> Unit  fn peek() -> s }\neffect W { fn word(n: Int) -> String }\nfn spy(body) { handle { body() } with any { op(b) -> { io.println(\"spy \" <> op.show(b))  resume(op.perform(b)) } } }\nfn rec(body) { handle { body() } with any { op(o) -> {\n  let v = op.perform(o)\n  handle { spy(fn() { put(v, v)  peek() }) } with { Hold.put(x, y) -> resume(Unit)  Hold.peek() -> resume(v) }\n  resume(v) } } }\npub fn main() -> Int { string.length(handle { rec(fn() { word(6) <> word(3) }) } with { W.word(n) -> resume(int.to_string(n * 1000)) }) }\n",
];
