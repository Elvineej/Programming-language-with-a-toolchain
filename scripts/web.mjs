// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// The browser loader, crates/codegen/boards/wasm32/web.mjs (spec
// 2026-12-15-elya-web-loader): golden programs that scripts/wasm.sh runs
// under node, built with `--target wasm32` and run in Chromium through
// web.mjs's `run`, in a worker, must print their expected stdout and end
// with their expected status. Every Nth eligible program (N = 1 for all).
// A program that recurses deeper than the browser's own stack allows (a
// browser gives no way to make it larger, as node's run.mjs does) is
// counted apart, named, and does not fail the check: it is the guide's
// stated limit, not a wrong answer.
// Needs clang, wasm-ld, node and Playwright with its Chromium.
//
//   node scripts/web.mjs <elya> [N]
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync, copyFileSync, existsSync } from "node:fs";
import { createServer } from "node:http";
import { tmpdir } from "node:os";
import { join, resolve, dirname } from "node:path";
import { fileURLToPath } from "node:url";
import { createRequire } from "node:module";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const elya = resolve(process.argv[2] || "");
const every = Number(process.argv[3] || "1");
if (!process.argv[2]) { console.error("usage: node scripts/web.mjs <elya> [N]"); process.exit(2); }
const host = /io\.read_file|io\.write_file|io\.file_exists|io\.read_stdin|io\.arg|io\.run|io\.os|io\.exe_path|io\.set_env|io\.remove_file|time\.|mmio\.|irq\.|extern /;
const golden = join(root, "tests/golden");
const notWasm = new Set(readFileSync(join(golden, "NOT_WASM"), "utf8").split("\n").filter(Boolean));
const names = [];
for (const dir of ["", "elya-only/"]) {
  for (const f of readdirSync(join(golden, dir)).filter((f) => f.endsWith(".elya")).sort()) {
    const name = dir + f;
    const expect = readFileSync(join(golden, name.replace(/\.elya$/, ".expect")), "utf8");
    const head = expect.split("\n")[0].split(" ");
    if (head.length > 4 && head[4] === "stderr" && head[5] !== "0") continue;
    if (head.includes("diagnostics") && head[head.indexOf("diagnostics") + 1] !== "0") continue;
    if (host.test(readFileSync(join(golden, name), "utf8")) || notWasm.has(name)) continue;
    names.push(name);
  }
}
const picked = names.filter((_, i) => i % every === 0);
const work = mkdtempSync(join(tmpdir(), "elya-web-"));
copyFileSync(join(root, "crates/codegen/boards/wasm32/web.mjs"), join(work, "web.mjs"));
writeFileSync(join(work, "index.html"), "<!doctype html><meta charset=utf-8><script type=module>import { run } from './web.mjs'; window.elyaRun = run; window.ready = true;</script>");
const wants = {};
picked.forEach((name, i) => {
  const expect = readFileSync(join(golden, name.replace(/\.elya$/, ".expect")));
  const nl = expect.indexOf(10);
  const head = expect.subarray(0, nl).toString().split(" ");
  const n = Number(head[3]);
  wants[i] = { name, status: Number(head[1]), out: expect.subarray(nl + 1, nl + 1 + n).toString() };
  execFileSync(elya, ["build", join(golden, name), "--target", "wasm32", "-o", join(work, i + ".wasm")], { cwd: root, stdio: "ignore" });
});
const server = createServer((req, res) => {
  const p = join(work, decodeURIComponent(req.url.split("?")[0]));
  if (!existsSync(p)) { res.statusCode = 404; res.end(); return; }
  const type = p.endsWith(".mjs") ? "text/javascript" : p.endsWith(".wasm") ? "application/wasm" : "text/html";
  res.setHeader("Content-Type", type);
  res.end(readFileSync(p));
});
await new Promise((r) => server.listen(0, "127.0.0.1", r));
const require = createRequire(import.meta.url);
const { chromium } = require("playwright");
const browser = await chromium.launch();
const page = await browser.newPage();
await page.goto(`http://127.0.0.1:${server.address().port}/index.html`);
await page.waitForFunction(() => window.ready === true);
let agree = 0, differ = 0, deep = 0;
for (const [i, want] of Object.entries(wants)) {
  const got = await page.evaluate(async (i) => {
    let out = "", err = "";
    const code = await window.elyaRun(`${i}.wasm`, { stdout: (s) => { out += s; }, stderr: (s) => { err += s; } });
    return { code, out, err };
  }, i);
  if (got.code === want.status && got.out === want.out) agree++;
  else if (/call stack/i.test(got.err)) { deep++; console.log(`web: ${want.name}: deeper than the browser's stack`); }
  else { differ++; console.log(`web: ${want.name}: status ${got.code} (want ${want.status})${got.out === want.out ? "" : ", stdout differs"}`); }
}
await browser.close();
server.close();
rmSync(work, { recursive: true, force: true });
console.log(`web: ${agree} agree, ${differ} differ, ${deep} deeper than the browser's stack`);
process.exit(differ === 0 ? 0 : 1);
