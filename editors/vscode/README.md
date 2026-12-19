# Elya for VS Code

Support for the [Elya](https://github.com/Elvineej/Programming-language-with-a-toolchain)
language in `.elya` files:

- syntax colours: keywords, types and effects, strings, numbers, builtins
  such as `io.println`, comments;
- brackets, auto-closing, `//` comments with Ctrl+/;
- `elya check` run when a file is opened or saved, its errors and warnings
  underlined and listed in the Problems panel;
- **Elya: Run this file** (the ▷ button in the editor's title bar) runs it
  in a terminal.

It needs `elya` on the PATH (the install script puts it there), or the
setting `elya.path` naming it.
