// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// The debugger's side that talks with the editor (spec 2026-12-24-elya-debugger D7), in the Debug Adapter Protocol. The
// program is started by `elya debug` in a terminal, so that it can ask for things there, and connects
// back to this; what is said over that connection is runtime/debug.c's: a line each, tabs between.
// Nothing here is VS Code's, so test.js can be the editor.
const net = require("net");
const path = require("path");

const plain = (s) => s.replace(/\\(.)/g, (_, c) => (c === "n" ? "\n" : c === "t" ? "\t" : c === "r" ? "\r" : c));
const alike = (p) => (process.platform === "win32" ? path.resolve(p).toLowerCase() : path.resolve(p));

class Session {
  // `start(launch)` gives { command: [..], cwd, env } for a launch, or { wrong } with what to say.
  constructor(send, start) {
    this.send = send;
    this.start = start;
    this.seq = 1;
    this.asked = new Map(); // what was asked of the editor
    this.breaks = new Map(); // a file's path: { lines, ids }
    this.files = [];
    this.frames = [];
    this.vars = [];
    this.waiting = []; // answers about breakpoints that the program still owes
    this.stopped = false;
    this.over = false;
    this.nextBreak = 1;
  }
  event(event, body) { this.send({ seq: this.seq++, type: "event", event, body }); }
  answer(r, body, wrong) { this.send({ seq: this.seq++, type: "response", request_seq: r.seq, command: r.command, success: !wrong, message: wrong, body: wrong ? { error: { id: 1, format: wrong, showUser: true } } : body }); }
  ask(command, args) { const seq = this.seq++; return new Promise((done) => { this.asked.set(seq, done); this.send({ seq, type: "request", command, arguments: args }); }); }
  tell(line) { if (this.link && !this.link.destroyed) this.link.write(line + "\n"); }

  handle(m) {
    if (m.type === "response") { const f = this.asked.get(m.request_seq); this.asked.delete(m.request_seq); if (f) f(m); return; }
    if (m.type !== "request") return;
    const f = this["on_" + m.command];
    if (!f) return this.answer(m, undefined, `Elya's debugger does not know \`${m.command}\``);
    Promise.resolve(f.call(this, m, m.arguments || {})).catch((e) => this.answer(m, undefined, String((e && e.message) || e)));
  }

  on_initialize(r) {
    this.answer(r, { supportsConfigurationDoneRequest: true, supportsEvaluateForHovers: true, supportsTerminateRequest: true, supportsExceptionInfoRequest: true });
  }
  async on_launch(r, a) {
    const how = await this.start(a);
    if (this.over) return;
    if (how.wrong) { this.answer(r, undefined, how.wrong); return this.end(); }
    this.cwd = how.cwd;
    this.entry = !!a.stopOnEntry;
    this.server = net.createServer((s) => this.meet(s));
    await new Promise((done, not) => { this.server.once("error", not); this.server.listen(0, "127.0.0.1", done); });
    const env = { ...(how.env || {}), ELYA_DEBUG: String(this.server.address().port) };
    const got = await this.ask("runInTerminal", { kind: "integrated", title: "Elya: " + path.basename(a.program), cwd: how.cwd, args: how.command, env });
    if (!got.success) { this.answer(r, undefined, got.message || "the program could not be started in a terminal"); return this.end(); }
    this.answer(r);
    // Building takes a moment, the first time a minute or two.
    this.patience = setTimeout(() => { if (!this.link) this.end("Elya: the program did not start: the terminal says why.\n"); }, how.patience || 300000);
    if (this.patience.unref) this.patience.unref();
  }
  // The program is there. It waits for its breakpoints, which the editor sends after `initialized`.
  meet(s) {
    if (this.link) return s.destroy();
    this.link = s;
    clearTimeout(this.patience);
    this.server.close();
    s.setEncoding("utf8");
    s.setNoDelay(true);
    let rest = "";
    s.on("data", (d) => { rest += d; const ls = rest.split("\n"); rest = ls.pop(); for (const l of ls) this.said(l); });
    s.on("error", () => {});
    s.on("close", () => this.end());
  }
  said(line) {
    const w = line.split("\t");
    if (w[0] === "pid") this.pid = +w[1];
    else if (w[0] === "file") this.files[+w[1]] = path.resolve(this.cwd, plain(w[2]));
    else if (w[0] === "ready") this.event("initialized");
    else if (w[0] === "bound") { const f = this.waiting.shift(); if (f) f(+w[3]); }
    else if (w[0] === "stopped") { this.why = w[1]; this.more = plain(w[2] || ""); this.frames = []; this.vars = []; }
    else if (w[0] === "frame") this.frames.push({ file: +w[1], line: +w[2], name: w[3] });
    else if (w[0] === "var") this.vars.push({ name: w[1], value: plain(w[2]) });
    else if (w[0] === "waiting") {
      this.stopped = true;
      const first = !this.met; this.met = true;
      this.event("stopped", { reason: first && this.entry && this.why !== "breakpoint" ? "entry" : this.why, description: this.more ? "Failed" : undefined, text: this.more || undefined, threadId: 1, allThreadsStopped: true });
    } else if (w[0] === "ended") { this.code = +w[1]; }
  }
  end(say) {
    if (this.over) return;
    this.over = true;
    clearTimeout(this.patience);
    if (say) this.event("output", { category: "stderr", output: say });
    if (this.server) this.server.close();
    if (this.link) this.link.destroy();
    if (this.code !== undefined) this.event("exited", { exitCode: this.code });
    this.event("terminated");
  }

