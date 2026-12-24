# WebAssembly

The compiler in Elya (`elya` from a release, or `scripts/bootstrap.sh`) can
build a program as a WebAssembly module, which runs in node and in a
browser. You need `clang`, `wasm-ld` (LLVM's linker)
and `node`.

```sh
elya build hello.elya --target wasm32
node lib/boards/wasm32/run.mjs hello.wasm
```

(`lib/boards` is beside a release's `bin`; in the repository it is
`runtime/boards`.)

Everything that runs on its own works: data, effects and handlers,
closures, deep recursion, floats, strings. What a WebAssembly host does
not give is not there yet: files, command-line arguments, standard input,
running other programs, the environment and C functions.

A module asks its host for three functions, from the import module `elya`:
`write(stream, pointer, length)` (stream 1 is stdout, 2 stderr; the bytes
are in the module's `memory`), `exit(code)`, which must not return (throw
from it), and `now_ms()`, the clock. It exports `memory` and `_start`,
which runs the program. `run.mjs` is a complete example.

A program with a window ([drawing](drawing.md)) asks for three more, `open(title, width, height)`,
`show(pixels, width, height)` and `input(k)`, and its `_start` comes back. The host then calls the export
`elya_frame` for each frame, as long as that gives 1. `web.mjs` does all this.

## In a browser

`web.mjs`, beside `run.mjs`, runs a module in a page. Serve it and the
`.wasm` from the same place (a browser will not load modules from a
`file://` page), then:

```html
<pre id="out"></pre>
<script type="module">
  import { run } from "./web.mjs";
  const out = document.getElementById("out");
  const code = await run("hello.wasm", { stdout: (s) => { out.textContent += s; } });
  console.log("exit status", code);
</script>
```

`run(module, options)` takes the module's URL (or its bytes) and resolves
to its exit status. `stdout` and `stderr` get the output as text, a piece at
a time (the console, if not given). The program runs in a worker, so the
page stays responsive; `worker: false` runs it on the page's own thread.

A browser's stack is smaller than node's, and a page cannot make it
larger: a program that recurses tens of thousands of calls deep without a
tail call (a handler resumed inside a deep recursion, say) stops with
"Maximum call stack size exceeded". Loops written as tail calls are not
limited.

