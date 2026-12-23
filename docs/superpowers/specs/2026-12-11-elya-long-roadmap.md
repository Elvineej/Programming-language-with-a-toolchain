# The long roadmap: after self-hosting

Date: 2026-12-11. The maintainer's lists of 2026-12-11, gathered with what
each needs first. Graphics has its own roadmap (spec
2026-12-11-elya-graphics-roadmap); this one is everything else. Each item
becomes its own spec when its turn comes, and lands as every slice does.

## Order (decided by the maintainer, 2026-12-11)

**2026-12-23, the maintainer:** what is open in phases 4 and 5 first; then phase 6
from the item that takes longest to build; then v0.2.0. This replaces "fastest
first" for phase 6.

1. **Self-hosting finished**: Rust retired (spec 2026-11-28-elya-retiring-
   rust), with the driver parity items: stderr, `run --record`/`--replay`,
   the board targets, the `--dump` passes.
2. **Bare metal**, next: Elya with no operating system. Rust's back end
   already builds Cortex-M3 and 32-bit RISC-V ELFs (`--target`, the
   `boards` feature); the back end in Elya gets those targets, then a
   freestanding runtime (no libc: its own allocator, the GC over a fixed
   heap, startup code and a linker script per board), memory-mapped I/O and
   interrupts as effects, and booting on real hardware and on QEMU in CI.
3. Then the lists below and graphics: **the language and its compiler
   first, the fastest of those first; the libraries written in Elya last**
   (decided by the maintainer, 2026-12-11: a library depends on the language
   working, so it waits until the language features it uses are done). As
   estimated now, re-ordered as each lands:
   1. language and runtime, fastest first: `sqrt`, trigonometry,
      `floor`/`ceil`/`pow` (builtins); Float32; arrays and unboxed numeric
      arrays; compile-time evaluation; escape analysis; arenas; the foreign
      function interface; pinned memory; WebAssembly; Float16, BFloat16,
      Float128;
   2. the type system's mid-sized features: type classes and higher-kinded
      types, existential types, linear types, const generics, `Vector(T, N)`,
      SIMD, dimensional types, incremental compilation;
   3. the research-sized language items: generational then concurrent GC,
      ownership inference, regions, rank-N, GADTs, refinement, size-dependent
      and dependent types, shape polymorphism, borrow checking, formal
      verification, compiler-level differentiation, automatic
      parallelisation, multi-stage programming, the JIT, GPU kernel
      compilation, out-of-core memory;
   4. last, the libraries and tools written in Elya, fastest first: Complex,
      Dual, Interval, BigInt, Rational, BigFloat, vectors and matrices,
      symbolic mathematics, ODE solvers, graphics (the drawing effect and its
      handlers, meshes, the camera, scene graph, lighting, animation,
      physics, ray tracing), tensors, probabilistic programming, experiment
      tracking, distributed computing, quantum, notebooks, Python
      interoperability, AI scene generation.

## Foundations several items share

