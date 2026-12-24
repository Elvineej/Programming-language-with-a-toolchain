# A C compiler that comes with Elya (design)

Date: 2026-12-24. Status: done. The maintainer: "In vs code should work exactly like u install python or any other languages".

Elya's back end writes LLVM IR, and a C compiler makes it a program. On Windows that meant LLVM and Microsoft's Build
Tools, some gigabytes, before a first program.

- **T1, zig** (MIT) is clang and a linker in one file with the headers and libraries of each system. It is taken from the
  Python package index, by its exact address and SHA-256, and only its parts for this system are kept (300 MB, in
  `ELYA_HOME/toolchain`). A later install keeps it.
- **T2, which one**: `ELYA_CC` when it is set; else `toolchain/zig` beside the compiler; else `clang`. The runtime's kept object
  is named by the compiler too, as those of two compilers do not go together on Windows.
- **T3, when it is brought**: when clang is not there, cannot build a C program, or cannot build an Elya one.
  `ELYA_TOOLCHAIN=own` always, `none` never.
- **T4, ready means that a program ran**: the last thing the script does is `elya run`. This also has zig make what it
  keeps for later (a minute on Windows, then 0.2 s for hello).
- **T5** for WebAssembly and the boards `zig clang` and `zig wasm-ld` are used, with zig's own C headers. The boards still need their GCC to link.
- `io.run` quotes the program's own path on Windows: a folder with a space in it made two arguments.

Checks: on GitHub's Windows with a clang that does not work, in a folder with a space: installed in 72 s, nine
programs with the output they have elsewhere, a window, parts, WebAssembly. On an Ubuntu with only curl and unzip.
