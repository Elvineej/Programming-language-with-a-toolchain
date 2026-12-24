# Elya for VS Code

[Elya](https://github.com/Elvineej/Programming-language-with-a-toolchain) is a small language that
compiles to fast native programs and says in a function's type what it may do. Install this
extension, open a `.elya` file, and it does the rest:

- **Installs Elya** when it is not there: one click, nothing else needed (64-bit Windows and Linux
  on Intel and AMD processors).
- **Errors as you type**, with quick fixes such as adding an import.
- **Suggestions** for the library and your own functions, with what they are for. A module that
  is not imported yet is imported when you choose from it.
- **Point at a name** to see its type; Ctrl+click to go to where it is made; the outline of a file.
- **Format Document** puts spaces and indents right (`Shift+Alt+F`, or each time you save, with
  `editor.formatOnSave`).
- **Run** with ▷ or Ctrl+F5.
- **Debug** with F5: breakpoints, a line at a time, the value of every name.

![Suggestions, types and errors](https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/docs/guide/editor.png)

```elya
pub fn main() {
  io.println("Hello from Elya!")
}
```

New here? **Help → Welcome → Get started with Elya**, or the
[guide](https://github.com/Elvineej/Programming-language-with-a-toolchain/blob/main/docs/guide/README.md).

| Setting | |
|---|---|
| `elya.check` | look for errors while you type (`onType`), when a file is saved (`onSave`), or `never` |
| `elya.path` | another Elya than the one that is found |

Elya is free for personal, study and hobby
use; see the license.
