# Finding a mistake: the debugger

The debugger runs a program a line at a time and shows what each name is on the way.

## In VS Code

1. Click to the left of a line's number: a red dot, a *breakpoint*, where the program is to stop.
2. Press **F5**, or **Debug** above `main`.
3. When it stops, the line that is next is yellow. **Locals** on the left has the names and their values (click it if it
   is closed); point at a name in the program to see it there.

![A program stopped in VS Code](debugger.png)

| Key | |
|---|---|
| F10 | to the next line, over calls |
| F11 | to the next line, into calls |
| Shift+F11 | until this function is done |
| F5 | until the next breakpoint |
| Shift+F5 | stop the program |

A program that fails stops at the line where it did, and says why. What it prints, and asks for, is in the terminal. **Ctrl+F5**
runs it without the debugger.

## In a terminal

```sh
elya debug prog.elya
```

It stops before the first line. `n` goes to the next line, `s` into a call, `o` out of one, `b 12` sets a breakpoint at line 12, `c` goes on
to it, `p` shows the names, `w` says which calls this is in, `l` shows the program around here, `q` stops. `h` lists them
all, and Enter does the last one again.

## Good to know

- A name that was used up is not shown: an array that was given away may have changed since.
- A call in tail position takes its caller's place, so that a loop does not fill the list of calls.
- Values are shown for the function that the program stopped in, not for those that called it.
- Long values are cut after 2,000 characters.
- The library's own functions are stepped over. A program is slower in the debugger, and is not optimised.
