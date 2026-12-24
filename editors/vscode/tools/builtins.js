// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// Writes ../builtins.json: what the language has without an import (`float.sqrt`), with
// its type, as the compiler gives it in the programs of tests/golden, and the effects each
// module of the library is imported with.
//   node editors/vscode/tools/builtins.js <elya>
const fs = require("fs");
const os = require("os");
const path = require("path");
const cp = require("child_process");
const { help, hidden } = require("./help.js");
const root = path.join(__dirname, "..", "..", "..");
const elya = process.argv[2] || "elya";
const resolver = fs.readFileSync(path.join(root, "selfhost/resolve.elya"), "utf8");
const names = new Set([...resolver.matchAll(/"([a-z][a-z0-9]*\.[a-z_0-9]+)"/g)].map((m) => m[1]).filter((n) => !n.endsWith(".elya") && !hidden.test(n)));

function dump(file) {
  const r = cp.spawnSync(elya, ["check", "--dump-full", file], { encoding: "utf8", maxBuffer: 1 << 28, timeout: 60000 });
  return r.stdout || "";
}
const seen = {};
// Of several types that one name had, the most general one we saw: the most lower-case names.
const general = (t) => (t.match(/\b[a-z]\b/g) || []).length * 100 - t.length;
function learn(file) {
  const src = fs.readFileSync(file);
  for (const m of dump(file).matchAll(/^type (\d+) (\d+) (.*)$/gm)) {
    if (+m[2] > src.length) continue;
    const name = src.subarray(+m[1], +m[2]).toString("utf8");
    if (names.has(name) && m[3].startsWith("fn") && (!seen[name] || general(m[3]) > general(seen[name]))) seen[name] = m[3];
  }
}
const dirs = ["tests/golden/elya-only", "tests/golden", "examples"];
for (const d of dirs) {
  for (const f of fs.readdirSync(path.join(root, d)).filter((x) => x.endsWith(".elya"))) {
    const p = path.join(root, d, f);
    const text = fs.readFileSync(p, "utf8");
    if ([...text.matchAll(/\b[a-z][a-z0-9]*\.[a-z_0-9]+/g)].some((m) => names.has(m[0]) && !seen[m[0]])) learn(p);
  }
}
const grants = {};
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "elya-builtins-"));
for (const f of fs.readdirSync(path.join(root, "std")).filter((x) => x.endsWith(".elya"))) {
  const mod = f.slice(0, -5);
  const p = path.join(tmp, "g.elya");
  const got = [];
  for (let i = 0; i < 8; i++) {
    fs.writeFileSync(p, "import elya/" + mod + (got.length ? " / {" + got.join(", ") + "}" : "") + "\npub fn main() { Unit }\n");
    const more = [...dump(p).matchAll(/can perform `(\w+)`, which this import/g)].map((m) => m[1]).filter((x) => !got.includes(x));
    if (!more.length) break;
    got.push(...more);
  }
  // An effect that the module itself has is for the program to perform.
  for (const m of fs.readFileSync(path.join(root, "std", f), "utf8").matchAll(/^(?:pub )?effect (?:multi )?(\w+)/gm)) if (!got.includes(m[1])) got.push(m[1]);
  grants[mod] = got;
}
fs.rmSync(tmp, { recursive: true });
const out = {};
for (const n of [...names].sort()) out[n] = [(help[n] && help[n][0]) || seen[n] || "", (help[n] && help[n][1]) || ""];
fs.writeFileSync(path.join(__dirname, "..", "builtins.json"), JSON.stringify({ builtins: out, grants }, null, 1) + "\n");
console.log(Object.keys(out).length + " builtins, without a type: " + Object.keys(out).filter((n) => !out[n][0]).join(" "));
