# Arrays in files (design)

Date: 2026-12-24. Status: done (phase 6, out-of-core memory).

- **F1, a library.** `std/disk.elya` over eight C functions in
  `runtime/disk.c`, called as `extern` ones: the compiler knows nothing of it,
  and a program without it names none.
- **F2, the file is memory.** `mmap` (Windows: `MapViewOfFile`), shared, for
  reading and writing. What is not used need not be in memory, and the system
  writes back what changed. The elements only, no header.
- **F3, `Disk(a)` is a `must` type**: `close` writes everything out, says when it
  could not, and cannot be forgotten. The rest borrows it. Reading is `IO`, as
  another program may write the file.
- **F4, which elements.** A class, `Stored(a)`, for `Int`, `Float` and `Float32`:
  a word to and from, and the C functions for its arrays.
- **F5, a part at a time.** `load` and `store` copy between the file and ordinary
  arrays, which kernels work on (spec 2026-12-24-elya-kernels); `change` and
  `fold` do so for the whole file, a million elements each.

Tried: 375 million Floats, 3 GB, changed and added up in 8.4 s with the program
held to 256 MB (a memory cgroup); 7.4 s when not.

Not here: a kernel over the file itself; parts read ahead; files on boards.
