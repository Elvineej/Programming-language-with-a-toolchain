# `build --target wasm32` (spec 2026-12-13-elya-webassembly) makes a
# WebAssembly module, `<stem>.wasm` by default, which node runs with the
# board's run.mjs; its exit status comes through.
printf 'pub fn main() {\n  io.println("hello from WebAssembly")\n  io.eprintln("and its stderr")\n  io.exit(3)\n}\n' > w.elya
"$ELYA" build w.elya --target wasm32 > said
echo "status $?"
cat said
lib=$(dirname "$(dirname "$ELYA")")/lib/boards
[ -d "$lib" ] || lib=$(dirname "$ELYA")/../../crates/codegen/boards
node "$lib/wasm32/run.mjs" w.wasm
echo "status $?"
