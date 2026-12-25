// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// What language.js reads from programs:  node editors/vscode/test.js [<elya>]
// With a compiler, also what it says of them.
const assert = require("assert");
const fs = require("fs");
const os = require("os");
const path = require("path");
const cp = require("child_process");
const L = require("./language.js");
const root = path.join(__dirname, "..", "..");
const std = path.join(root, "std");
let n = 0;
const is = (a, b, why) => { n++; assert.deepStrictEqual(a, b, why); };

const src = `import elya/math
import elya/draw / {Draw}
import sub/part as p

// Twice a number.
// Really.
fn twice(n: Int) -> Int { n * 2 } // not { this
type Shape(a) { Circle(Float), Two(fn(a) -> Int, List(a)), None }
effect multi Ask {
  // The next one.
  fn ask(what: String) -> Int
  fn tell(x: Int) -> Unit
}
pub fn each(xs: Array(Int), f: fn(Int) / {IO} -> Unit) / {IO} -> Unit where Eq(a) {
  let s = "a { \\" ( brace"
  match Circle(1.0) { Circle(r) -> f(1)  None -> Unit }
  let k = twice(3, 4)
  f(k)
}
class Shown(a) { fn shown(x: a) -> String }
instance Shown(Int) { fn shown(x) { int.to_string(x) } }
const LIMIT = 10
fn half(`;
const r = L.read(src);
is(r.imports.map((i) => [i.path, i.name, i.grants]), [["elya/math", "math", null], ["elya/draw", "draw", ["Draw"]], ["sub/part", "p", null]]);
is(r.symbols.map((s) => s.kind + " " + s.name), ["fn twice", "type Shape", "effect Ask", "fn each", "class Shown", "instance Shown(Int)", "const LIMIT", "fn half"]);
is(r.symbols[0].doc, "Twice a number.\nReally.");
is(r.symbols[0].head, "fn twice(n: Int) -> Int");
is(r.symbols[1].members.map((m) => m.head), ["Circle(Float)", "Two(fn(a) -> Int, List(a))", "None"]);
is(r.symbols[2].members.map((m) => [m.name, m.head, m.doc]), [["ask", "fn ask(what: String) -> Int", "The next one."], ["tell", "fn tell(x: Int) -> Unit", ""]]);
is(r.symbols[3].head, "pub fn each(xs: Array(Int), f: fn(Int) / {IO} -> Unit) / {IO} -> Unit where Eq(a)");
is(r.symbols[3].params.map((p) => p.type), ["Array(Int)", "fn(Int) / {IO} -> Unit"]);
is(src.slice(r.symbols[3].end - 5, r.symbols[3].end), "f(k)\n}".slice(-5));

const at = (s, k = 0) => { let i = -1; for (let j = 0; j <= k; j++) i = src.indexOf(s, i + 1); return i; };
is(L.locals(r, at("f(k)")).map((x) => x.name + ":" + x.kind), ["k:let", "r:pattern", "s:let", "f:parameter", "xs:parameter"]);
const files = new L.Files(std);
const mean = (i, dir) => { const m = L.meaning(files, r, dir || root, L.wordAt(src, i)); return m && [m.kind, m.name]; };
is(mean(at("k)", 0)), ["let", "k"]);
is(mean(at("twice(3")), ["fn", "twice"]);
is(mean(at("Circle(1.0)")), ["constructor", "Circle"]);
is(mean(at("to_string(x)")), ["builtin", "int.to_string"]);
is(L.callAt(r, at("4)")), { word: "twice", at: at("twice(3"), end: at("(3"), of: null, argument: 1, open: at("(3") });
is(L.callAt(r, at("n: Int) -> Int {")), null, "a declaration is no call");
is(L.typeParams("fn(Int, fn(Int) / {e} -> a) -> Array(a)").map((p) => p.label), ["Int", "fn(Int) / {e} -> a"]);

