// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// What the extension knows of a program from its text: what it declares, what it imports,
// what a name means where it stands. It works on programs that are being typed, so it reads by
// eye and never fails; whether a program is right is the compiler's to say. Nothing of VS Code
// is in here, so that it can be tested with node alone (test.js).
const fs = require("fs");
const path = require("path");
const DATA = require("./builtins.json");

const KEYWORDS = ("borrow class const effect else extern fn forall handle if import instance let linear match multi must " +
  "pub resume return type unit where with True False Unit").split(" ");
const TYPES = "Int Float String Bool Unit Array Frozen Buffer Vector Columns Float32 Float16 BFloat16 Float128".split(" ");

// The text with every remark and what is inside quotes as spaces: the same places, nothing to trip over.
function bare(text) {
  return text.replace(/\/\/[^\n]*|"(?:\\.|[^"\\\n])*"?/g, (m) => (m[0] === "/" ? " ".repeat(m.length) : '"' + " ".repeat(Math.max(0, m.length - 2)) + (m.length > 1 ? '"' : "")));
}
const OPEN = { "(": ")", "[": "]", "{": "}" };
// The place after the bracket that closes the one at `i`, or the end.
function after(b, i) {
  let deep = 0;
  for (; i < b.length; i++) {
    if (OPEN[b[i]]) deep++;
    else if (b[i] === ")" || b[i] === "]" || b[i] === "}") { if (--deep === 0) return i + 1; }
  }
  return b.length;
}
// The remark right above the line at `i`.
function remark(text, i) {
  const lines = text.slice(0, i).split("\n");
  lines.pop();
  const got = [];
  while (lines.length && /^\s*\/\//.test(lines[lines.length - 1])) got.unshift(lines.pop().replace(/^\s*\/\/ ?/, ""));
  const t = got.join("\n").trim();
  return /SPDX-License|^----/m.test(t) ? "" : t;
}
// Where a function's header ends: at the `{` of its body, not that of a row (`/ {IO}`).
function headEnd(b, i) {
  for (; i < b.length; i++) {
    if (b[i] === "{") {
      if (/\/\s*$/.test(b.slice(Math.max(0, i - 8), i))) i = after(b, i) - 1; else return i;
    } else if (b[i] === "(") i = after(b, i) - 1;
    else if (b[i] === "\n" && /^\n(?:pub |fn |type |effect |class |instance |import |const |extern |linear |must |unit )/.test(b.slice(i, i + 12))) return i;
  }
  return b.length;
}
function tidy(s) { return s.replace(/\/\/[^\n]*/g, "").replace(/\s+/g, " ").trim(); }
// The names of `fn f(a: Int, borrow b: T)`, with their types, from the `(`.
function parameters(b, i) {
  const end = after(b, i) - 1;
  const out = [];
  let from = i + 1;
  let deep = 0;
  for (let k = i + 1; k <= end; k++) {
    if (OPEN[b[k]]) deep++;
    else if (k < end && (b[k] === ")" || b[k] === "]" || b[k] === "}")) deep--;
    if ((b[k] === "," && deep === 0) || k === end) {
      const p = b.slice(from, k);
      const m = /^(\s*(?:borrow\s+)?)([A-Za-z_]\w*)\s*(?::\s*([\s\S]*))?$/.exec(p);
      if (m) out.push({ name: m[2], type: tidy(m[3] || ""), at: from + m[1].length, label: tidy(p) });
      from = k + 1;
    }
  }
  return out;
}

// What a file declares and imports.
function read(text) {
  const b = bare(text);
  const symbols = [];
  const imports = [];
  let m;
  const imp = /^import[ \t]+([\w/]+)(?:[ \t]+as[ \t]+(\w+))?[ \t]*(\/[ \t]*\{([^}\n]*)\})?/gm;
  while ((m = imp.exec(b))) {
    imports.push({ path: m[1], name: m[2] || m[1].split("/").pop(), at: m.index, end: m.index + m[0].trimEnd().length, grants: m[4] === undefined ? null : m[4].split(",").map((x) => x.trim()).filter(Boolean) });
  }
  const decl = /^((?:pub[ \t]+|linear[ \t]+|must[ \t]+)*)(fn|type|effect|class|instance|const|unit|extern[ \t]+"[^"\n]*"[ \t]+fn)[ \t]+(?:multi[ \t]+)?([A-Za-z_]\w*)/gm;
  while ((m = decl.exec(b))) {
    const kind = m[2].startsWith("extern") ? "fn" : m[2];
    const at = m.index + m[0].length - m[3].length;
    const s = { name: m[3], kind, pub: /pub/.test(m[1]), at, start: m.index, end: 0, doc: remark(text, m.index), members: [] };
    const open = b.indexOf("{", at);
    if (kind === "fn") {
      const p = b.indexOf("(", at);
      const h = m[2].startsWith("extern") ? b.indexOf("\n", at) < 0 ? b.length : b.indexOf("\n", at) : headEnd(b, p < 0 ? at : p);
      s.head = tidy(text.slice(m.index, h));
      s.params = p < 0 ? [] : parameters(b, p);
      s.end = b[h] === "{" ? after(b, h) : h;
    } else if (kind === "instance") {
      s.end = open < 0 ? b.length : after(b, open);
      s.head = tidy(text.slice(m.index, open < 0 ? undefined : open));
      s.name = tidy(text.slice(at, open < 0 ? undefined : open));
    } else if (kind === "const" || kind === "unit") {
      const e = b.indexOf("\n", at);
      s.end = e < 0 ? b.length : e;
      s.head = tidy(text.slice(m.index, s.end));
    } else {
      s.end = open < 0 ? b.length : after(b, open);
      const whole = tidy(text.slice(m.index, s.end));
      s.head = whole.length < 400 ? whole : tidy(text.slice(m.index, open < 0 ? undefined : open));
      if (open >= 0) {
        if (kind === "type") {
          let deep = 0;
          let fresh = true;
          for (let i = open + 1; i < s.end - 1; i++) {
            const c = b[i];
            if (deep === 0 && fresh && /[A-Z]/.test(c)) {
              const n = /^\w+/.exec(b.slice(i))[0];
              let e = i + n.length;
              if (b[e] === "(") e = after(b, e);
              const to = /^\s*->[^,}]*/.exec(b.slice(e, s.end - 1));
              if (to) e += to[0].length;
              s.members.push({ name: n, kind: "constructor", at: i, head: tidy(text.slice(i, e)), of: s.name, doc: s.doc, params: b[i + n.length] === "(" ? fields(b, i + n.length) : [] });
              i = e - 1;
              fresh = false;
            } else if (OPEN[c]) deep++;
            else if (c === ")" || c === "]" || c === "}") deep--;
            else if (c === "," || c === "\n") fresh = true;
          }
        } else {
          const op = /\bfn\s+([a-z_]\w*)\s*\(/g;
          op.lastIndex = open;
          let o;
          while ((o = op.exec(b)) && o.index < s.end) {
            const p = o.index + o[0].length - 1;
            let e = after(b, p);
            const r = /^(?:\s*\/\s*\{[^}]*\})?\s*->\s*[^\n{},]*(?:\([^)]*\))?/.exec(b.slice(e, s.end - 1));
            if (r) e += r[0].length;
            const line = b.lastIndexOf("\n", o.index) + 1;
            s.members.push({ name: o[1], kind: kind === "effect" ? "operation" : "method", at: o.index + /fn\s+/.exec(o[0])[0].length, head: tidy(text.slice(o.index, e)), of: s.name, doc: remark(text, line), params: parameters(b, p) });
          }
        }
      }
    }
    symbols.push(s);
    decl.lastIndex = Math.max(decl.lastIndex, kind === "instance" || kind === "effect" || kind === "class" ? s.end : m.index + 1);
  }
  // What it may name: what it imports, and `input`, which needs no import.
  const known = imports.some((x) => x.name === "input") || symbols.some((s) => s.kind === "fn" && s.name === "input") || !/(?<![\w./])input[ \t]*[(.]/.test(b) ? imports : [...imports, { path: "elya/input", name: "input", at: 0, end: 0, grants: ["IO"] }];
  return { text, bare: b, symbols, imports, known };
}
// A constructor's fields: types with no names.
function fields(b, i) {
  const end = after(b, i) - 1;
  const out = [];
  let from = i + 1;
  let deep = 0;
  for (let k = i + 1; k <= end; k++) {
    if (k === end || (b[k] === "," && deep === 0)) { const t = tidy(b.slice(from, k)); if (t) out.push({ name: "", type: t, label: t }); from = k + 1; }
    else if (OPEN[b[k]]) deep++;
    else if (b[k] === ")" || b[k] === "]" || b[k] === "}") deep--;
  }
  return out;
}

