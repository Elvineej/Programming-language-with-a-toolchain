// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// Elya in VS Code (spec 2026-12-24-elya-editor): finds Elya or offers to install it; has the compiler
// check what is being typed, and shows what it says and the types it found; the rest (what a name
// is, what could come next) is language.js's. Run is a line in a terminal.
const vscode = require("vscode");
const cp = require("child_process");
const crypto = require("crypto");
const fs = require("fs");
const os = require("os");
const path = require("path");
const L = require("./language.js");
const { Session } = require("./debugger.js");

const WINDOWS = process.platform === "win32";
const REPO = "https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/";
const HOW = {
  windows: `irm ${REPO}scripts/install.ps1 | iex`,
  linux: `curl -fsSL ${REPO}scripts/install.sh | sh`,
};
let problems;
let bar;
let files;
let elya = null; // { path, version, std } when it was found
let asked = false;
const known = new Map(); // by document: { text, types, wrong }
const waiting = new Map();
const running = new Map();
let mirror;

// ---- Format Document (`elya fmt -`, spec 2026-12-24-elya-format) ----

async function format(doc) {
  if (!elya) await find();
  if (!elya) return [];
  const text = doc.getText();
  return new Promise((done) => {
    const child = cp.execFile(elya.path, ["fmt", "-"], { timeout: 20000, maxBuffer: 1 << 28, windowsHide: true }, (err, out, said) => {
      if (err) {
        const why = /^usage:/m.test(said || "") ? `Format Document needs Elya 0.3 or newer; this is ${elya.version}.` : `Not formatted: ${(said || String(err.message)).trim()}`;
        vscode.window.setStatusBarMessage(`$(warning) ${why}`, 8000);
        return done([]);
      }
      done(out === text ? [] : [vscode.TextEdit.replace(new vscode.Range(doc.positionAt(0), doc.positionAt(text.length)), out)]);
    });
    child.stdin.on("error", () => {});
    child.stdin.end(text);
  });
}

// ---- Where Elya is ----

function isFile(p) { try { return fs.statSync(p).isFile(); } catch (e) { return false; } }
function candidates() {
  const name = WINDOWS ? "elya.exe" : "elya";
  const set = (vscode.workspace.getConfiguration("elya").get("path") || "").trim();
  const out = [];
  const onPath = (n) => { for (const d of (process.env.PATH || process.env.Path || "").split(path.delimiter)) if (d) out.push(path.join(d, n)); };
  if (set && set !== "elya") {
    if (/[\\/]/.test(set)) out.push(set.replace(/^~(?=[\\/])/, os.homedir())); else onPath(WINDOWS && !/\.exe$/i.test(set) ? set + ".exe" : set);
  }
  onPath(name);
  // Where the install script puts it: an editor that was open then has the old PATH.
  if (process.env.ELYA_HOME) out.push(path.join(process.env.ELYA_HOME, "bin", name));
  if (WINDOWS) out.push(path.join(process.env.LOCALAPPDATA || path.join(os.homedir(), "AppData", "Local"), "elya", "bin", name));
  else out.push(path.join(os.homedir(), ".elya", "bin", name));
  return out;
}
function version(p) {
  return new Promise((done) => cp.execFile(p, ["--version"], { timeout: 20000, windowsHide: true }, (err, out) => done(err ? null : (/^elya (\S+)/.exec(out || "") || [])[1] || null)));
}
async function find() {
  for (const p of candidates()) {
    if (!isFile(p)) continue;
    const v = await version(p);
    if (!v) continue;
    const lib = path.join(path.dirname(path.dirname(fs.realpathSync(p))), "lib", "std");
    const own = vscode.workspace.getConfiguration("elya").get("std") || "";
    const plain = (process.env.PATH || process.env.Path || "").split(path.delimiter).some((d) => d && path.join(d, WINDOWS ? "elya.exe" : "elya") === p);
    elya = { path: p, name: plain ? "elya" : p, version: v, std: own || (fs.existsSync(lib) ? lib : null) };
    files = new L.Files(elya.std, opened);
    status();
    return elya;
  }
  elya = null;
  files = new L.Files(null, opened);
  status();
  return null;
}
function opened(p) {
  const d = vscode.workspace.textDocuments.find((x) => x.languageId === "elya" && x.uri.scheme === "file" && x.isDirty && x.uri.fsPath === p);
  return d ? d.getText() : undefined;
}
function status() {
  const ed = vscode.window.activeTextEditor;
  if (!ed || ed.document.languageId !== "elya") { bar.hide(); return; }
  bar.text = elya ? "Elya " + elya.version : "$(warning) Install Elya";
  bar.tooltip = elya ? elya.path : "Elya is not installed yet";
  bar.command = elya ? "elya.menu" : "elya.install";
  bar.show();
}
async function offer() {
  if (asked) return;
  asked = true;
  const a = await vscode.window.showInformationMessage("Elya is not installed yet. Install it now? It takes a few minutes, and needs nothing else.", "Install", "Not now");
  if (a === "Install") install();
}
// The install script in a terminal of its own, where it can be read and stopped; then Elya is looked for again.
async function install() {
  if (!WINDOWS && process.platform !== "linux") {
    vscode.window.showWarningMessage("Elya has no download for this system yet: Windows and Linux on Intel and AMD processors only.");
    return;
  }
  const t = vscode.window.createTerminal(WINDOWS
    ? { name: "Install Elya", shellPath: "powershell.exe", shellArgs: ["-NoProfile", "-ExecutionPolicy", "Bypass", "-NoExit", "-Command", HOW.windows] }
    : { name: "Install Elya", shellPath: "/bin/sh", shellArgs: ["-c", HOW.linux + '; echo; echo "You can close this terminal."; exec "${SHELL:-/bin/sh}"'] });
  t.show();
  const from = Date.now() - 2000;
  const until = Date.now() + 30 * 60000;
  const again = async () => {
    const e = await find();
    // Written when all is there and a first program was made with it.
    let ready = 0;
    try { ready = fs.statSync(path.join(path.dirname(path.dirname(e.path)), "ready.txt")).mtimeMs; } catch (x) { /* not yet */ }
    if (e && ready > from) {
      vscode.window.showInformationMessage("Elya " + e.version + " is installed.", "New Elya file").then((a) => { if (a) create(); });
      vscode.workspace.textDocuments.forEach((d) => check(d, 0));
      return;
    }
    if (Date.now() < until && t.exitStatus === undefined) setTimeout(again, 3000);
  };
  setTimeout(again, 5000);
}