  bound(line) { return new Promise((done) => { this.waiting.push(done); this.tell(line); }); }
  async on_setBreakpoints(r, a) {
    const lines = (a.breakpoints || (a.lines || []).map((line) => ({ line }))).map((b) => b.line);
    const i = this.files.findIndex((f) => f && alike(f) === alike(a.source.path));
    if (!this.link || i < 0) return this.answer(r, { breakpoints: lines.map((line) => ({ verified: false, line, message: "not in the program that runs" })) });
    this.tell("clear " + i);
    const got = await Promise.all(lines.map((l) => this.bound(`b ${i} ${l}`)));
    this.answer(r, { breakpoints: got.map((l, k) => (l ? { verified: true, line: l } : { verified: false, line: lines[k], message: "no statement here or after it" })) });
  }
  on_setExceptionBreakpoints(r) { this.answer(r, {}); }
  on_configurationDone(r) { this.answer(r); this.tell(this.entry ? "s" : "c"); }
  on_threads(r) { this.answer(r, { threads: [{ id: 1, name: "the program" }] }); }
  on_stackTrace(r, a) {
    const from = a.startFrame || 0;
    const all = this.frames.map((f, i) => ({ id: i + 1, name: f.name, line: f.line, column: 1, source: { name: path.basename(this.files[f.file] || "?"), path: this.files[f.file] } }));
    this.answer(r, { stackFrames: all.slice(from, a.levels ? from + a.levels : undefined), totalFrames: all.length });
  }
  on_scopes(r, a) { this.answer(r, { scopes: [{ name: "Locals", presentationHint: "locals", variablesReference: a.frameId === 1 ? 1 : 2, expensive: false }] }); }
  on_variables(r, a) { this.answer(r, { variables: a.variablesReference === 1 && this.why === "exception" ? [{ name: "not kept", value: "a failure does not say its values: put a breakpoint on this line", variablesReference: 0 }] : a.variablesReference === 1 ? this.vars.map((v) => ({ name: v.name, value: v.value, variablesReference: 0 })) : [{ name: "not kept", value: "its values can be seen when the program stops in it", variablesReference: 0 }] }); }
  on_evaluate(r, a) {
    const v = this.stopped && (a.frameId === undefined || a.frameId === 1) && this.vars.find((x) => x.name === a.expression.trim());
    if (v) this.answer(r, { result: v.value, variablesReference: 0 });
    else this.answer(r, undefined, "only a name that can be seen here has a value");
  }
  on_exceptionInfo(r) { this.answer(r, { exceptionId: this.more || "failed", description: "", breakMode: "always" }); }
  go(r, c, body) { this.stopped = false; this.answer(r, body); this.tell(c); }
  on_continue(r) { this.go(r, "c", { allThreadsContinued: true }); }
  on_next(r) { this.go(r, "n"); }
  on_stepIn(r) { this.go(r, "s"); }
  on_stepOut(r) { this.go(r, "o"); }
  on_pause(r) { this.answer(r); if (!this.stopped) this.tell("pause"); }
  kill() { if (this.pid && this.link && !this.link.destroyed) { try { process.kill(this.pid); } catch (e) { /* it has gone */ } } }
  on_terminate(r) { this.answer(r); this.kill(); this.end(); }
  on_disconnect(r) { this.answer(r); this.kill(); this.end(); }
}
module.exports = { Session };
