# Matrices and geometry (design)

Date: 2026-12-24. Status: done (phase 7; G1 of the graphics roadmap).

- **M1, two modules.** `elya/geometry`: small values, copied freely, `Float` fields.
  `elya/matrix`: rows, columns and one array, row after row, so one owner; every
  function that only reads borrows.
- **M2, sizes while running.** Data comes from files, so a `Matrix` has its sizes as
  numbers and a mismatch stops the program. `Matrix(r, c)` with sizes in the type is
  the guide's example (sizes.md).
- **M3, `array.build` does the work**, so large products run on every core (spec
  2026-12-24-elya-kernels). A product lays b's columns out as rows and adds four sums
  at once. The order of the additions is fixed: the same bits on any number of cores.
- **M4, methods.** Elimination with the largest pivot of the column; Householder's
  mirrors for least squares; Jacobi's turns for eigenvalues, a turned-away element set
  to zero.
- **M5, `Vec`, a class** for the vectors of the three sizes: `add`, `scale`, `dot`; the
  rest is written once with them.
- **M6, conventions.** Column vectors, right-handed, a view along -z, depth 0 to 1
  (as WebGPU, Direct3D and Vulkan have it).

Tried: 10,000 random jobs of ten kinds up to 40 by 20 against numpy, no difference
beyond rounding. 600 by 600: product 75 ms, 600 answers of `solve` 320; eigenvalues of
120 by 120 38 ms.

Not here: matrices larger than the processor's cache cut in blocks; sparse ones;
eigenvalues when the matrix is not symmetric; singular values.
