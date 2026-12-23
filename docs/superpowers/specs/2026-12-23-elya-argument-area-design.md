# The argument area (design)

Date: 2026-12-23. Status: done. Replaces the argument records of
2026-11-27-elya-backend-argument-records.

A function of more than three parameters took the third on in a record made
on the heap at every call, because LLVM cannot guarantee a tail call under
win64 to a function of more arguments than its registers hold.

- **G1** A call passes its first three values as LLVM's arguments and stores
  the others in `@elya_args`, words of the program's own; the function loads
  them before anything else. Only the pushing of the call's roots comes
  between, which runs no code of the program's and collects nothing, so the
  area needs no roots and no call can find another's values there.
- **G2** The same for functions, lambdas, functions used as values, effectful
  ones (the continuation stays LLVM's argument) and handlers' clauses, on
  every platform: one shape everywhere is one shape tested.
- **G3** The area is as large as the module's widest call; eight words an
  argument when a function takes vectors.
- **G4** No type is rewritten, so a parametric type's field may now be a
  function of more than three parameters.

The compiler's own passes: 4.3 s to 3.7; its generated code 21.1 to 18.7 MB. A
loop of five parameters over two arrays of `Float`: 2.46 s to 0.17.

## Checks

In the generated code of the compiler and of 1,277 programs, 5,965 stores to
the area and 2,179 loads: no other call and no block's end between a store and
its call, no load after a call or another store. Golden programs
`argument_area` and `argument_area_field`, also with a collection at every
allocation. 600 random programs of functions and lambdas of up to ten mixed
parameters: the same as the compiler before, also with a collection at every
other allocation. 1,183 golden
programs with a collection at every third allocation: each as without (65 were
too slow to count).
