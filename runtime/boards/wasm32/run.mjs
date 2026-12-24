// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
// Runs an Elya program built for WebAssembly (`elya build --target wasm32`)
// under node: `node run.mjs program.wasm`. Its output goes to stdout and
// stderr, its `io.exit` status is node's. It runs in a worker whose stack is
// large, as the native runtime runs `main` on a thread of its own (spec
// 2026-12-13-elya-webassembly W3). A program with a window needs a page
// (web.mjs); here it does ELYA_HEADLESS frames unseen, for tests, or none.
import { readFileSync } from "node:fs";
import { Worker, isMainThread, workerData, parentPort } from "node:worker_threads";
if (isMainThread) {
  const w = new Worker(new URL(import.meta.url), { workerData: process.argv[2], resourceLimits: { stackSizeMb: 1024 }, stdout: false, stderr: false });
  w.on("message", (code) => { process.exitCode = code; });
  w.on("error", (e) => { console.error("elya: " + e.message); process.exitCode = 1; });
} else {
  const bytes = readFileSync(workerData);
  let memory;
  class Exit { constructor(c) { this.code = c; } }
  const imports = { elya: {
    write(stream, p, n) { const b = Buffer.from(new Uint8Array(memory.buffer, p, n)); (stream === 2 ? process.stderr : process.stdout).write(b); },
    exit(code) { throw new Exit(code); },
    now_ms() { return Date.now(); },
    open() { if (!process.env.ELYA_HEADLESS) { process.stderr.write("elya: window: only on a page (web.mjs)\n"); throw new Exit(1); } },
    show() {},
    input() { return 0; },
    card() { return 0; },
    shade() { return 0; },
    array() { return 0; },
    list() {},
  } };
  const { instance } = await WebAssembly.instantiate(bytes, imports);
  memory = instance.exports.memory;
  let code = 0;
  try {
    instance.exports._start();
    for (let n = Number(process.env.ELYA_HEADLESS); n > 0 && instance.exports.elya_frame(); n--);
  }
  catch (e) { if (e instanceof Exit) code = e.code; else { process.stderr.write("elya: " + e.message + "\n"); code = 1; } }
  parentPort.postMessage(code);
}
