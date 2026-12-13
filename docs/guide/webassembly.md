# WebAssembly

The compiler in Elya (`elya` from a release, or `scripts/bootstrap.sh`) can
build a program as a WebAssembly module, which runs in node (and, with a
small loader, in a browser). You need `clang`, `wasm-ld` (LLVM's linker)
and `node`.

```sh
elya build hello.elya --target wasm32
node lib/boards/wasm32/run.mjs hello.wasm
```

(`lib/boards` is beside a release's `bin`; in the repository it is
`crates/codegen/boards`.)

Everything that runs on its own works: data, effects and handlers,
closures, deep recursion, floats, strings. What a WebAssembly host does
not give is not there yet: files, command-line arguments, standard input,
running other programs, the environment and C functions.

A module asks its host for three functions, from the import module `elya`:
`write(stream, pointer, length)` (stream 1 is stdout, 2 stderr; the bytes
are in the module's `memory`), `exit(code)`, which must not return (throw
from it), and `now_ms()`, the clock. It exports `memory` and `_start`,
which runs the program. `run.mjs` is a complete example.