// ---- What the compiler says ----

const isElya = (d) => d.languageId === "elya" && (d.uri.scheme === "file" || d.uri.scheme === "untitled");
function check(doc, wait) {
  if (!isElya(doc)) return;
  const when = vscode.workspace.getConfiguration("elya").get("check");
  if (when === "never" || (when === "onSave" && doc.isDirty)) return;
  const id = doc.uri.toString();
  clearTimeout(waiting.get(id));
  waiting.set(id, setTimeout(() => { waiting.delete(id); checkNow(doc); }, wait === undefined ? 350 : wait));
}
// A program that was not saved, and the files of its own that it imports, as they stand in the editor.
function copied(doc, text) {
  if (!mirror) mirror = fs.mkdtempSync(path.join(os.tmpdir(), "elya-editor-"));
  const id = doc.uri.toString();
  const to = path.join(mirror, crypto.createHash("sha1").update(id).digest("hex").slice(0, 12));
  fs.mkdirSync(to, { recursive: true });
  const main = path.join(to, doc.uri.scheme === "file" ? path.basename(doc.uri.fsPath) : "untitled.elya");
  fs.writeFileSync(main, text);
  const dir = doc.uri.scheme === "file" ? path.dirname(doc.uri.fsPath) : null;
  const done = new Set();
  const bring = (r) => {
    for (const m of r.imports) {
      if (m.path.startsWith("elya/") || done.has(m.path) || !dir) continue;
      done.add(m.path);
      // (A package's file stays where it is: `packages` below says where.)
      const f = files.where(m.path, dir) === path.join(dir, ...m.path.split("/")) + ".elya" ? files.module(m.path, dir) : null;
      const there = path.join(to, ...m.path.split("/")) + ".elya";
      if (!f) { try { fs.unlinkSync(there); } catch (e) { /* it was not there */ } continue; }
      fs.mkdirSync(path.dirname(there), { recursive: true });
      fs.writeFileSync(there, f.text);
      bring(f);
    }
  };
  bring(L.read(text));
  const packages = dir ? files.packages(dir) : {};
  if (Object.keys(packages).length) {
    fs.mkdirSync(path.join(to, ".elya", "packages"), { recursive: true });
    fs.writeFileSync(path.join(to, "elya.toml"), "");
    for (const n of Object.keys(packages)) fs.writeFileSync(path.join(to, ".elya", "packages", n + ".path"), packages[n] + "\n");
  }
  return main;
}
async function checkNow(doc) {
  if (doc.isClosed) return;
  if (!elya && !(await find())) { offer(); return; }
  const id = doc.uri.toString();
  const text = doc.getText();
  let file;
  try { file = doc.isDirty || doc.uri.scheme !== "file" ? copied(doc, text) : doc.uri.fsPath; } catch (e) { return; }
  const old = running.get(id);
  if (old) old.kill();
  const args = ["check", "--dump-full", file];
  const child = cp.execFile(elya.path, args, { cwd: path.dirname(file), timeout: 60000, maxBuffer: 1 << 28, windowsHide: true }, (err, out, said) => {
    if (running.get(id) !== child) return;
    running.delete(id);
    if (err && err.code === "ENOENT") { elya = null; status(); return; }
    if (err && err.killed) return;
    const r = L.report(out || "", text);
    if (r.elsewhere && !r.wrong.some((w) => w.level === "error")) { elsewhere(doc, file, text, r); return; }
    told(doc, text, r);
  });
  running.set(id, child);
}
// An error in a file that this one imports: said in words with its place, as people read it.
function elsewhere(doc, file, text, r) {
  cp.execFile(elya.path, ["check", file], { cwd: path.dirname(file), timeout: 60000, windowsHide: true, env: { ...process.env, NO_COLOR: "1" } }, (err, out, said) => {
    const all = ((out || "") + (said || "")).replace(/\x1b\[[0-9;]*m/g, "");
    const m = /\[(E\d+)\] \w+: ([^\n]*)\n\s*╭─\[([^\]]*?):(\d+):(\d+)\]/.exec(all);
    if (m) {
      const im = L.read(text).imports.find((x) => m[3].replace(/\\/g, "/").includes(x.path)) || L.read(text).imports[0];
      if (im) r.wrong.push({ level: "error", code: m[1], at: im.at, end: im.end, text: "in " + path.basename(m[3]) + ", line " + m[4] + ": " + m[2], labels: [], help: "" });
    }
    told(doc, text, r);
  });
}
function told(doc, text, r) {
  // What was typed since: a newer check is on its way.
  if (doc.isClosed || doc.getText() !== text) return;
  const id = doc.uri.toString();
  const was = known.get(id);
  known.set(id, { text, wrong: r.wrong, types: r.types.length || !was ? r.types : was.types, typed: r.types.length || !was ? text : was.typed });
  const at = (a, b) => new vscode.Range(doc.positionAt(a), doc.positionAt(b > a ? b : a + 1));
  problems.set(doc.uri, r.wrong.map((w) => {
    const first = w.labels.find((l) => l.at === w.at && l.end === w.end) || w.labels[0];
    const d = new vscode.Diagnostic(at(w.at, w.end), w.text + (first && first.text ? ": " + first.text : "") + (w.help ? "\n" + w.help : ""),
      w.level === "error" ? vscode.DiagnosticSeverity.Error : vscode.DiagnosticSeverity.Warning);
    d.code = w.code;
    d.source = "elya";
    d.relatedInformation = w.labels.filter((l) => l !== first).map((l) => new vscode.DiagnosticRelatedInformation(new vscode.Location(doc.uri, at(l.at, l.end)), l.text));
    return d;
  }));
}

