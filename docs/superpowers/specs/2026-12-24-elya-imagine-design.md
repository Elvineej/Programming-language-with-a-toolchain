# Scenes from words (design)

Date: 2026-12-24. Status: done (phase 7, AI scene generation).

- **I1, `simple`** needs nothing: words are looked up, each thing keeps how it lies to the next, and they are placed last
  first. The same words give the same scene. "Behind it" is not understood, only "behind the house".
- **I2, `ask`**: Claude answers with JSON of shapes, and `read` makes the scene. What came back is only ever read: an unknown
  shape is left out, numbers are bounded, 2,000 things at most.
- **I3.** The request goes by `curl`, which every system has, since Elya has no TLS. The key is given on its input, never as
  an argument, which others on the computer could see. `ELYA_MODEL` picks the model, `ELYA_CLAUDE_URL` another place, for tests.
- Tried with a stand-in for the service; not with the service itself, for want of a key.
