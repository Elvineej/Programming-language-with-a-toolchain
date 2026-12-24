// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
//
// The author's name in characters that are not seen (spec 2026-12-24-elya-watermark):
//   node scripts/watermark.js find <file>...    whose name is in these files, programs too
//   node scripts/watermark.js add <file>...     put it into source files that have none
//   node scripts/watermark.js check             every file of the compiler, the library and the runtime has it
// A letter is eight characters, U+200C for 1 and U+200B for 0; U+2060 stands before the first and after the last.
const fs = require("fs");
const path = require("path");
const NAME = "Elvin Elakkattu";
const [ZERO, ONE, EDGE] = ["\u200b", "\u200c", "\u2060"];
const hidden = EDGE + [...Buffer.from(NAME)].map((b) => b.toString(2).padStart(8, "0").replace(/0/g, ZERO).replace(/1/g, ONE)).join("") + EDGE;

function names(file) {
  const out = [];
  for (const m of fs.readFileSync(file).toString("utf8").matchAll(/\u2060([\u200b\u200c]+)\u2060/g)) {
    const bits = [...m[1]].map((c) => (c === ONE ? "1" : "0")).join("");
    out.push(Buffer.from((bits.match(/.{8}/g) || []).map((b) => parseInt(b, 2))).toString("utf8"));
  }
  return out;
}
// At the end of the last remark that has a line of its own, away from the one that can be seen at the top.
function add(file) {
  if (names(file).length) return false;
  const lines = fs.readFileSync(file, "utf8").split("\n");
  let at = -1;
  lines.forEach((l, i) => { if (/^\s*\/\/ \S/.test(l) || /^\s*\/\*.*\S \*\/\s*$/.test(l)) at = i; });
  if (at < 0) throw new Error(file + ": no remark to put it in");
  const l = lines[at].replace(/\r$/, "");
  const end = l.trimEnd().endsWith("*/") ? l.lastIndexOf(" */") : l.length;
  lines[at] = l.slice(0, end) + hidden + lines[at].slice(end);
  fs.writeFileSync(file, lines.join("\n"));
  return true;
}
function sources() {
  const root = path.join(__dirname, "..");
  const of = (dir, ends) => fs.readdirSync(path.join(root, dir)).filter((f) => f.endsWith(ends)).map((f) => path.join(root, dir, f));
  return [...of("selfhost", ".elya"), ...of("std", ".elya"), ...of("runtime", ".c")];
}
const [what, ...files] = process.argv.slice(2);
if (what === "find" && files.length) {
  for (const f of files) console.log(`${f}: ${[...new Set(names(f))].join(", ") || "none"}`);
} else if (what === "add") {
  let n = 0;
  for (const f of files.length ? files : sources()) if (add(f)) n++;
  console.log(`added to ${n} files`);
} else if (what === "check") {
  const without = sources().filter((f) => !names(f).includes(NAME));
  console.log(without.length ? "without the name:\n" + without.join("\n") : `the name is in all ${sources().length} files`);
  process.exitCode = without.length ? 1 : 0;
} else {
  console.error("usage: node scripts/watermark.js find <file>... | add [<file>...] | check");
  process.exitCode = 2;
}
