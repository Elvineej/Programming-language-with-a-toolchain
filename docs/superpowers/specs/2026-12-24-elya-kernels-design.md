# Kernels: every core, and the graphics card (design)

Date: 2026-12-24. Status: done (phase 6, GPU kernel compilation and automatic parallelisation).

- **N1, `array.build(n, f)`.** `f(0)` to `f(n - 1)`, `f` pure. A function
  written there may borrow what is around it, though it runs many times; it
  may give nothing away (E0428).
- **N2, a kernel** (`selfhost/kernel.elya`, after inlining). A function that
  makes nothing on the heap: numbers, declared types of numbers (as the words
  of their fields), arrays of numbers read, calls of other such functions,
  which call themselves only last. It is written as plain LLVM functions of
  words, not as the back end writes the rest: no roots, no argument area, so
  any thread may run it.
- **N3, the cores** (`runtime/kernel.c`). The program's thread makes the first
  elements alone, a doubling number, and learns what one costs. When more than
  about 250 us are left, threads take the rest a step at a time.
- **N4, stopping.** An element that stops the program (`elya_kernel_stop`)
  leaves the kernel by `longjmp`; the program then makes the array with the
  plain loop, which every `array.build` also has, and stops where that does.
  The threads are not waited for: a later element may never end.
- **N5, `gpu.build`.** The same kernel as OpenCL C, as text in the program: every
  driver takes that, SPIR-V not. The library is found when first wanted;
  without it, a card, or doubles where they are needed, N3. Checks set a flag
  instead of stopping, loops look at it, and it means N4. The work goes in
  pieces that grow while they take under 50 ms, as a system takes a long one
  for a hang. A function that is no kernel is refused at the build.
- **N6, loops that are kernels already.** `f(i, .., acc)` that ends at a limit
  and else calls itself with `i + 1` and `array.push(acc, E)`,
  `array.set(acc, i, E)` or `acc + E` (Int), `E` a kernel that reads `acc` at
  most as `array.get(acc, i)`. With 512 turns or more it asks N3 first; its own
  loop, as `f$turns`, is what N4 falls back on. A change in place is made
  beside the array first. A sum's steps each say the least and the greatest
  they came to, so a total that would have gone out of range on the way does.
- **N7, elsewhere.** On boards and in WebAssembly both are plain loops. In the
  JIT a unit with a kernel is compiled well at once.

Measured on two cores: 3 million square roots pushed, changed and counted, and
the Collatz steps of a million numbers, 388 ms as plain loops, 338 on one
thread, 174 on two.

Checked by a fuzzer of kernels (loops, declared types, all the operations,
some that stop): the plain loop, the cores and OpenCL (pocl) agree on every
element's bits. `scripts/kernels.sh` runs the golden ones each way in CI.

Later the same day: a value of a type with one constructor, of numbers and such
types, may be read from around a kernel. Outside it is matched into its numbers, which
are what the kernel is given; inside it is made again, which costs nothing there.
Golden: `kernel_own_values`.

Not here: kernels that make arrays or vectors; reductions of Floats; a card's
arrays kept there between kernels; loops that count down.
