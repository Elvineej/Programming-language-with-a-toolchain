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
// until the page is left, so `run` resolves only if it stops. It draws on the graphics
// card by WebGL where there is one; `options.card: false` leaves that out.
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

// The graphics card's part (spec 2026-12-24-elya-shader), on a canvas of its own that
// the window's is given a copy of; null where the page has none. What it cannot do
// throws, and the program is then told to draw for itself.
function card(w, h) {
  let canvas, gl;
  try {
    canvas = typeof OffscreenCanvas !== "undefined" ? new OffscreenCanvas(w, h) : Object.assign(document.createElement("canvas"), { width: w, height: h });
    gl = canvas.getContext("webgl2", { antialias: false, alpha: false, preserveDrawingBuffer: true });
  } catch {}
  if (!gl) return null;
  const head = "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp isampler2D;\n";
  const made = (vertex, fragment) => {
    const p = gl.createProgram();
    for (const [kind, text] of [[gl.VERTEX_SHADER, vertex], [gl.FRAGMENT_SHADER, fragment]]) {
      const s = gl.createShader(kind);
      gl.shaderSource(s, head + text);
      gl.compileShader(s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS) && !gl.isContextLost()) throw new Error("shader: " + gl.getShaderInfoLog(s));
      gl.attachShader(p, s);
    }
    gl.bindAttribLocation(p, 0, "at");
    gl.bindAttribLocation(p, 1, "tint");
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS) && !gl.isContextLost()) throw new Error("shader: " + gl.getProgramInfoLog(p));
    return p;
  };
  const shaders = new Map();
  const kept = [];
  let shapes, corners;
  return {
    canvas,
    shade(text, words, arrays) {
      let p = shaders.get(text);
      if (!p) shaders.set(text, p = made("void main() { gl_Position = vec4(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0, 0.0, 1.0); }", text));
      gl.viewport(0, 0, w, h);
      gl.disable(gl.DEPTH_TEST);
      gl.bindVertexArray(null);
      gl.useProgram(p);
      if (words.length) gl.uniform1iv(gl.getUniformLocation(p, "u"), words);
      gl.uniform2f(gl.getUniformLocation(p, "size"), w, h);
      // Each array is a picture of whole numbers, 2,048 in a row; one that is the same as before is there still.
      arrays.forEach((a, i) => {
        gl.activeTexture(gl.TEXTURE0 + i);
        kept[i] ||= gl.createTexture();
        gl.bindTexture(gl.TEXTURE_2D, kept[i]);
        if (a.data) {
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
          gl.texImage2D(gl.TEXTURE_2D, 0, gl.R32I, 2048, a.data.length / 2048, 0, gl.RED_INTEGER, gl.INT, a.data);
        }
        gl.uniform1i(gl.getUniformLocation(p, "a" + i), i);
        gl.uniform1i(gl.getUniformLocation(p, "a" + i + "n"), a.n);
      });
      gl.drawArrays(gl.TRIANGLES, 0, 3);
    },
    // As `elya_window_list` of runtime/opengl.c.
    list(xs, runs) {
      if (!shapes) {
        shapes = made("in vec4 at;\nin vec3 tint;\nout vec3 c;\nvoid main() { gl_Position = vec4(at.xy, 2.0 * at.z - at.w, at.w); gl_PointSize = 1.0; c = tint; }", "in vec3 c;\nout vec4 colour;\nvoid main() { colour = vec4(c, 1.0); }");
        corners = gl.createVertexArray();
        gl.bindVertexArray(corners);
        gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 4, gl.FLOAT, false, 28, 0);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, 28, 16);
      }
      gl.viewport(0, 0, w, h);
      gl.useProgram(shapes);
      gl.bindVertexArray(corners);
      gl.bufferData(gl.ARRAY_BUFFER, xs, gl.STREAM_DRAW);
      gl.enable(gl.DEPTH_TEST);
      gl.depthMask(true);
      gl.clearColor(0, 0, 0, 1);
      gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
      for (let i = 0, at = 0; i < runs.length; at += runs[i + 1], i += 2) {
        const [kind, many] = [runs[i], runs[i + 1]];
        if (kind === 0) {
          const c = (at + many - 1) * 7 + 4;
          gl.clearColor(xs[c], xs[c + 1], xs[c + 2], 1);
          gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
        } else {
          gl.depthFunc(kind === 1 ? gl.LESS : kind === 2 ? gl.LEQUAL : gl.ALWAYS);
          gl.depthMask(kind !== 3);
          gl.drawArrays(kind === 1 ? gl.TRIANGLES : kind === 2 ? gl.LINES : gl.POINTS, at, many);
          gl.depthMask(true);
        }
      }
    },
  };
}