- **F1 Foreign function interface** (Medium–high; also "Python and C
  interoperability"): `extern fn` naming C symbols, data types only, behind
  an effect. Unlocks native scientific libraries (BLAS, LAPACK, FFTW), the
  GPU APIs, Python through its C API (and Elya called from Python as a
  shared library).
- **F2 Arrays and multidimensional tensors**: `Array(a)` first, then
  `Tensor` with a shape and strides; **shape polymorphism** (Very high)
  types tensor dimensions, so `matmul : Tensor[m, k] -> Tensor[k, n] ->
  Tensor[m, n]` is checked at compile time.
- **F3 Numeric tower**: `sqrt` and trigonometry (graphics G0a), then the
  number types, each with its arithmetic, comparisons, conversions and
  printing, and (with type classes) one generic interface over all of them:
  - machine floats: **Float64** (today's `Float`, general science),
    **Float32** (graphics and GPUs), **Float16** and **BFloat16** (AI and
    reduced-precision computing; stored compactly, computed through Float32
    where the CPU lacks them), **Float128** (extended precision, through the
    C library's quad-precision routines);
  - exact and arbitrary: **BigInt** (arbitrarily large integers),
    **Rational** (exact fractions over BigInt), **BigFloat** (arbitrary
    precision, correctly rounded);
  - structured: **Complex** (quantum mechanics, signal processing),
    **Interval** (validated bounds, rounded outward), **Dual** (forward-mode
    differentiation), **Vector(T, N)** (fixed-size vectors, with const
    generics, lowered to SIMD);
  - **units of measurement** on any of them (dimensions checked in the type
    system: metres divided by seconds is a speed; adding metres to seconds
    is an error; see dimensional types below).
- **F4 WebAssembly back end** (High): a `wasm32` target (LLVM has one) with
  a small host layer; also graphics G0d.

## The type system (Very high, each a research-sized slice)

Elya's checker is Hindley–Milner with row-polymorphic effects and an affine
pass. In rough order of what each builds on:

- **Type classes** (generic mathematical interfaces: `Num`, `Ord`,
  `VectorSpace`), resolved at compile time and specialised by the existing
  monomorphisation, so they cost nothing at run time.
- **Higher-kinded types**: abstracting over `List`, `Option`, `Tensor`
  (`Functor`, `Monad`-style interfaces); needs kind inference, and comes
  with type classes.
- **Existential types**: a value packed with a hidden type and the class
  instances it needs (an interface's implementation kept private).
- **Rank-N polymorphism**: functions taking polymorphic functions as
  arguments, with annotations where inference cannot decide.
- **GADTs**: constructors that refine their type (`Expr(Int)`,
  `Expr(Bool)`), so a typed interpreter or a well-formed AST is checked by
  the compiler; needs local type equalities in the checker.
- **Linear types**: exactly once, extending the affine discipline (at most
  once) with "must be used": a file must be closed, a handle consumed.
- **Const generics**: types parameterised by constants (`Matrix(3, 3)`,
  `Bits(32)`), checked by evaluating the constants at compile time.
- **Size-dependent types** and **shape polymorphism**: matrix and tensor
  dimensions in the type (`Tensor[m, k] -> Tensor[k, n] -> Tensor[m, n]`),
  built on const generics with arithmetic on sizes.
- **Dimensional types** (units of measurement): physical units in the type,
  with their algebra (m / s is a speed; m + s is an error), erased at run
  time.
- **Refinement types**: `Int{x > 0}`, checked by an SMT solver (Z3) at
  compile time.
- **Dependent types**: types that mention values (`Vec(n, a)`), with
  refinement types and shape polymorphism as the practical subsets first.
- **Borrow checking**: building on the affine discipline Elya already has
  (a resource used at most once), borrows that allow reading without
  consuming, checked statically.
- **Formal verification**: pre- and postconditions and loop invariants
  proved by the same solver; the compiler's own passes as a target later.

## Memory and performance

Elya's native runtime has a precise, moving GC over a single heap today.

- **Escape analysis**: values that do not outlive their function allocated
  on the stack, not the heap; it also feeds regions and ownership inference.
- **Ownership inference**: from the affine facts and escape analysis, values
  updated in place when nothing else holds them, removing copies and
  allocations.
- **Generational GC**: a nursery collected often and cheaply for short-lived
  objects, promoted survivors in an old generation, a write barrier.
- **Concurrent GC**: marking alongside the program to cut pauses (needs the
  write barrier and threads; after the generational GC).
- **Arena allocation** and **region-based memory** (High): an arena freed
  all at once (a simulation step, a request), explicit as an effect first,
  then inferred where escape analysis allows, so short-lived data never
  reaches the GC.
- **Unboxed numeric arrays**: arrays of `Int`/`Float`/`Float32`… stored
  contiguously with no per-element boxes (F2's arrays are built this way).
- **Cache-aware layouts**: struct-of-arrays for data types of numbers,
  field reordering, alignment.
- **Zero-copy memory**: slices and views over arrays and buffers, and files
  mapped into memory, sharing rather than copying.
- **Pinned memory**: buffers the GC never moves, for C libraries and GPU
  transfers (F1).
- **Out-of-core memory**: arrays larger than RAM, backed by memory-mapped
  files and streamed in chunks.
- **SIMD vectorisation** (High): vector types and operations lowered to
  LLVM's vectors, then automatic vectorisation of array loops.
- **Automatic parallelisation** (Very high): pure functions (effects make
  purity visible in the type) mapped over arrays across cores; the async
  effect's scheduler on threads.
- **Compile-time evaluation** (High): pure expressions evaluated by the
  compiler (Elya's purity tracking says which are safe).
- **Multi-stage programming** (Very high): code as a value, specialised and
  compiled at run time or compile time.
- **JIT compilation** (Very high): LLVM's ORC JIT behind `elya run`, then
  profile-guided re-optimisation.
- **Incremental compilation** (High): modules compiled separately and
  cached by the hash of their source and interfaces.

## Scientific computing

- **Automatic differentiation**, and **compiler-level differentiation**
  (Very high): forward mode with dual numbers as a library first, then
  reverse mode as a compiler pass over Core, so `grad(f)` is generated code.
  Effects make it natural: differentiation as a handler.
- **Symbolic mathematics**: expressions as data, simplification,
  differentiation, solving, printing; a library in Elya.
- **Differential equation solvers**: Euler, Runge–Kutta 4, adaptive RK45,
  then stiff solvers; a library over F2 and F3.
- **Probabilistic programming**: `sample` and `observe` as effects, with
  inference algorithms as handlers (rejection, importance sampling, MCMC).
  Algebraic effects are the standard way to build this, and Elya has them.
- **GPU computing** and **GPU kernel compilation** (Very high): Elya
  functions on arrays compiled to GPU kernels (SPIR-V or PTX through LLVM),
  launched through F1's GPU API.
- **Distributed computing**: an effect for sending work to other machines,
  with serialisation of data types; handlers for threads, processes and
  network nodes.
- **Quantum computing interface**: circuits as data, a simulator in Elya,
  then export to OpenQASM for real hardware.

## Tools

- **Automated experiment tracking**: runs, parameters, results and the
  exact inputs recorded, building on record/replay (a run replays exactly
  from its trace).
- **Interactive research notebooks**: a kernel for Jupyter (through F1 or a
  small protocol server), with cells compiled by the JIT, and plots through
  graphics.
