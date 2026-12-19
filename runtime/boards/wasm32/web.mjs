// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
// Runs an Elya program built for WebAssembly (`elya build --target wasm32`)
// in a browser (spec 2026-12-15-elya-web-loader):
//
//   import { run } from "./web.mjs";
//   const code = await run("hello.wasm", { stdout: (s) => out.textContent += s });
//
// `run(module, options)` takes the module's URL (or its bytes) and resolves
// to its exit status. `options.stdout` and `options.stderr` get the output
// as text, a piece at a time; by default it goes to the console. The program
// runs in a worker, so the page does not wait on it; `options.worker: false`
// runs it on the page's own thread instead.
const isWorker = typeof WorkerGlobalScope !== "undefined" && self instanceof WorkerGlobalScope;

class Exit { constructor(code) { this.code = code; } }

// Runs `bytes`, giving output to `out(stream, text)`; returns the status.
async function start(bytes, out) {
  let memory;
  const decoders = { 1: new TextDecoder(), 2: new TextDecoder() };
  const imports = { elya: {
    write(stream, p, n) {
      const s = stream === 2 ? 2 : 1;
      out(s, decoders[s].decode(new Uint8Array(memory.buffer, p, n).slice(), { stream: true }));
    },
    exit(code) { throw new Exit(code); },
    now_ms() { return Date.now(); },
  } };
  const { instance } = await WebAssembly.instantiate(bytes, imports);
  memory = instance.exports.memory;
  try { instance.exports._start(); return 0; }
  catch (e) {
    if (e instanceof Exit) return e.code;
    out(2, "elya: " + (e && e.message ? e.message : String(e)) + "\n");
    return 1;
  }
}

async function bytesOf(module) {
  if (module instanceof ArrayBuffer || ArrayBuffer.isView(module)) return module;
  const r = await fetch(module);
  if (!r.ok) throw new Error("elya: cannot fetch " + module + ": " + r.status);
  return await r.arrayBuffer();
}

export async function run(module, options = {}) {
  const stdout = options.stdout || ((s) => console.log(s));
  const stderr = options.stderr || ((s) => console.error(s));
  const bytes = await bytesOf(module);
  if (options.worker === false) {
    return await start(bytes, (s, t) => (s === 2 ? stderr : stdout)(t));
  }
  return await new Promise((resolve, reject) => {
    const w = new Worker(new URL(import.meta.url), { type: "module" });
    w.onmessage = (m) => {
      const d = m.data;
      if (d.kind === "out") (d.stream === 2 ? stderr : stdout)(d.text);
      else { w.terminate(); resolve(d.code); }
    };
    w.onerror = (e) => { w.terminate(); reject(new Error("elya: " + e.message)); };
    w.postMessage(bytes, [bytes instanceof ArrayBuffer ? bytes : bytes.buffer]);
  });
}

if (isWorker) {
  self.onmessage = async (m) => {
    const code = await start(m.data, (stream, text) => { if (text) self.postMessage({ kind: "out", stream, text }); });
    self.postMessage({ kind: "done", code });
  };
}
