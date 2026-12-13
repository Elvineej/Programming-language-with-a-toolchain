# WebAssembly

Status: W1-W4 built, in the compiler in Elya only. The long roadmap's
"WebAssembly backend": the first step to Elya in a browser (web rendering
comes later, on top).

## W1. The target

`elya build prog.elya --target wasm32` (default output `prog.wasm`): the
back end's IR through the board pass for `wasm32`, clang for
`wasm32-unknown-unknown` with tail calls (`-mtail-call`), the runtime
freestanding, the boards' `mem.c` and the platform's `board.c`, linked by
`wasm-ld --no-entry` with a 256 MiB stack. `--link` arguments go to
wasm-ld.

The board pass: WebAssembly's LLVM back end has no `tailcc`, but with tail
calls on, a call marked `tail` in tail position becomes `return_call`
whatever the two signatures (a WebAssembly call leaves nothing of the
caller's to pop). So every `tailcc` goes and `musttail` (which LLVM checks
for matching signatures) becomes `tail`; every function is `nounwind`.
The 128-bit multiply the overflow checks use (`__multi3`) is in the
platform file, as no compiler-rt is assumed.

## W2. The platform

`crates/codegen/boards/wasm32/board.c`: writing, stopping and the clock
are imports from the module `elya` (`write(stream, ptr, len)`,
`exit(code)`, `now_ms()`); sleeping waits on the clock; no interrupts. The
module's `_start` grows its memory to 1 GiB, gives what lies past its data
and stack to the collector, and runs `main`.

## W3. Running it

`node crates/codegen/boards/wasm32/run.mjs prog.wasm` (in a release,
`lib/boards/wasm32/run.mjs`): the module runs in a worker whose stack is
1 GiB, as the native runtime runs `main` on a thread of its own, so deep
recursion (a million frames) works; output to stdout and stderr, the
program's status as node's. A page can give the same three imports.

## W4. Checked

`scripts/wasm.sh <elya>`: every golden program the host runs to an end
with nothing on stderr and that asks nothing a WebAssembly host lacks
(files, arguments, input, processes, the environment, the clock, device
registers, interrupts, C functions), built for wasm32 and run under node,
prints its expected stdout and ends with its expected status. On the
first run all 1,067 that the back end builds agreed; the six it refuses by
name (NOT_SELFHOSTED's) are listed in `tests/golden/NOT_WASM`.
`tests/cli/wasm_build.sh`: a build, its default name, stdout, stderr and
`io.exit`'s status through node. The release workflow runs `wasm.sh` on
Linux; CI installs `lld-18` for `wasm-ld`.

## Not yet

A browser loader and the web: drawing (the roadmap's graphics as an
effect) and the DOM; arguments and files through WASI; `run --target
wasm32`.
