// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// debugger.js with a real program, this being the editor:  node editors/vscode/debugger.test.js <elya>
const assert = require("assert");
const cp = require("child_process");
const fs = require("fs");
const os = require("os");
const path = require("path");
const { Session } = require("./debugger.js");
const elya = path.resolve(process.argv[2]);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), "elya debug "));
const file = path.join(dir, "a b.elya");
fs.writeFileSync(path.join(dir, "part.elya"), "pub fn twice(n: Int) -> Int {\n  let d = n + n\n  d\n}\n");
fs.writeFileSync(file, `import part
type List(a) { Nil, Cons(a, List(a)) }
fn sum(xs: List(Int), acc: Int) -> Int {
  match xs {
    Nil -> acc
    Cons(x, rest) -> {
      let next = acc + x
      sum(rest, next)
    }
  }
}
pub fn main() {
  let xs = Cons(1, Cons(2, Nil))
  let word = "a\\tb"
  io.println(int.to_string(part.twice(sum(xs, 0))))
  // nothing
  spin(0)
  let a = array.push(array.new(), 3)
  io.println(int.to_string(array.get(a, 1)))
}
fn spin(n: Int) -> Unit {
  if n == 60000000 { Unit } else { spin(n + 1) }
}
`);
let child, out = "", seq = 1;
const owed = new Map(), events = [], wanted = [];
const s = new Session((m) => {
  if (m.type === "response") { owed.get(m.request_seq)(m); return; }
  if (m.type === "request") {
    assert.strictEqual(m.command, "runInTerminal");
    child = cp.spawn(m.arguments.args[0], m.arguments.args.slice(1), { cwd: m.arguments.cwd, env: { ...process.env, ...m.arguments.env } });
    child.stdout.on("data", (d) => (out += d)); child.stderr.on("data", (d) => (out += d));
    s.handle({ type: "response", request_seq: m.seq, success: true, body: {} });
    return;
  }
  const i = wanted.findIndex((w) => w.name === m.event);
  if (i >= 0) wanted.splice(i, 1)[0].done(m.body); else events.push(m);
}, async (a) => ({ command: [elya, "debug", path.basename(a.program)], cwd: dir }));
const ask = (command, args) => new Promise((done) => { const q = seq++; owed.set(q, done); s.handle({ type: "request", seq: q, command, arguments: args }); });
const good = async (c, a) => { const r = await ask(c, a); assert(r.success, c + ": " + r.message); return r.body; };
const event = (name) => { const i = events.findIndex((e) => e.event === name); if (i >= 0) return Promise.resolve(events.splice(i, 1)[0].body); return new Promise((done) => wanted.push({ name, done })); };
const where = async () => (await good("stackTrace", { threadId: 1 })).stackFrames.map((f) => `${f.name} ${f.source.name}:${f.line}`);
const names = async () => { const r = (await good("scopes", { frameId: 1 })).scopes[0].variablesReference; return (await good("variables", { variablesReference: r })).variables.map((v) => `${v.name}=${v.value}`); };
let n = 0;
const is = (a, b) => { n++; assert.deepStrictEqual(a, b); };
(async () => {
  setTimeout(() => { console.log("nothing for too long; the program said:\n" + out); process.exit(1); }, 200000).unref();
  await good("initialize", {});
  await good("launch", { program: file });
  await event("initialized");
  is((await good("setBreakpoints", { source: { path: file }, breakpoints: [{ line: 7 }, { line: 16 }, { line: 99 }] })).breakpoints.map((b) => [b.verified, b.line]), [[true, 7], [true, 17], [false, 99]]);
  is((await good("setBreakpoints", { source: { path: path.join(dir, "other.elya") }, breakpoints: [{ line: 1 }] })).breakpoints[0].verified, false);
  await good("configurationDone", {});
  is((await event("stopped")).reason, "breakpoint");
  is(await where(), ["sum a b.elya:7", "main a b.elya:15"]);
  is(await names(), ["xs=Cons(1, Cons(2, Nil))", "acc=0", "x=1", "rest=Cons(2, Nil)"]);
  is((await good("evaluate", { expression: "x", frameId: 1, context: "hover" })).result, "1");
  is((await ask("evaluate", { expression: "x + 1", frameId: 1 })).success, false);
  await good("next", { threadId: 1 }); await event("stopped");
  is(await where(), ["sum a b.elya:8", "main a b.elya:15"]);
  is((await good("setBreakpoints", { source: { path: file }, breakpoints: [{ line: 17 }] })).breakpoints.length, 1);
  await good("stepOut", { threadId: 1 }); await event("stopped");
  is(await where(), ["main a b.elya:17"]);
  is((await names()).pop(), 'word="a\\tb"');
  await good("next", { threadId: 1 });
  setTimeout(() => ask("pause", { threadId: 1 }), 150);
  is((await event("stopped")).reason, "pause");
  is((await where())[0], "spin a b.elya:22");
  await good("setBreakpoints", { source: { path: file }, breakpoints: [] });
  await good("continue", { threadId: 1 });
  const e = await event("stopped");
  is([e.reason, e.text], ["exception", "elya: array index 1 out of range (the array has 1)"]);
  is(await where(), ["main a b.elya:19"]);
  await good("continue", { threadId: 1 });
  is((await event("exited")).exitCode, 1);
  await event("terminated");
  is(out.includes("6\n"), true);
  fs.rmSync(dir, { recursive: true, force: true });
  console.log(`debugger: ${n} checks, all right`);
  process.exit(0);
})().catch((e) => { console.log(e); console.log("the program said:\n" + out); if (child) child.kill(); process.exit(1); });
