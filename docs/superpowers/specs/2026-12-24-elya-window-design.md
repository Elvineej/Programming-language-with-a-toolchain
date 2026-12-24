# A window (design)

Date: 2026-12-24. Status: done (phase 7; G5 of the graphics roadmap, and a window on
the desktop).

- **N1, one function**: `window.run(title, width, height, start, step)`. `step` is given
  what the last frame gave and a `Frame` (time, mouse, keys), performs `Draw`, and gives
  what the next one gets. The program keeps nothing else, so it is the same whoever
  calls it.
- **N2, the desktop**: `runtime/window.c`. Windows' user32 and gdi32, X11's libX11, found
  while running: nothing to install to build, and nothing asked for by a program without
  a window. The program asks for each frame and waits for it, 60 a second.
- **N3, keys** are 47 bits, the same places everywhere. One let go within the frame it was
  struck in is still seen.
- **N4, a page** cannot be waited for. `time.later(f)`, a builtin, has the page run `f`
  after `main` has come back (a root of the collector until then); each frame leaves the
  next. The module exports `elya_frame`; `web.mjs` calls it from `requestAnimationFrame`,
  the program in a worker or not. Its three imports are there only when used.
- **N5, tests**: `ELYA_HEADLESS=n` does n frames with no window, on the desktop and in
  node.

Tried: X11 under Xvfb and the Windows build under Wine, with real mouse and key events
(move, press, hold, let go, resize; close on X11), and Chromium three ways. The example, 640
by 360: 8 ms a frame here on the desktop, 24 as WebAssembly.

Not here: a Mac's window; sound; the graphics card (G4); more than one window; text.