// A program's files: the library's in `std`, the program's own beside it. `open(path)` gives the text
// of a file that is being edited, so that what was not saved yet counts.
class Files {
  constructor(std, open) { this.std = std; this.open = open || (() => undefined); this.kept = new Map(); }
  file(p) {
    const now = this.open(p);
    let key;
    if (now !== undefined) key = now; else { try { key = "@" + fs.statSync(p).mtimeMs; } catch (e) { return null; } }
    const old = this.kept.get(p);
    if (old && old.key === key) return old.read;
    let text = now;
    if (text === undefined) { try { text = fs.readFileSync(p, "utf8"); } catch (e) { return null; } }
    const r = read(text);
    r.path = p;
    this.kept.set(p, { key, read: r });
    return r;
  }
  // Where the module `m` is, for a program whose own files are in `dir`.
  where(m, dir) {
    if (m.startsWith("elya/")) return this.std ? path.join(this.std, m.slice(5) + ".elya") : null;
    const own = path.join(dir, ...m.split("/")) + ".elya";
    const there = (p) => this.open(p) !== undefined || fs.existsSync(p);
    // As `elya` does (spec 2026-12-24-elya-packages): a file of a package sees its own package first.
    const me = /^(.*[\\/]\.elya[\\/]packages[\\/]([^\\/]+))(?:[\\/]|$)/.exec(dir);
    const [first, ...rest] = m.split("/");
    if (me) { const p = path.join(me[1], ...(first === me[2] && rest.length ? rest : m.split("/"))) + ".elya"; if (there(p)) return p; } else if (there(own)) return own;
    const at = this.packages(dir)[first];
    if (!at) return own;
    const p = path.join(at, ...(rest.length ? rest : [first])) + ".elya";
    return there(p) ? p : own;
  }
  // The project that `dir` is in: the nearest folder up with an `elya.toml`, outside `.elya`.
  project(dir) {
    for (let d = path.resolve(dir), i = 0; i < 25; i++) {
      if (!/[\\/]\.elya([\\/]|$)/.test(d) && fs.existsSync(path.join(d, "elya.toml"))) return d;
      const up = path.dirname(d);
      if (up === d) break;
      d = up;
    }
    return null;
  }
  // Its packages: { name: folder }.
  packages(dir) {
    const root = this.project(dir);
    const out = {};
    let names = [];
    try { names = root ? fs.readdirSync(path.join(root, ".elya", "packages")).sort() : []; } catch (e) { /* none were fetched */ }
    for (const n of names) {
      const p = path.join(root, ".elya", "packages", n);
      if (!n.endsWith(".path")) out[n] = p; else { try { out[n.slice(0, -5)] = path.resolve(root, fs.readFileSync(p, "utf8").split(/\r?\n/)[0]); } catch (e) { /* it has gone */ } }
    }
    return out;
  }
  module(m, dir) { const p = this.where(m, dir); return p ? this.file(p) : null; }
  library() {
    if (!this.names) { try { this.names = fs.readdirSync(this.std).filter((f) => f.endsWith(".elya")).map((f) => f.slice(0, -5)).sort(); } catch (e) { return Object.keys(DATA.grants); } }
    return this.names;
  }
}

