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
//
// A program with a window (std/window.elya; spec 2026-12-24-elya-window) draws in
// `options.canvas`, or in a canvas added at the end of the page. It goes on
// until the page is left, so `run` resolves only if it stops.
const isWorker = typeof WorkerGlobalScope !== "undefined" && self instanceof WorkerGlobalScope;

class Exit { constructor(code) { this.code = code; } }

// The keys' places in `runtime/window.c`.
const names = ["ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown", "Space", "Enter", "Escape", "Shift", "Control", "Tab", "Backspace"];
function place(code) {
  if (/^Key[A-Z]$/.test(code)) return code.charCodeAt(3) - 65;
  if (/^Digit[0-9]$/.test(code)) return 26 + code.charCodeAt(5) - 48;
  const i = names.indexOf(code.replace(/^(Shift|Control)(Left|Right)$/, "$1").replace("NumpadEnter", "Enter"));
  return i < 0 ? -1 : 36 + i;
}

// The page's part of a window: a canvas, and what the mouse and the keys do.
// `next(input)` has the program do its next frame.
function windowOn(canvas, title, w, h, next) {
  if (!canvas) { canvas = document.createElement("canvas"); document.body.append(canvas); }
  canvas.width = w;
  canvas.height = h;
  canvas.tabIndex = 0; // so that it can have the keys
  if (!canvas.getAttribute("aria-label")) { canvas.setAttribute("role", "img"); canvas.setAttribute("aria-label", title); }
  const context = canvas.getContext("2d");
  const input = { x: 0, y: 0, buttons: 0, keys: new Set(), struck: new Set() };
  const at = (e) => {
    const r = canvas.getBoundingClientRect();
    if (r.width && r.height) { input.x = Math.floor((e.clientX - r.left) * w / r.width); input.y = Math.floor((e.clientY - r.top) * h / r.height); }
  };
  const bit = (e) => (e.button === 0 ? 1 : e.button === 2 ? 2 : 0);
  canvas.addEventListener("pointermove", at);
  canvas.addEventListener("pointerdown", (e) => { at(e); input.buttons |= bit(e); canvas.focus(); try { canvas.setPointerCapture(e.pointerId); } catch {} });
  canvas.addEventListener("pointerup", (e) => { at(e); input.buttons &= ~bit(e); });
  canvas.addEventListener("pointercancel", () => { input.buttons = 0; });
  canvas.addEventListener("contextmenu", (e) => e.preventDefault());
  canvas.addEventListener("keydown", (e) => {
    const k = place(e.code);
    // Tab still leaves the canvas, and the browser keeps its own shortcuts.
    if (k < 0 || e.ctrlKey && k !== 44 || e.metaKey || e.altKey) return;
    if (k !== 45) e.preventDefault();
    if (!e.repeat) { input.keys.add(k); input.struck.add(k); }
  });
  canvas.addEventListener("keyup", (e) => { input.keys.delete(place(e.code)); });
  canvas.addEventListener("blur", () => { input.keys.clear(); input.buttons = 0; });
  const tick = () => {
    const keys = [...new Set([...input.keys, ...input.struck])].reduce((t, k) => t + 2 ** k, 0);
    input.struck.clear();
    next([input.x, input.y, input.buttons, keys]);
  };
  return {
    shown(pixels) { context.putImageData(new ImageData(new Uint8ClampedArray(pixels), w, h), 0, 0); },
    // The next frame when the screen is ready for it.
    again() { requestAnimationFrame(tick); },
  };
}

// Runs `bytes`, giving output to `out(stream, text)`; gives the status, or, for
// a program that goes on, a function that does a frame and gives the same.
// `page` has `open(title, w, h)` and `show(pixels)`.
async function start(bytes, out, page) {
  let memory, input = [0, 0, 0, 0];
  const decoders = { 1: new TextDecoder(), 2: new TextDecoder() };
  const imports = { elya: {
    write(stream, p, n) {
      const s = stream === 2 ? 2 : 1;
      out(s, decoders[s].decode(new Uint8Array(memory.buffer, p, n).slice(), { stream: true }));
    },
    exit(code) { throw new Exit(code); },
    now_ms() { return Date.now(); },
    open(title, w, h) {
      const from = new Uint8Array(memory.buffer, title);
      page.open(new TextDecoder().decode(from.slice(0, from.indexOf(0))), w, h);
    },
    // Each colour is a whole word, red * 65536 + green * 256 + blue.
    show(p, w, h) {
      const from = new Uint32Array(memory.buffer, p, w * h * 2), to = new Uint32Array(w * h);
      for (let i = 0; i < to.length; i++) { const c = from[i * 2]; to[i] = 0xff000000 | (c & 255) << 16 | c & 0xff00 | c >> 16 & 255; }
      page.show(to.buffer);
    },
    input(k) { return input[k]; },
  } };
  const { instance } = await WebAssembly.instantiate(bytes, imports);
  memory = instance.exports.memory;
  const guarded = (f) => {
    try { return f(); }
    catch (e) {
      if (e instanceof Exit) return e.code;
      out(2, "elya: " + (e && e.message ? e.message : String(e)) + "\n");
      return 1;
    }
  };
  const frame = (now) => { input = now; return guarded(() => (instance.exports.elya_frame() ? frame : 0)); };
  // `_start` comes back only when the program goes on.
  return guarded(() => { instance.exports._start(); return frame; });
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
    return await new Promise((resolve) => {
      let w, frame;
      const go = (r) => { if (typeof r === "function") { frame = r; w.again(); } else resolve(r); };
      start(bytes, (s, t) => (s === 2 ? stderr : stdout)(t), {
        open(title, width, height) { w = windowOn(options.canvas, title, width, height, (input) => go(frame(input))); },
        show(pixels) { w.shown(pixels); },
      }).then(go);
    });
  }
  return await new Promise((resolve, reject) => {
    const w = new Worker(new URL(import.meta.url), { type: "module" });
    let shown;
    w.onmessage = (m) => {
      const d = m.data;
      if (d.kind === "out") (d.stream === 2 ? stderr : stdout)(d.text);
      else if (d.kind === "open") shown = windowOn(options.canvas, d.title, d.w, d.h, (input) => w.postMessage({ input }));
      else if (d.kind === "show") shown.shown(d.pixels);
      else if (d.kind === "again") shown.again();
      else { w.terminate(); resolve(d.code); }
    };
    w.onerror = (e) => { w.terminate(); reject(new Error("elya: " + e.message)); };
    w.postMessage(bytes, [bytes instanceof ArrayBuffer ? bytes : bytes.buffer]);
  });
}

if (isWorker) {
  let frame;
  const go = (r) => {
    if (typeof r === "function") { frame = r; self.postMessage({ kind: "again" }); } else self.postMessage({ kind: "done", code: r });
  };
  self.onmessage = async (m) => {
    if (frame) { go(frame(m.data.input)); return; }
    go(await start(m.data, (stream, text) => { if (text) self.postMessage({ kind: "out", stream, text }); }, {
      open(title, w, h) { self.postMessage({ kind: "open", title, w, h }); },
      show(pixels) { self.postMessage({ kind: "show", pixels }, [pixels]); },
    }));
  };
}
