// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// What the built-in functions are for, in a line each: `name: [type, text]`. The type is
// given here where the one the compiler showed in a program was of that program only.
const h = {
  "io.println": [, "Prints the text and goes to the next line."],
  "io.eprintln": [, "Prints the text to the error output and goes to the next line."],
  "io.read_line": [, "Waits for a line typed by the user and gives it with its end; an empty text when there is no more. `input(\"Name?\")` asks and gives a clean text; `input.whole` a number."],
  "io.read_stdin": [, "Everything there is on the input, to its end."],
  "io.read_file": [, "The whole of a text file. The program stops if it is not there: see `io.file_exists`."],
  "io.write_file": [, "Writes a text file: its path, then its text. What was in it goes."],
  "io.file_exists": [, "Whether there is a file with this path."],
  "io.remove_file": ["fn(String) / {IO} -> Unit", "Removes a file, for good."],
  "io.arg": [, "What was given to the program after `--`: `io.arg(0)` is the first."],
  "io.arg_count": [, "How many arguments the program was given."],
  "io.exit": [, "Ends the program with this status: 0 for all well."],
  "io.run": ["fn(String) / {IO} -> Int", "Runs another program and gives its status. The program and each argument are on a line of their own."],
  "io.os": ["fn() / {IO} -> String", "`windows`, `linux` or `macos`."],
  "io.exe_path": ["fn() / {IO} -> String", "Where this program's own file is."],
  "io.set_env": ["fn(String, String) / {IO} -> Unit", "Sets an environment variable for this program and those it runs."],
  "time.now_ms": [, "The time, in milliseconds since 1970."],
  "time.sleep_ms": [, "Waits this many milliseconds."],
  "int.to_string": [, "The number as text."],
  "int.and": [, "Bit by bit: 1 where both have 1."], "int.or": [, "Bit by bit: 1 where either has 1."],
  "int.xor": [, "Bit by bit: 1 where they differ."], "int.shl": [, "Moves the bits to the left by the second number."],
  "int.shr": [, "Moves the bits to the right, keeping the sign."], "int.ushr": [, "Moves the bits to the right, 0 coming in."],
  "int.wrapping_add": [, "`+` that goes round at 64 bits instead of stopping the program."],
  "int.wrapping_sub": [, "`-` that goes round at 64 bits instead of stopping the program."],
  "int.wrapping_mul": [, "`*` that goes round at 64 bits instead of stopping the program."],
  "int.of_size": ["fn(size) -> Int", "A size that is part of a type, as a number."],
  "float.to_string": [, "The number as text, with as few digits as give it back exactly."],
  "float.of_int": [, "A whole number as a `Float`."],
  "float.round": [, "The nearest whole number."], "float.truncate": [, "The whole number without what is after the point."],
  "float.parse": [, "The number that a text says; not a number (`x != x`) when it says none."],
  "float.sqrt": ["fn(Float) -> Float", "The square root."],
  "float.derivative": [, "The slope of a function at a place, worked out exactly by the compiler."],
  "float.gradient": ["fn(fn(Array(Float)) -> Float, Array(Float)) -> Array(Float)", "All the slopes of a function of many numbers, in one pass."],
  "float.value": ["fn(Float(u)) -> Float", "The number without its unit."],
  "float.with_unit": ["fn(Float) -> Float(u)", "The number with the unit that is wanted there."],
  "float.of_bits": [, "The number with these 64 bits."], "float.to_bits": [, "The number's 64 bits."],
  "string.length": [, "How many bytes the text has."], "string.slice": [, "The part of the text from one byte up to, not including, another."],
  "string.byte_at": [, "The byte at this place, from 0."], "string.of_code": [, "The character with this code point."],
  "array.new": [, "An array with nothing in it."], "array.build": ["fn(Int, fn(Int) / {e} -> a) / {e} -> Array(a)", "An array of this length; the function gives each element from its number, which starts at 0."],
  "array.push": [, "The array with one more at its end."], "array.get": [, "The element with this number, from 0."],
  "array.set": ["fn(Array(a), Int, a) -> Array(a)", "The array with this element changed, in place."],
  "array.length": ["fn(Array(a)) -> Int", "How many elements there are."],
  "array.update": ["fn(Array(a), Int, fn(a) / {e} -> a) / {e} -> Array(a)", "The array with this element as the function makes it."],
  "array.freeze": ["fn(Array(a)) -> Frozen(a)", "The array as one that can be shared and no longer changed."],
  "frozen.get": ["fn(Frozen(a), Int) -> a", "The element with this number, from 0."],
  "frozen.length": ["fn(Frozen(a)) -> Int", "How many elements there are."],
  "buffer.new": [, "A text that grows: add to it with `buffer.push`."], "buffer.push": [, "The buffer with this text at its end."],
  "buffer.finish": [, "The buffer as a `String`."], "buffer.length": [, "How many bytes the buffer has."],
  "columns.build": ["fn(Int, fn(Int) -> a) -> Columns(a)", "A table of records kept field by field, which is quicker to go through."],
  "columns.get": ["fn(Columns(a), Int) -> a", "The record with this number, from 0."], "columns.length": ["fn(Columns(a)) -> Int", "How many records there are."],
  "vector.of": ["fn(a, …) -> Vector(a, n)", "A vector of these numbers, worked on together by the processor."],
  "vector.splat": ["fn(a) -> Vector(a, n)", "A vector with this number everywhere."],
  "vector.get": ["fn(Vector(a, n), Int) -> a", "The number at this place."], "vector.set": ["fn(Vector(a, n), Int, a) -> Vector(a, n)", "The vector with one number changed."],
  "vector.sum": ["fn(Vector(a, n)) -> a", "All its numbers added."],
  "vector.load": ["fn(Array(a), Int) -> Vector(a, n)", "The numbers of an array from this place on."],
  "vector.store": ["fn(Array(a), Int, Vector(a, n)) -> Array(a)", "The array with the vector's numbers from this place on."],
  "vector.min": ["fn(Vector(a, n), Vector(a, n)) -> Vector(a, n)", "The smaller at each place."],
  "vector.max": ["fn(Vector(a, n), Vector(a, n)) -> Vector(a, n)", "The larger at each place."],
  "vector.abs": ["fn(Vector(a, n)) -> Vector(a, n)", "Each number without its sign."], "vector.sqrt": ["fn(Vector(a, n)) -> Vector(a, n)", "Each number's square root."],
  "vector.where_less": ["fn(Vector(a, n), Vector(a, n), Vector(a, n), Vector(a, n)) -> Vector(a, n)", "Where the first is less than the second, the third's number; else the fourth's."],
  "vector.where_equal": ["fn(Vector(a, n), Vector(a, n), Vector(a, n), Vector(a, n)) -> Vector(a, n)", "Where the first two are the same, the third's number; else the fourth's."],
  "gpu.build": ["fn(Int, fn(Int) -> a) -> Array(a)", "As `array.build`, worked out by the graphics card where there is one, else by every core."],
  "code.of": ["fn(fn() -> a) -> Code(a)", "What the function gives, worked out when the program is built."],
  "code.splice": ["fn(Code(a)) -> a", "The code, put here."],
  "mmio.read8": ["fn(Int) / {IO} -> Int", "The 8-bit register at this address, on a board."], "mmio.read16": ["fn(Int) / {IO} -> Int", "The 16-bit register at this address, on a board."],
  "mmio.read32": [, "The 32-bit register at this address, on a board."],
  "mmio.write8": ["fn(Int, Int) / {IO} -> Unit", "Writes the 8-bit register at an address, on a board."], "mmio.write16": ["fn(Int, Int) / {IO} -> Unit", "Writes the 16-bit register at an address, on a board."],
  "mmio.write32": [, "Writes the 32-bit register at an address, on a board."],
  "irq.enable": ["fn(Int) / {IO} -> Unit", "Lets this interrupt come, on a board."], "irq.disable": ["fn(Int) / {IO} -> Unit", "Keeps this interrupt from coming, on a board."],
  "irq.pending": ["fn() / {IO} -> Int", "The interrupt that came, on a board."],
  "op.name": ["fn(Op(a / {e})) -> String", "In a handler of any effect: the operation's name."],
  "op.show": ["fn(Op(a / {e})) -> String", "In a handler of any effect: the operation with what it was given."],
  "op.perform": ["fn(Op(a / {e})) / {e} -> a", "In a handler of any effect: has the one outside do it."],
  "op.encode": ["fn(Op(a / {e}), a) -> String", "In a handler of any effect: an answer as text."],
  "op.decode": ["fn(Op(a / {e}), String) -> a", "In a handler of any effect: an answer from its text."],
};
const N = { float32: ["Float32", "32"], float16: ["Float16", "16"], bfloat16: ["BFloat16", "16 (as machine learning has them)"], float128: ["Float128", "128"] };
for (const k of Object.keys(N)) {
  const [t, b] = N[k];
  h[k + ".of_float"] = [`fn(Float) -> ${t}`, `The nearest number of ${b} bits.`];
  h[k + ".to_float"] = [`fn(${t}) -> Float`, "The number as a `Float`."];
  h[k + ".to_string"] = [`fn(${t}) -> String`, "The number as text."];
  h[k + ".sqrt"] = [`fn(${t}) -> ${t}`, "The square root."];
}
// The compiler's own, not for programs; `+.` and its like are written instead of the rest.
const hidden = /^(region|string\.fail|time\.later|gpu\.shader|(float32|float16|bfloat16|float128|vector)\.(add|sub|mul|div|neg|eq|lt|le))/;
module.exports = { help: h, hidden };
