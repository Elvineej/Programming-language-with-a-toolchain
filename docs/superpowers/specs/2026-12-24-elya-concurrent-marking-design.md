# Marking beside the program (design)

Date: 2026-12-24. Status: done (phase 6, concurrent GC).

A major collection stopped the program while it marked everything alive: 78 ms
for 60 MB. It is now marked by a second thread while the program runs.

- **C1, from when to when.** It begins just after a minor collection: every
  object alive is then old (marked; spec 2026-12-24-elya-generations). A
  thread goes through them from the roots as they were, and notes what it
  reaches in a second set of mark bits. A later collection finishes it.
  Only with a mebiword alive or more; less is a short pause anyway.
- **C2, what it relies on.** An old object is not freed, nor its page given
  away, until it is finished. Elya's values do not change but in the places
  that call `elya_gc_wrote`.
- **C3, finishing.** A pause: marking from the roots, from each object written
  into since, and through what is new since, into the same second set, which
  then becomes the marks. Clearing every page's marks is one addition (a
  page's set is empty unless it names the one now used), and the pages wait
  for their sweep as one list, so the pause does not grow with the heap.
- **C4, a second pass.** What has grown old since the first began is marked by
  the thread too, before the finish, which so has little left.
- **C5, a minor collection under way.** The thread may meet an object just
  marked old whose own values are not yet. It cannot tell them from new
  ones; it notes the object, to be scanned again. (Without this, 3 runs in 25
  of the compiler checking itself lost an object.)
- **C6, giving up.** A full collection wanted now, too many writes, or no
  memory for its worklist: the thread is stopped and the program marks, as
  before. The program waits for it only after allocating four times what
  was alive.
- **C7.** The words between collections are at most a mebiword more than the
  roots ask for, so a minor pause is bounded too.

Boards and WebAssembly have one thread, and mark as before.
`ELYA_GC_CONCURRENT=0` turns it off, `=1` uses it whatever is alive;
`ELY_GC_STATS=1` prints the longest pause.

## Measured (two cores)

| | before | after |
|---|---|---|
| longest pause, 60 MB alive | 78 ms | 11 to 15 ms |
| that program's time | 2.4 s | 2.1 to 2.8 s |
| the compiler checking itself | 2.50 s | 2.62 s |

## Checks

A hostile build of the runtime: windows of a few KB, random waits in both
threads, and after each finish a count from the roots that stops the program
when something alive was not reached. On 215 golden programs, with and without
`ELYA_GC_STRESS=3`, no difference; with the written objects left out it stops
at once.