function wordAt(text, i) {
  let a = i;
  let b = i;
  while (a > 0 && /\w/.test(text[a - 1])) a--;
  while (b < text.length && /\w/.test(text[b])) b++;
  if (a === b) return null;
  const q = /([A-Za-z_]\w*)\.$/.exec(text.slice(0, a));
  return { word: text.slice(a, b), at: a, end: b, of: q ? q[1] : null };
}
// The declaration that `i` is in.
function within(r, i) { return r.symbols.find((s) => s.start <= i && i <= s.end) || null; }

// The names bound inside a declaration before `i`, the nearest first.
function locals(r, i) {
  const s = within(r, i);
  if (!s) return [];
  const out = [];
  const b = r.bare;
  const add = (name, at, kind, type) => { if (at < i && /^(?:[a-z]|_\w)/.test(name) && !KEYWORDS.includes(name)) out.push({ name, at, kind, type: type || "", scope: s }); };
  const re = /\blet\s+(?:borrow\s+)?([a-z_]\w*)(?:\s*:\s*([^=\n]+))?|\bfn\s*\w*\s*\(|([A-Z]\w*\s*\([^\n]*?\))\s*->|(?:^|[{\s])([a-z_]\w*)\s*->/g;
  re.lastIndex = s.start;
  let m;
  while ((m = re.exec(b)) && m.index < Math.min(i, s.end)) {
    if (m[1]) add(m[1], m.index + m[0].indexOf(m[1], 3), "let", tidy(m[2] || ""));
    else if (m[3]) {
      // Only what stands in the pattern itself: from its last start on the line.
      const id = /[a-z_]\w*/g;
      let k;
      while ((k = id.exec(m[3]))) if (!/\w/.test(m[3][k.index - 1] || " ")) add(k[0], m.index + k.index, "pattern");
    } else if (m[4]) add(m[4], m.index + m[0].indexOf(m[4]), "pattern");
    else {
      const p = m.index + m[0].length - 1;
      if (i > after(b, p) - 1 || i > p) for (const x of parameters(b, p)) add(x.name, x.at, "parameter", x.type);
      re.lastIndex = p + 1;
    }
  }
  return out.reverse();
}

// What `name` (after `of.` when that is there) means at `i` of the file `r`: { kind, name, head, doc, path, at }.
function meaning(files, r, dir, w) {
  if (w.of) {
    const im = r.known.find((x) => x.name === w.of);
    if (im) {
      const mod = files.module(im.path, dir);
      const s = mod && mod.symbols.find((x) => x.name === w.word && x.kind !== "instance");
      if (s) return { ...s, path: mod.path, module: im.path };
      const c = mod && member(mod, w.word);
      return c ? { ...c, path: mod.path, module: im.path } : null;
    }
    const d = DATA.builtins[w.of + "." + w.word];
    if (d) return { name: w.of + "." + w.word, kind: "builtin", head: w.of + "." + w.word + ": " + d[0], type: d[0], doc: d[1] };
    const own = r.symbols.find((x) => x.kind === "effect" && x.name === w.of);
    const o = own && own.members.find((x) => x.name === w.word);
    return o ? { ...o, path: r.path } : null;
  }
  const near = locals(r, w.at + 1).find((x) => x.name === w.word);
  if (near) return { ...near, head: near.name + (near.type ? ": " + near.type : ""), path: r.path, doc: "" };
  const im = r.known.find((x) => x.name === w.word);
  if (im && r.text[w.end] === ".") {
    const mod = files.module(im.path, dir);
    return { name: im.path, kind: "module", head: "import " + im.path, doc: mod ? about(mod.text) : "", path: mod ? mod.path : null, at: 0 };
  }
  // `input` alone is the library's `input.line`.
  if (im && im.path === "elya/input" && w.word === "input") return meaning(files, r, dir, { ...w, of: "input", word: "line" });
  for (const f of [r, ...r.known.map((x) => files.module(x.path, dir)).filter(Boolean)]) {
    const s = f.symbols.find((x) => x.name === w.word && x.kind !== "instance" && (f === r || x.kind !== "fn"));
    if (s) return { ...s, path: f.path };
    const c = member(f, w.word);
    if (c) return { ...c, path: f.path };
  }
  return null;
}
function member(r, name) { for (const s of r.symbols) { const c = s.members.find((x) => x.name === name && x.kind !== "method"); if (c) return c; } for (const s of r.symbols) { const c = s.kind === "class" && s.members.find((x) => x.name === name); if (c) return c; } return null; }
// What a module says of itself in its first remark.
function about(text) {
  const got = [];
  for (const l of text.split("\n")) { if (!l.startsWith("//")) break; if (!/Copyright|SPDX/.test(l)) got.push(l.slice(2).trim()); }
  return got.join(" ").split(/ (?=For example|\n)/)[0].trim();
}

// The call that `i` is inside: whose, and which of its arguments.
function callAt(r, i) {
  const b = r.bare;
  let deep = 0;
  let n = 0;
  for (let k = i - 1; k >= 0 && i - k < 4000; k--) {
    const c = b[k];
    if (c === ")" || c === "]" || c === "}") deep++;
    else if (c === "[" || c === "{") { if (deep === 0) return null; deep--; } else if (c === ",") { if (deep === 0) n++; } else if (c === "(") {
      if (deep > 0) { deep--; continue; }
      const w = /\w/.test(b[k - 1] || "") ? wordAt(b, k) : null;
      if (!w || KEYWORDS.includes(w.word) || /\b(?:fn|type|class|effect|instance)\s+$/.test(b.slice(Math.max(0, w.at - 12), w.at))) return null;
      return { ...w, argument: n, open: k };
    }
  }
  return null;
}
// The parameters of a type such as `fn(Int, fn(Int) -> a) -> Array(a)`, as they are written.
function typeParams(t) { const p = t.indexOf("("); return t.startsWith("fn") && p >= 0 ? fields(t, p) : []; }

// The line that imports `m`, with the effects it needs; and what else has to be imported for those.
function importOf(m, have) {
  const g = m.startsWith("elya/") ? DATA.grants[m.slice(5)] || [] : [];
  const lines = ["import " + m + (g.length ? " / {" + g.join(", ") + "}" : "")];
  for (const e of g) {
    if (e === "IO") continue;
    const owner = Object.keys(DATA.grants).find((k) => OWNERS[e] === k);
    if (owner && "elya/" + owner !== m && !have.includes("elya/" + owner)) lines.unshift("import elya/" + owner + " / {" + e + "}");
  }
  return lines;
}
const OWNERS = { Draw: "draw", Learn: "learn", Chance: "chance", Many: "many", Files: "files", Console: "console", WallClock: "clock", Quantum: "quantum", Async: "async", Runs: "runs" };
// Where a new import goes: after the last, else after the remark at the top.
function importPlace(r) {
  if (r.imports.length) { const e = r.text.indexOf("\n", r.imports[r.imports.length - 1].at); return { at: e < 0 ? r.text.length : e, before: "\n", after: "" }; }
  const m = /^(?:\/\/[^\n]*\n)+/.exec(r.text);
  return m && /SPDX|Copyright/.test(m[0]) ? { at: m[0].length, before: "", after: "\n" } : { at: 0, before: "", after: "\n\n" };
}

// `elya check --dump-full`: types by place, and what is wrong. Places are bytes of the program's own file;
// those of its other files come after it.
function report(out, text) {
  const ascii = /^[\x00-\x7f]*$/.test(text);
  let table = null;
  const size = ascii ? text.length : Buffer.byteLength(text, "utf8");
  const index = (n) => {
    if (ascii) return Math.min(n, text.length);
    if (!table) { table = new Uint32Array(size + 2); let k = 0; for (let i = 0; i < text.length; i++) { const c = text.codePointAt(i); const w = c < 128 ? 1 : c < 2048 ? 2 : c < 65536 ? 3 : 4; for (let j = 0; j < w; j++) table[k++] = i; if (c > 65535) i++; } table[k] = table[k + 1] = text.length; }
    return table[Math.min(n, size)];
  };
  const types = [];
  const wrong = [];
  let elsewhere = false;
  for (const l of out.split("\n")) {
    let m = /^type (\d+) (\d+) (.*)$/.exec(l);
    if (m) { if (+m[2] <= size) types.push([index(+m[1]), index(+m[2]), m[3]]); continue; }
    m = /^(error|warning)\s+(\S+)\s+(\d+)\s+(\d+)\s+"((?:[^"\\]|\\.)*)"/.exec(l);
    if (m) {
      if (+m[3] > size) { elsewhere = true; continue; }
      wrong.push({ level: m[1], code: m[2], at: index(+m[3]), end: index(+m[4]), text: plain(m[5]), labels: [], help: "" });
      continue;
    }
    const last = wrong[wrong.length - 1];
    m = /^\s+label (\d+) (\d+) "((?:[^"\\]|\\.)*)"/.exec(l);
    if (m && last) { if (+m[2] <= size) last.labels.push({ at: index(+m[1]), end: index(+m[2]), text: plain(m[3]) }); continue; }
    m = /^\s+help "((?:[^"\\]|\\.)*)"/.exec(l);
    if (m && last) last.help = plain(m[1]);
  }
  return { types, wrong, elsewhere };
}
function plain(s) { return s.replace(/\\(.)/g, (m, c) => (c === "n" ? "\n" : c)); }
// The type of what stands exactly at a..b, or nothing.
function typeOf(types, a, b) { const t = types.find((x) => x[0] === a && x[1] === b); return t ? t[2] : ""; }

module.exports = { KEYWORDS, TYPES, DATA, OWNERS, bare, read, Files, wordAt, within, locals, meaning, about, callAt, typeParams, importOf, importPlace, report, typeOf, after };