// The library: every module is read, and all it has to give has a type.
// Packages: a project's own files first; a package sees its own, then other packages, never the project's.
{
  const at = fs.mkdtempSync(path.join(os.tmpdir(), "elya-packages-"));
  const put = (p, t) => { fs.mkdirSync(path.dirname(path.join(at, p)), { recursive: true }); fs.writeFileSync(path.join(at, p), t); };
  put("app/elya.toml", ""); put("app/src/json.elya", ""); put("app/src/area.elya", "");
  put("app/.elya/packages/shapes/shapes.elya", ""); put("app/.elya/packages/shapes/area.elya", ""); put("app/.elya/packages/json/json.elya", "");
  put("app/.elya/packages/near.path", "../near\n"); put("near/near.elya", "pub fn f() -> Int { 1 }");
  const f = new L.Files(std);
  const src = path.join(at, "app", "src"), pk = path.join(at, "app", ".elya", "packages");
  const from = (d, m) => path.relative(at, f.where(m, d)).split(path.sep).join("/");
  is(Object.keys(f.packages(src)), ["json", "near", "shapes"]);
  is(from(src, "shapes"), "app/.elya/packages/shapes/shapes.elya");
  is(from(src, "shapes/area"), "app/.elya/packages/shapes/area.elya");
  is(from(src, "area"), "app/src/area.elya");
  is(from(src, "json"), "app/src/json.elya");
  is(from(src, "nope"), "app/src/nope.elya");
  is(from(src, "near"), "near/near.elya");
  is(from(path.join(pk, "shapes"), "area"), "app/.elya/packages/shapes/area.elya");
  is(from(path.join(pk, "shapes"), "shapes/area"), "app/.elya/packages/shapes/area.elya");
  is(from(path.join(pk, "shapes"), "json"), "app/.elya/packages/json/json.elya");
  fs.rmSync(at, { recursive: true, force: true });
}
for (const m of files.library()) {
  const f = files.module("elya/" + m, root);
  const pubs = (f.text.match(/^pub fn /gm) || []).length;
  is(f.symbols.filter((s) => s.pub && s.kind === "fn").length, pubs, m);
  for (const s of f.symbols) if (s.kind === "fn") { n++; assert(/^[^{]*(?:\/ \{[^}]*\}[^{]*)*$/.test(s.head.replace(/\([^]*\)/, "()")), m + ": " + s.head); }
  assert(L.DATA.grants[m] !== undefined, "builtins.json does not know elya/" + m + ": run tools/builtins.js");
}
is(L.importOf("elya/mesh", []), ["import elya/draw / {Draw}", "import elya/mesh / {Draw}"]);
is(L.importOf("elya/mesh", ["elya/draw"]), ["import elya/mesh / {Draw}"]);
is(L.importOf("elya/math", []), ["import elya/math"]);
// `input` needs no import, unless the file has an `input` of its own.
{
  const t = 'pub fn main() {\n  let a = input("A?")\n  let b = input.whole("B?")\n}\n';
  const q = L.read(t);
  is([q.imports.length, q.known.map((x) => x.path)], [0, ["elya/input"]]);
  const of = (s, r2) => { const m = L.meaning(files, r2, root, L.wordAt(r2.text, r2.text.indexOf(s))); return m && m.name; };
  is([of("input(", q), of("whole(", q)], ["line", "whole"]);
  const own = L.read("fn input(s: String) -> String { s }\npub fn main() { io.println(input(\"x\")) }\n");
  is([own.known.length, of("input(\"", own)], [0, "input"]);
  is(L.read("// input.\npub fn main() { io.println(\"input(\") }\n").known.length, 0);
}

// Places are bytes there and UTF-16 here.
const odd = 'pub fn main() { io.println("é😀") io.println(1) }\n';
const b = (s) => Buffer.byteLength(odd.slice(0, odd.indexOf(s)), "utf8");
const w = L.report(`type 0 3 X\nerror E0400 ${b("1)")} ${b("1)") + 1} "a \\"b\\""\n  label ${b("1)")} ${b("1)") + 1} "here"\n  help "do"\nerror E1 9999 10000 "far"\n`, odd);
is([w.wrong.length, w.wrong[0].at, w.wrong[0].text, w.wrong[0].labels[0].text, w.wrong[0].help, w.elsewhere], [1, odd.indexOf("1)"), 'a "b"', "here", "do", true]);

const elya = process.argv[2];
if (elya) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "elya-editor-test-"));
  const run = (text) => { const p = path.join(dir, "t.elya"); fs.writeFileSync(p, text); return L.report(cp.spawnSync(elya, ["check", "--dump-full", p], { encoding: "utf8", maxBuffer: 1 << 28 }).stdout, text); };
  const good = "import elya/math\npub fn main() {\n  let x = math.hypot(3.0, 4.0)\n  io.println(float.to_string(x))\n}\n";
  const g = run(good);
  is(g.wrong, []);
  const q = good.indexOf("math.hypot");
  is(L.typeOf(g.types, q, q + 10), "fn(Float, Float) -> Float");
  is(run(good.replace("(x)", "(1)")).wrong[0].code, "E0400");
  // The quick fixes read these words.
  assert(/^unknown builtin `math\.hypot`$/.test(run(good.replace("import elya/math\n", "")).wrong[0].text));
  assert(/can perform `Draw`/.test(run("import elya/draw / {Draw}\nimport elya/mesh\npub fn main() { Unit }\n").wrong[0].text));
  assert(/^unresolved name `Rgb`$/.test(run("pub fn main() { let c = Rgb(1.0, 0.0, 0.0)  Unit }\n").wrong[0].text));
  is(run('pub fn main() {\n  let a = input("A?")\n}\n').wrong, []);
  is(run('pub fn main() {\n  a = 1\n  io.println(int.to_string(a))\n}\n').wrong.map((e) => e.code), ["E0104"]);

  // Every import that is offered is right.
  for (const m of files.library()) { const x = run(L.importOf("elya/" + m, []).join("\n") + "\npub fn main() { Unit }\n"); is(x.wrong.map((e) => e.text), [], "import elya/" + m); }
  fs.rmSync(dir, { recursive: true });
}
console.log("editor: " + n + " checks, all right");
