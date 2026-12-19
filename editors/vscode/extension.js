// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// The Elya extension's code: `elya check --dump <file>` on open and save,
// its one-line diagnostics (`error E0200 46 48 "message"`: a severity, a
// code, byte offsets into the file, the message) shown in the Problems
// panel; and "Elya: Run this file" in a terminal.
const vscode = require("vscode");
const cp = require("child_process");
const path = require("path");

let diagnostics;

function elyaPath() {
  return vscode.workspace.getConfiguration("elya").get("path") || "elya";
}

// A byte offset (the compiler's) as a position in the document (UTF-16).
function positionAt(doc, text, byteOffset) {
  const bytes = Buffer.from(text, "utf8");
  const prefix = bytes.subarray(0, Math.max(0, Math.min(byteOffset, bytes.length))).toString("utf8");
  return doc.positionAt(prefix.length);
}

function parse(doc, out) {
  const text = doc.getText();
  const found = [];
  const re = /^(error|warning)\s+(\S+)\s+(\d+)\s+(\d+)\s+"((?:[^"\\]|\\.)*)"/gm;
  let m;
  while ((m = re.exec(out)) !== null) {
    const start = positionAt(doc, text, parseInt(m[3], 10));
    let end = positionAt(doc, text, parseInt(m[4], 10));
    if (end.isEqual(start)) {
      end = start.translate(0, 1);
    }
    const message = m[5].replace(/\\(.)/g, "$1");
    const d = new vscode.Diagnostic(new vscode.Range(start, end), message,
      m[1] === "error" ? vscode.DiagnosticSeverity.Error : vscode.DiagnosticSeverity.Warning);
    d.code = m[2];
    d.source = "elya";
    found.push(d);
  }
  return found;
}

function check(doc) {
  if (doc.languageId !== "elya" || doc.uri.scheme !== "file") {
    return;
  }
  if (!vscode.workspace.getConfiguration("elya").get("checkOnSave")) {
    return;
  }
  const file = doc.uri.fsPath;
  cp.execFile(elyaPath(), ["check", "--dump", file], { cwd: path.dirname(file), timeout: 60000 }, (err, stdout, stderr) => {
    if (err && err.code === "ENOENT") {
      vscode.window.showWarningMessage("Elya: cannot run `" + elyaPath() + "`. Install Elya, or set elya.path.");
      return;
    }
    diagnostics.set(doc.uri, parse(doc, (stdout || "") + "\n" + (stderr || "")));
  });
}

function run() {
  const ed = vscode.window.activeTextEditor;
  if (!ed || ed.document.languageId !== "elya") {
    return;
  }
  ed.document.save().then(() => {
    const file = ed.document.uri.fsPath;
    let term = vscode.window.terminals.find((t) => t.name === "Elya");
    if (!term) {
      term = vscode.window.createTerminal("Elya");
    }
    term.show();
    const q = (s) => '"' + s.replace(/"/g, '\\"') + '"';
    // In the file's folder, by its bare name: Elya 0.1.0 put `./` before a
    // Windows path and could not run it. PowerShell runs a quoted command
    // with `&`.
    const win = process.platform === "win32";
    term.sendText((win ? "Set-Location -LiteralPath " : "cd ") + q(path.dirname(file)));
    term.sendText((win ? "& " : "") + q(elyaPath()) + " run " + q(path.basename(file)));
  });
}

function activate(context) {
  diagnostics = vscode.languages.createDiagnosticCollection("elya");
  context.subscriptions.push(diagnostics);
  context.subscriptions.push(vscode.workspace.onDidOpenTextDocument(check));
  context.subscriptions.push(vscode.workspace.onDidSaveTextDocument(check));
  context.subscriptions.push(vscode.workspace.onDidCloseTextDocument((doc) => diagnostics.delete(doc.uri)));
  context.subscriptions.push(vscode.commands.registerCommand("elya.check", () => {
    const ed = vscode.window.activeTextEditor;
    if (ed) {
      check(ed.document);
    }
  }));
  context.subscriptions.push(vscode.commands.registerCommand("elya.run", run));
  vscode.workspace.textDocuments.forEach(check);
}

function deactivate() {}

module.exports = { activate, deactivate };
