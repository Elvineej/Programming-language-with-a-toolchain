# The runtime compiled once (design)

Date: 2026-12-19. Status: done. A first step of the roadmap's incremental
compilation.

`elya run hello.elya` took 1.7 s, and 1.6 s of it was clang compiling the
runtime (runtime.c and the files it includes), the same every time.

- On a host, the driver compiles the runtime once to an object beside its
  source: `<runtime>/runtime-<hash>.o`, the hash FNV-1a (64 bits) over the
  platform, the flags (`-w -O2 -c`) and the text of runtime.c, gc.c,
  float_fmt.c, float_parse.c, float128.c and platform_hosted.c. A changed
  runtime is a new name, so a stale object is never used.
- A build then compiles its own IR and links with the object: hello runs in
  0.06 s after the first run (1.5 s, which makes the object).
- If clang cannot write the object there (a read-only folder), the build
  compiles the runtime's source as before.
- clang writes its output through a temporary file and a rename, so builds
  running at once (the golden runner's workers) do not see half an object.
- Releases copy only the runtime's `.c` files; the repository ignores
  `runtime/runtime-*.o`. Boards still compile their runtime each time.
