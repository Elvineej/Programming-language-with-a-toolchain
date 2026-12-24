# Elya in VS Code (design)

Date: 2026-12-24. Status: done; not in the Marketplace yet.

- **E1, what is right the compiler says, what is there the extension reads.** A program that is being typed is mostly wrong, so
  names, imports, suggestions and parameter hints come from the text (`language.js`), which never fails. Errors and types come from
  `elya check --dump-full`, 0.35 s after the last key; the types of the last program that had some are kept until then.
- **E2, a program that is not saved** is checked as a copy in a temporary folder, with the files of its own that it
  imports as they stand in the editor.
- **E3, an import comes with what is chosen**: a module's function before the module is imported, a constructor by the quick fix. The
  effects that a module needs are in `builtins.json`, asked of the compiler (`tools/builtins.js`), as are the
  built-in functions' types.
- **E4, Elya is found** by the setting, the PATH, then where the install script puts it, since an editor that was open then has the old
  PATH. If it is nowhere, one button runs the script in a terminal; `ready.txt` says that it is done.
- **E5, F5** runs the program as ▷ does, in the terminal: there is no debugger behind it.

Checks: `test.js` (2,100: the library is read whole, each import offered is right, places in bytes and UTF-16), and by hand
in VS Code 1.151: typing, suggestions, hints, hover, definitions into the library, quick fixes, files not saved, ▷, F5,
a path with a space and a quote, installing.

Not here: renaming, finding uses, formatting, a debugger.
