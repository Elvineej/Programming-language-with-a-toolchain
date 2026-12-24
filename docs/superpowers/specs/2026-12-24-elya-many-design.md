# Work shared among copies (design)

Date: 2026-12-24. Status: done (phase 7, distributed computing).

- **M1.** Closures cannot be sent, so nothing is: every copy runs the same program, and at a `share` each has the same `f`. What
  goes between them is which `i` to do and what it gave, as a text.
- **M2, `effect Many { share }`**: `f` is pure, so a share may be done twice, and one that is lost done again. The result does not
  depend on who came or went.
- **M3, the first copy** gives out one share at a time. One with nothing left gets what another is still at. Alone, or with
  nothing heard for half a minute, it does a share itself.
- **M4.** A copy that comes late is told all results so far, and so runs through the shares before.
- **M5.** The others know where to go by `ELYA_JOIN`, with a key of 32 letters. Not encrypted; said in the guide.

Tried: copies ended, frozen and late, and a wrong key, all with the same answer; 1, 2 and 3 copies took 1159, 675 and 369 ms.