// The page's part of a window: a canvas, and what the mouse and the keys do.
// `next(input)` has the program do its next frame.
function windowOn(canvas, title, w, h, next, carded) {
  if (!canvas) { canvas = document.createElement("canvas"); document.body.append(canvas); }
  canvas.width = w;
  canvas.height = h;
  canvas.tabIndex = 0; // so that it can have the keys
  if (!canvas.getAttribute("aria-label")) { canvas.setAttribute("role", "img"); canvas.setAttribute("aria-label", title); }
  const context = canvas.getContext("2d");
  let own = carded ? card(w, h) : null;
  const by = (f) => {
    if (!own) return;
    try { f(own); context.drawImage(own.canvas, 0, 0); }
    catch (e) { console.warn(e); own = null; }
  };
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
    next([input.x, input.y, input.buttons, keys, own ? 1 : 0]);
  };
  return {
    shade(text, words, arrays) { by((c) => c.shade(text, words, arrays)); },
    list(xs, runs) { by((c) => c.list(xs, runs)); },
    shown(pixels) { context.putImageData(new ImageData(new Uint8ClampedArray(pixels), w, h), 0, 0); },
    // The next frame when the screen is ready for it.
    again() { requestAnimationFrame(tick); },
  };
}

// Runs `bytes`, giving output to `out(stream, text)`; gives the status, or, for
// a program that goes on, a function that does a frame and gives the same.
// `page` has `open(title, w, h)`, `show(pixels)` and, for the graphics card,
// `shade(text, words, arrays)` and `list(corners, runs)`; `cards` is whether it may have one.
async function start(bytes, out, page, cards) {
  let memory, input = [0, 0, 0, 0, cards ? 1 : 0];
  const words = (p) => { const from = new Uint8Array(memory.buffer, p); return new TextDecoder().decode(from.slice(0, from.indexOf(0))); };
  const arrays = [], before = [];
  const decoders = { 1: new TextDecoder(), 2: new TextDecoder() };
  const imports = { elya: {
    write(stream, p, n) {
      const s = stream === 2 ? 2 : 1;
      out(s, decoders[s].decode(new Uint8Array(memory.buffer, p, n).slice(), { stream: true }));
    },
    exit(code) { throw new Exit(code); },
    now_ms() { return Date.now(); },
    open(title, w, h) {
      page.open(words(title), w, h);
    },
    // Each colour is a whole word, red * 65536 + green * 256 + blue.
    show(p, w, h) {
      const from = new Uint32Array(memory.buffer, p, w * h * 2), to = new Uint32Array(w * h);
      for (let i = 0; i < to.length; i++) { const c = from[i * 2]; to[i] = 0xff000000 | (c & 255) << 16 | c & 0xff00 | c >> 16 & 255; }
      page.show(to.buffer);
    },
    input(k) { return input[k]; },
    card() { return input[4]; },
    // An array a shader reads: doubles (`D`) as floats, floats (`S`), whole numbers (`I`).
    array(i, p, n, kind) {
      const rows = Math.max(1, Math.ceil(n / 2048)), k = String.fromCharCode(kind);
      if (!input[4] || rows > 2048) return 0;
      const raw = new Uint32Array(memory.buffer, p, k === "S" ? n : 2 * n);
      let mark = kind;
      for (let j = 0; j < raw.length; j++) mark = Math.imul(mark ^ raw[j], 0x01000193) ^ mark >>> 13;
      arrays.length = i;
      if (before[i] && before[i].n === n && before[i].mark === mark) { arrays.push({ n }); return 1; }
      const data = new Int32Array(rows * 2048);
      if (k === "D") new Float32Array(data.buffer).set(new Float64Array(memory.buffer, p, n));
      else if (k === "S") data.set(new Int32Array(memory.buffer, p, n));
      else for (let j = 0; j < n; j++) { data[j] = raw[2 * j]; if (raw[2 * j + 1] !== (data[j] < 0 ? 0xffffffff : 0)) return 0; }
      before[i] = { n, mark };
      arrays.push({ n, data });
      return 1;
    },
    shade(text, p, n) {
      if (!input[4]) return 0;
      const t = words(text);
      page.shade(t, new Int32Array(memory.buffer, p, n).slice(), /isampler2D a0;/.test(t) ? arrays.splice(0) : []);
      return 1;
    },
    list(p, n, r, m) { page.list(new Float32Array(memory.buffer, p, n).slice(), Array.from(new BigInt64Array(memory.buffer, r, m), Number)); },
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

// Whether pages here have a card for it at all.
function cards() { try { return !!card(1, 1); } catch { return false; } }

export async function run(module, options = {}) {
  const stdout = options.stdout || ((s) => console.log(s));
  const stderr = options.stderr || ((s) => console.error(s));
  const bytes = await bytesOf(module);
  if (options.worker === false) {
    return await new Promise((resolve) => {
      let w, frame;
      const go = (r) => { if (typeof r === "function") { frame = r; w.again(); } else resolve(r); };
      start(bytes, (s, t) => (s === 2 ? stderr : stdout)(t), {
        open(title, width, height) { w = windowOn(options.canvas, title, width, height, (input) => go(frame(input)), options.card !== false); },
        show(pixels) { w.shown(pixels); },
        shade(text, words, arrays) { w.shade(text, words, arrays); },
        list(xs, runs) { w.list(xs, runs); },
      }, options.card !== false && cards()).then(go);
    });
  }
  return await new Promise((resolve, reject) => {
    const w = new Worker(new URL(import.meta.url), { type: "module" });
    let shown;
    w.onmessage = (m) => {
      const d = m.data;
      if (d.kind === "out") (d.stream === 2 ? stderr : stdout)(d.text);
      else if (d.kind === "open") shown = windowOn(options.canvas, d.title, d.w, d.h, (input) => w.postMessage({ input }), options.card !== false);
      else if (d.kind === "show") shown.shown(d.pixels);
      else if (d.kind === "shade") shown.shade(d.text, d.words, d.arrays);
      else if (d.kind === "list") shown.list(d.xs, d.runs);
      else if (d.kind === "again") shown.again();
      else { w.terminate(); resolve(d.code); }
    };
    w.onerror = (e) => { w.terminate(); reject(new Error("elya: " + e.message)); };
    w.postMessage({ bytes, cards: options.card !== false && cards() }, [bytes instanceof ArrayBuffer ? bytes : bytes.buffer]);
  });
}

if (isWorker) {
  let frame;
  const go = (r) => {
    if (typeof r === "function") { frame = r; self.postMessage({ kind: "again" }); } else self.postMessage({ kind: "done", code: r });
  };
  self.onmessage = async (m) => {
    if (frame) { go(frame(m.data.input)); return; }
    go(await start(m.data.bytes, (stream, text) => { if (text) self.postMessage({ kind: "out", stream, text }); }, {
      open(title, w, h) { self.postMessage({ kind: "open", title, w, h }); },
      show(pixels) { self.postMessage({ kind: "show", pixels }, [pixels]); },
      shade(text, words, arrays) { self.postMessage({ kind: "shade", text, words, arrays }); },
      list(xs, runs) { self.postMessage({ kind: "list", xs, runs }, [xs.buffer]); },
    }, m.data.cards));
  };
}
