# Arenas (design)

Date: 2026-12-19. Status: done. The roadmap's "arena allocation, explicit
first" (phase 4).

## A1. The surface

`import elya/arena`, then `arena.run(f)` with `f : fn() / {} -> a`, giving
`a`. `elya/arena` (std/arena.elya) is three lines over two builtins:

```elya
pub fn run(f: fn() / {} -> a) / {} -> a {
  let t = region.begin()
  let r = f()
  region.finish(t, r)
}
```

`region.begin() -> Int` opens an arena and gives its depth;
`region.finish(Int, a) -> a` closes it, copying the result out. Both are
pure to the checker; `region.finish` is generic (the emitter passes the
result as a word, and whether it is a heap value). The builtins are named
`region`, not `arena`, so that the module's `arena.run` resolves.

Purity is what makes it sound: `f` performs nothing a handler outside could
keep, so after it returns, only its result can name what it made.

## A2. Allocation (runtime/gc.c)

While an arena is open, `elya_alloc` bumps into the arena's pages
(`PAGE_ARENA` in the chunk's side table, the depth in the page's `cls`),
each object after one word holding its size. An object larger than a page
gets a run of its own. Working blocks (`elya_gc_scratch`, collections held
off) still come from the heap.

A collection while an arena is open (only when pages run out) marks arena
objects by their word in their page and scans them as any other object; it
frees none, and clears their marks after. An overflowed worklist rescans an
arena page by walking its objects through their size words.

## A3. The end

`elya_arena_finish`: if the result is a heap value in the arena, a
collection first (the result a root), then the copy, with collections held
off: every object reachable from the result that lies in this arena is
copied into the region around it (the heap, or the enclosing arena), each
once (a copied object's size word names its copy until the copy is done,
then is put back). Then every page of the arena goes back to the free pool.
The handler current at the start must be current again (a check).

## A4. Stores into older objects

The one place the runtime writes a heap value into an object that already
exists is an array's `set` and in-place `push`. There, a value in an arena
deeper than the array's region is copied out to the array's region first.
The affine checker already keeps an outer array out of a closure that may
run more than once, so a pure function cannot reach one; the barrier is a
second line.

## Checks

- tests/golden/elya-only/arena.elya: closures, arrays, a handler inside, a
  Float128, shared structure, nesting, 300 arenas in a loop; the same output
  under `ELYA_GC_STRESS=1` and `3` (a collection at every first or third
  allocation), which found the one bug (`elya_gc_scratch` re-enabling
  collections in the middle of a copy).
- tests/golden/elya-only/arena_impure.elya: an effectful function refused.
- 20,000 steps of building and summing a 2,000-element list: 295-318 ms with
  arenas, 421-467 ms without.
