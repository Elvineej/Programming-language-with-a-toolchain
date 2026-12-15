# Elya: running WebAssembly in a browser

Date: 2026-12-15. Roadmap: the WebAssembly back end's follow-up "a browser
loader", the foundation for web rendering (graphics roadmap step 6).

## L1 The loader

`crates/codegen/boards/wasm32/web.mjs` (shipped in a release's
`lib/boards/wasm32/`), an ES module with one export:
`run(module, { stdout, stderr, worker })`. It gives a module the three
imports spec 2026-12-13-elya-webassembly W2 names (`elya.write`, `exit`,
`now_ms`): output decoded as UTF-8 a piece at a time (a character split
across two writes is joined), `exit` thrown and caught, a trap reported on
stderr with status 1, as `run.mjs` does.

## L2 A worker

By default the program runs in a module worker made from `web.mjs` itself,
so a long program does not freeze the page; output comes back as messages.
`worker: false` runs it on the page's thread (for a page that wants to
draw from it later, when drawing exists).

## L3 The stack

A browser's JavaScript stack, which WebAssembly's calls share, is about a
megabyte and a page cannot raise it (node's `run.mjs` asks for a gigabyte).
A deep non-tail recursion stops with "Maximum call stack size exceeded":
stated in the guide, and counted apart by the check, which names each such
program. Tail calls (`-mtail-call`) are not limited.

## Check

`node scripts/web.mjs <elya> [N]`: every Nth program `scripts/wasm.sh` runs
(N = 1, all), built for wasm32 and run in Chromium through `run`, in a
worker, must print its expected stdout and status. Needs Playwright's
Chromium; run locally, not yet in CI.