// ---- What a name is ----

const dirOf = (doc) => (doc.uri.scheme === "file" ? path.dirname(doc.uri.fsPath) : os.homedir());
const program = (doc) => { const r = L.read(doc.getText()); r.path = doc.uri.scheme === "file" ? doc.uri.fsPath : null; return r; };
const code = (s) => "```elya\n" + s + "\n```";
const inRemark = (r, i) => r.bare[i] === " " && r.text[i] !== " " && r.text[i] !== undefined;
function typesOf(doc) { const k = known.get(doc.uri.toString()); return k && k.typed === doc.getText() ? k.types : []; }

const hover = {
  provideHover(doc, pos) {
    const r = program(doc);
    const i = doc.offsetAt(pos);
    if (inRemark(r, i)) return null;
    const w = L.wordAt(r.text, i);
    if (!w || L.KEYWORDS.includes(w.word)) return null;
    const types = typesOf(doc);
    const from = w.of && w.at > 0 ? w.at - w.of.length - 1 : w.at;
    const im = w.of && r.known.some((x) => x.name === w.of);
    let t = L.typeOf(types, from, w.end) || (im ? "" : L.typeOf(types, w.at, w.end));
    const m = L.meaning(files, r, dirOf(doc), w);
    const md = new vscode.MarkdownString();
    if (m && (m.kind === "let" || m.kind === "pattern" || m.kind === "parameter")) {
      // Its type where it is made is not said; where it is used it is.
      if (!t) { const s = m.scope; const u = types.find((x) => x[0] > m.at && x[1] <= s.end && x[1] - x[0] === w.word.length && r.text.slice(x[0], x[1]) === w.word); t = u ? u[2] : m.type; }
      md.appendMarkdown(code(w.word + (t ? ": " + t : "")));
    } else if (m) {
      md.appendMarkdown(code(m.kind === "builtin" ? m.name + ": " + (t || m.type) : m.head));
      const open = [...(m.params || []).map((x) => x.type), m.head.slice(m.head.lastIndexOf("->"))].some((x) => /\b[a-z]\b/.test(x));
      if (t && open && m.kind !== "builtin" && m.kind !== "module" && t.startsWith("fn")) md.appendMarkdown("\n\nHere: `" + t + "`");
      if (m.doc) md.appendMarkdown("\n\n" + m.doc);
      if (m.module) md.appendMarkdown("\n\n*" + m.module + "*");
    } else if (t) md.appendMarkdown(code(w.word + ": " + t)); else return null;
    return new vscode.Hover(md, new vscode.Range(doc.positionAt(from), doc.positionAt(w.end)));
  },
};
const definition = {
  provideDefinition(doc, pos) {
    const r = program(doc);
    const i = doc.offsetAt(pos);
    const im = r.imports.find((x) => x.at <= i && i <= x.end);
    if (im) { const p = files.where(im.path, dirOf(doc)); return p && isFile(p) ? new vscode.Location(vscode.Uri.file(p), new vscode.Position(0, 0)) : null; }
    const w = L.wordAt(r.text, i);
    const m = w && !inRemark(r, i) ? L.meaning(files, r, dirOf(doc), w) : null;
    if (!m || m.at === undefined || (!m.path && r.path)) return null;
    if (m.path === r.path) return new vscode.Location(doc.uri, doc.positionAt(m.at));
    const text = files.file(m.path).text.slice(0, m.at);
    const line = text.split("\n").length - 1;
    return new vscode.Location(vscode.Uri.file(m.path), new vscode.Position(line, text.length - text.lastIndexOf("\n") - 1));
  },
};
const signature = {
  provideSignatureHelp(doc, pos) {
    const r = program(doc);
    const c = L.callAt(r, doc.offsetAt(pos));
    if (!c) return null;
    const m = L.meaning(files, r, dirOf(doc), c);
    let ps = m && m.params && m.params.length ? m.params.map((p) => p.label) : null;
    let label = m && ps ? m.head : "";
    if (!ps) {
      const t = L.typeOf(typesOf(doc), c.of && !(m && m.kind === "builtin") ? c.at : c.of ? c.at - c.of.length - 1 : c.at, c.end) || (m && m.type) || "";
      if (!t.startsWith("fn")) return null;
      ps = L.typeParams(t).map((p) => p.label);
      label = (c.of ? c.of + "." : "") + c.word + t.slice(2);
    }
    const s = new vscode.SignatureInformation(label, m && m.doc ? new vscode.MarkdownString(m.doc) : undefined);
    let from = label.indexOf("(");
    s.parameters = ps.map((p) => { const a = label.indexOf(p, from); if (a < 0) return new vscode.ParameterInformation(p); from = a + p.length; return new vscode.ParameterInformation([a, from]); });
    const h = new vscode.SignatureHelp();
    h.signatures = [s];
    h.activeSignature = 0;
    h.activeParameter = Math.min(c.argument, Math.max(0, ps.length - 1));
    return h;
  },
};

// ---- What could come next ----

const K = vscode.CompletionItemKind;
const KIND = { fn: K.Function, type: K.Struct, effect: K.Interface, class: K.Interface, const: K.Constant, unit: K.Unit, constructor: K.EnumMember, operation: K.Event, method: K.Method };
function item(name, kind, detail, doc) { const c = new vscode.CompletionItem(name, kind); if (detail) c.detail = detail; if (doc) c.documentation = new vscode.MarkdownString(doc); return c; }
// With its brackets, the cursor between them, when it takes something.
function called(c, name, takes) { if (takes === null) return c; c.insertText = new vscode.SnippetString(name + (takes ? "($0)" : "()")); if (takes) c.command = { command: "editor.action.triggerParameterHints", title: "" }; return c; }
function importEdit(doc, r, m) {
  const p = L.importPlace(r);
  return vscode.TextEdit.insert(doc.positionAt(p.at), p.before + L.importOf(m, r.imports.map((x) => x.path)).join("\n") + p.after);
}
const completion = {
  provideCompletionItems(doc, pos) {
    const r = program(doc);
    const i = doc.offsetAt(pos);
    const line = doc.lineAt(pos.line).text.slice(0, pos.character);
    if (inRemark(r, i - 1) || /\/\//.test(line.replace(/"(?:\\.|[^"\\])*"/g, ""))) return null;
    if ((line.replace(/\\./g, "").match(/"/g) || []).length % 2) return null;
    const dir = dirOf(doc);
    let m = /^import\s+([\w/]*)$/.exec(line);
    if (m) {
      const range = new vscode.Range(pos.line, pos.character - m[1].length, pos.line, pos.character);
      const out = files.library().map((n) => {
        const mod = files.module("elya/" + n, dir);
        const c = item("elya/" + n, K.Module, "", mod ? L.about(mod.text) : "");
        const lines = L.importOf("elya/" + n, r.imports.map((x) => x.path));
        c.insertText = lines[lines.length - 1].slice(7);
        c.range = range;
        if (lines.length > 1) c.additionalTextEdits = [vscode.TextEdit.insert(new vscode.Position(pos.line, 0), lines.slice(0, -1).join("\n") + "\n")];
        return c;
      });
      if (doc.uri.scheme === "file") for (const n of Object.keys(files.packages(dir))) { const mod = files.module(n, dir); const c = item(n, K.Module, "a package", mod ? L.about(mod.text) : ""); c.range = range; out.push(c); }
      const beside = (d, pre) => { try { for (const f of fs.readdirSync(d, { withFileTypes: true })) { if (f.isDirectory() && pre.split("/").length < 4 && !f.name.startsWith(".") && f.name !== "node_modules") beside(path.join(d, f.name), pre + f.name + "/"); else if (f.name.endsWith(".elya") && path.join(d, f.name) !== r.path) { const c = item(pre + f.name.slice(0, -5), K.File); c.range = range; out.push(c); } } } catch (e) { /* not there */ } };
      if (doc.uri.scheme === "file") beside(dir, "");
      return out;
    }
    m = /([A-Za-z_]\w*)\.\w*$/.exec(line);
    if (m) {
      const name = m[1];
      const im = r.known.find((x) => x.name === name);
      const own = L.locals(r, i).some((x) => x.name === name);
      const out = [];
      const from = im ? im.path : !own && files.library().includes(name) ? "elya/" + name : null;
      const mod = from ? files.module(from, dir) : null;
      if (mod) for (const s of mod.symbols) if (s.pub && s.kind === "fn") {
        const c = called(item(s.name, K.Function, s.head.replace(/^pub fn /, ""), s.doc), s.name, s.params.length);
        // Used before it is imported: the import comes with it.
        if (!im) { c.additionalTextEdits = [importEdit(doc, r, from)]; c.detail = "import " + from + "\n" + c.detail; }
        out.push(c);
      }
      for (const [n, d] of Object.entries(L.DATA.builtins)) if (n.startsWith(name + ".")) out.push(called(item(n.slice(name.length + 1), K.Function, d[0], d[1]), n.slice(name.length + 1), L.typeParams(d[0]).length));
      for (const s of r.symbols) if (s.kind === "effect" && s.name === name) for (const o of s.members) out.push(called(item(o.name, K.Event, o.head, o.doc), o.name, o.params.length));
      return out;
    }
    if (/\d\w*$/.test(line) && !/[A-Za-z_]\w*$/.test(line)) return null;
    const out = [];
    const have = new Set();
    const put = (c) => { const n = typeof c.label === "string" ? c.label : c.label.label; if (!have.has(n)) { have.add(n); out.push(c); } };
    const types = typesOf(doc);
    for (const x of L.locals(r, i)) { const u = types.find((t) => t[0] > x.at && r.text.slice(t[0], t[1]) === x.name); const c = item(x.name, K.Variable, u ? u[2] : x.type); c.sortText = "0" + x.name; put(c); }
    const inType = /(?::|->|\bfn\s*\([^)]*)\s*[\w(, ]*$/.test(line) && /[:>(,]\s*\w*$/.test(line) && !/\blet\b[^:]*$/.test(line);
    const of = (f, mine) => { for (const s of f.symbols) {
      if (s.kind === "instance") continue;
      if (s.kind !== "fn" || mine) { const c = item(s.name, KIND[s.kind], s.head, s.doc); put(s.kind === "fn" ? called(c, s.name, s.params.length) : c); }
      if (s.kind === "type" || s.kind === "effect" || (s.kind === "class")) for (const o of s.members) put(called(item(o.name, KIND[o.kind], (o.kind === "constructor" ? o.of + ": " : "") + o.head, o.doc), o.name, o.kind === "constructor" && !o.params.length ? null : o.params.length));
    } };
    of(r, true);
    if (!inType && !r.symbols.some((s) => s.name === "input")) put(called(item("input", K.Function, "input(say: String) / {IO} -> String", "Asks, and gives the line that was typed. `input.whole` and `input.number` give a number."), "input", 1));
    for (const x of r.known) { const f = files.module(x.path, dir); if (f) of(f, false); put(item(x.name, K.Module, x.path, f ? L.about(f.text) : "")); }
    for (const t of L.TYPES) put(item(t, K.Struct));
    if (!inType) {
      for (const n of new Set(Object.keys(L.DATA.builtins).map((x) => x.split(".")[0]))) put(item(n, K.Module, "built in"));
      for (const n of files.library()) if (!have.has(n)) { const f = files.module("elya/" + n, dir); const c = item(n, K.Module, "import elya/" + n, f ? L.about(f.text) : ""); c.additionalTextEdits = [importEdit(doc, r, "elya/" + n)]; c.sortText = "z" + n; put(c); }
      for (const k of L.KEYWORDS) put(item(k, K.Keyword));
    }
    return out;
  },
};

// ---- Outline, quick fixes, run ----

const outline = {
  provideDocumentSymbols(doc) {
    const S = vscode.SymbolKind;
    const kinds = { fn: S.Function, type: S.Struct, effect: S.Interface, class: S.Interface, instance: S.Object, const: S.Constant, unit: S.Constant, constructor: S.EnumMember, operation: S.Event, method: S.Method };
    const range = (a, b) => new vscode.Range(doc.positionAt(a), doc.positionAt(b));
    return program(doc).symbols.map((s) => {
      const d = new vscode.DocumentSymbol(s.name || s.kind, "", kinds[s.kind], range(s.start, Math.max(s.end, s.at + s.name.length)), range(s.at, s.at + (s.kind === "instance" ? 1 : s.name.length)));
      d.children = s.members.map((x) => new vscode.DocumentSymbol(x.name, "", kinds[x.kind], range(x.at, x.at + x.name.length), range(x.at, x.at + x.name.length)));
      return d;
    });
  },
};
const fixes = {
  provideCodeActions(doc, range, ctx) {
    const out = [];
    const r = program(doc);
    const fix = (title, d, edits) => { const a = new vscode.CodeAction(title, vscode.CodeActionKind.QuickFix); a.diagnostics = [d]; a.isPreferred = true; a.edit = new vscode.WorkspaceEdit(); a.edit.set(doc.uri, edits); out.push(a); };
    for (const d of ctx.diagnostics) {
      if (d.source !== "elya") continue;
      let m;
      if (d.code === "E0606" && (m = /can perform `(\w+)`/.exec(d.message))) {
        const im = r.imports.find((x) => x.at <= doc.offsetAt(d.range.end) && doc.offsetAt(d.range.start) <= x.end);
        if (!im) continue;
        const text = "import " + im.path + (im.name !== im.path.split("/").pop() ? " as " + im.name : "") + " / {" + [...(im.grants || []), m[1]].join(", ") + "}";
        const edits = [vscode.TextEdit.replace(new vscode.Range(doc.positionAt(im.at), doc.positionAt(im.end)), text)];
        const owner = L.OWNERS[m[1]];
        if (owner && im.path !== "elya/" + owner && !r.imports.some((x) => x.path === "elya/" + owner)) edits.push(vscode.TextEdit.insert(doc.positionAt(im.at), "import elya/" + owner + " / {" + m[1] + "}\n"));
        fix("Let `" + im.path + "` perform `" + m[1] + "`", d, edits);
      } else if (d.code === "E0104") {
        fix("Write `let " + doc.getText(d.range) + "`", d, [vscode.TextEdit.insert(d.range.start, "let ")]);
      } else if (d.code === "E0201" && (m = /unknown builtin `(\w+)\.(\w+)`/.exec(d.message)) && files.library().includes(m[1]) && !r.imports.some((x) => x.name === m[1])) {
        fix("Import `elya/" + m[1] + "`", d, [importEdit(doc, r, "elya/" + m[1])]);
      } else if (d.code === "E0200" && (m = /unresolved name `(\w+)`/.exec(d.message))) {
        // A constructor or an operation of a module that was not imported.
        for (const n of files.library()) {
          if (r.imports.some((x) => x.path === "elya/" + n)) continue;
          const f = files.module("elya/" + n, dirOf(doc));
          if (f && f.symbols.some((s) => (s.kind === "type" || s.kind === "effect") && s.members.some((x) => x.name === m[1]))) { fix("Import `elya/" + n + "`", d, [importEdit(doc, r, "elya/" + n)]); break; }
        }
      }
    }
    return out;
  },
};
const lens = {
  provideCodeLenses(doc) {
    const s = program(doc).symbols.find((x) => x.kind === "fn" && x.name === "main" && x.pub);
    return s ? [new vscode.CodeLens(new vscode.Range(doc.positionAt(s.start), doc.positionAt(s.start)), { title: "$(play) Run", command: "elya.run" }), new vscode.CodeLens(new vscode.Range(doc.positionAt(s.start), doc.positionAt(s.start)), { title: "Debug", command: "elya.debug" })] : [];
  },
};
let terminal;
async function run(uri) {
  const doc = uri && uri.fsPath ? await vscode.workspace.openTextDocument(uri) : (vscode.window.activeTextEditor || {}).document;
  if (!doc || doc.languageId !== "elya") { vscode.window.showInformationMessage("Open an Elya file (.elya) to run it."); return; }
  if (!elya && !(await find())) { asked = false; offer(); return; }
  if (doc.isUntitled || doc.isDirty) { if (!(await doc.save())) return; }
  const now = (vscode.window.activeTextEditor || {}).document;
  const file = (doc.isUntitled && now ? now : doc).uri.fsPath;
  if (!terminal || terminal.exitStatus !== undefined) {
    const folder = vscode.workspace.getWorkspaceFolder(vscode.Uri.file(file));
    terminal = vscode.window.createTerminal({ name: "Elya", cwd: folder ? folder.uri : path.dirname(file) });
  }
  terminal.show(true);
  const shell = path.basename(vscode.env.shell || "").toLowerCase();
  const power = /^(pwsh|powershell)/.test(shell);
  const q = (s) => (power ? "'" + s.replace(/'/g, "''") + "'" : WINDOWS && /^cmd/.test(shell) ? '"' + s + '"' : "'" + s.replace(/'/g, "'\\''") + "'");
  const simple = (s) => (/^[\w./:\\-]+$/.test(s) && !(shell === "bash.exe" && s.includes("\\")) ? s : null);
  terminal.sendText((simple(elya.name) || (power ? "& " : "") + q(elya.name)) + " run " + (simple(file) || q(file)));
}
// ---- F5 (spec 2026-12-24-elya-debugger); Ctrl+F5 runs a program as the button does ----

const since = (v, a, b) => { const m = /^(\d+)\.(\d+)/.exec(v || ""); return !!m && (+m[1] > a || (+m[1] === a && +m[2] >= b)); };
async function debugged(folder, config) {
  const asks = config.program && !/\$\{/.test(config.program) ? vscode.Uri.file(config.program) : undefined;
  if (config.noDebug) { run(asks); return undefined; }
  const doc = asks ? await vscode.workspace.openTextDocument(asks) : (vscode.window.activeTextEditor || {}).document;
  if (!doc || doc.languageId !== "elya") { vscode.window.showInformationMessage("Open an Elya file (.elya) to debug it."); return undefined; }
  if (!elya && !(await find())) { asked = false; offer(); return undefined; }
  if (!since(elya.version, 0, 3)) {
    vscode.window.showInformationMessage(`Stepping through a program needs Elya 0.3 or newer; this is ${elya.version}, so it is only run.`, "Update Elya").then((x) => { if (x) install(); });
    run(asks);
    return undefined;
  }
  if (doc.isUntitled || doc.isDirty) { if (!(await doc.save())) return undefined; }
  const now = (vscode.window.activeTextEditor || {}).document;
  return { ...config, type: "elya", request: "launch", name: config.name || "Elya", program: (doc.isUntitled && now ? now : doc).uri.fsPath, internalConsoleOptions: config.internalConsoleOptions || "neverOpen" };
}
// What is wrong with the program is said before a terminal opens for it.
function begin(launch) {
  const cwd = launch.cwd || path.dirname(launch.program);
  const file = path.relative(cwd, launch.program) || launch.program;
  return new Promise((done) => cp.execFile(elya.path, ["check", file], { cwd, timeout: 60000, maxBuffer: 1 << 28, windowsHide: true }, (err) => {
    if (err && err.code === 1) { vscode.commands.executeCommand("workbench.actions.view.problems"); done({ wrong: "There are errors in the program: they are under Problems." }); return; }
    done({ command: [elya.path, "debug", file, ...((launch.args || []).length ? ["--", ...launch.args] : [])], cwd, env: launch.env });
  }));
}
function adapter() {
  const out = new vscode.EventEmitter();
  const s = new Session((m) => out.fire(m), begin);
  return { onDidSendMessage: out.event, handleMessage: (m) => s.handle(m), dispose: () => { s.kill(); s.end(); out.dispose(); } };
}
async function create() {
  const d = await vscode.workspace.openTextDocument({ language: "elya", content: 'pub fn main() {\n  io.println("Hello from Elya!")\n}\n' });
  await vscode.window.showTextDocument(d);
}
async function menu() {
  const all = { "$(play) Run this file": () => run(), "$(new-file) New Elya file": create, "$(cloud-download) Update Elya": install, "$(book) Guide": () => vscode.env.openExternal(vscode.Uri.parse("https://github.com/Elvineej/Programming-language-with-a-toolchain/blob/main/docs/guide/README.md")) };
  const a = await vscode.window.showQuickPick(Object.keys(all), { placeHolder: elya ? "Elya " + elya.version + " (" + elya.path + ")" : "Elya" });
  if (a) all[a]();
}

function activate(context) {
  const S = context.subscriptions;
  problems = vscode.languages.createDiagnosticCollection("elya");
  bar = vscode.window.createStatusBarItem("elya", vscode.StatusBarAlignment.Right, 100);
  bar.name = "Elya";
  files = new L.Files(null, opened);
  const on = [{ language: "elya", scheme: "file" }, { language: "elya", scheme: "untitled" }];
  S.push(problems, bar,
    vscode.languages.registerHoverProvider(on, hover),
    vscode.languages.registerDefinitionProvider(on, definition),
    vscode.languages.registerDocumentFormattingEditProvider(on, { provideDocumentFormattingEdits: format }),
    vscode.languages.registerCompletionItemProvider(on, completion, ".", "/"),
    vscode.languages.registerSignatureHelpProvider(on, signature, "(", ","),
    vscode.languages.registerDocumentSymbolProvider(on, outline),
    vscode.languages.registerCodeActionsProvider(on, fixes, { providedCodeActionKinds: [vscode.CodeActionKind.QuickFix] }),
    vscode.languages.registerCodeLensProvider(on, lens),
    vscode.workspace.onDidOpenTextDocument((d) => check(d, 0)),
    vscode.workspace.onDidChangeTextDocument((e) => { if (e.contentChanges.length) check(e.document); }),
    // What is saved may be what others import.
    vscode.workspace.onDidSaveTextDocument((d) => { if (d.languageId === "elya") vscode.window.visibleTextEditors.forEach((e) => check(e.document, 0)); }),
    vscode.workspace.onDidCloseTextDocument((d) => { const id = d.uri.toString(); problems.delete(d.uri); known.delete(id); clearTimeout(waiting.get(id)); waiting.delete(id); const c = running.get(id); if (c) c.kill(); running.delete(id); }),
    vscode.workspace.onDidChangeConfiguration((e) => { if (e.affectsConfiguration("elya")) { asked = false; find().then(() => vscode.workspace.textDocuments.forEach((d) => check(d, 0))); } }),
    vscode.window.onDidChangeActiveTextEditor(status),
    vscode.window.onDidCloseTerminal((t) => { if (t === terminal) terminal = undefined; }),
    vscode.commands.registerCommand("elya.run", run),
    vscode.commands.registerCommand("elya.check", () => { const ed = vscode.window.activeTextEditor; if (ed) checkNow(ed.document); }),
    vscode.commands.registerCommand("elya.install", install),
    vscode.commands.registerCommand("elya.new", create),
    vscode.commands.registerCommand("elya.menu", menu),
    vscode.commands.registerCommand("elya.debug", async (uri) => {
      if (uri && uri.fsPath) await vscode.window.showTextDocument(uri);
      return vscode.debug.startDebugging(undefined, { type: "elya", request: "launch", name: "Debug this Elya file" });
    }),
    vscode.debug.registerDebugConfigurationProvider("elya", { resolveDebugConfiguration: debugged }),
    vscode.debug.registerDebugAdapterDescriptorFactory("elya", { createDebugAdapterDescriptor: () => new vscode.DebugAdapterInlineImplementation(adapter()) }));
  find().then((e) => { if (!e && vscode.workspace.textDocuments.some((d) => d.languageId === "elya")) offer(); vscode.workspace.textDocuments.forEach((d) => check(d, 0)); });
}
function deactivate() { for (const c of running.values()) c.kill(); if (mirror) fs.rmSync(mirror, { recursive: true, force: true }); }

module.exports = { activate, deactivate };
