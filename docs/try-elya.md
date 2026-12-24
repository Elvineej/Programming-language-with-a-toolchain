# Try Elya

Thank you for testing Elya. This takes about 20 minutes. Elya is an early
version: expect bugs, and don't use it for anything important yet.

## 1. Install

You need 64-bit Windows or Linux on an Intel or AMD processor. There is no
Mac download yet.

### Windows

In PowerShell:

```powershell
irm https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.ps1 | iex
```

### Linux

```sh
curl -fsSL https://raw.githubusercontent.com/Elvineej/Programming-language-with-a-toolchain/main/scripts/install.sh | sh
```

The script brings all that Elya needs, about 100 MB. It ends with `ready`, or with `NOT READY` and what went wrong. Open a
new terminal, and `elya --version` should answer.

### Or all of it from VS Code

Download [elya-vscode.vsix](https://github.com/Elvineej/Programming-language-with-a-toolchain/releases/latest/download/elya-vscode.vsix).
In VS Code open Extensions, then `…`, then *Install from VSIX…*. Open a file that ends in `.elya`: it offers to install
Elya. Then errors are underlined as you type, `io.` shows what there is, ▷ runs the program, and F5 runs it in the [debugger](guide/debugging.md).

## 2. Your first program

Save this as `hello.elya` and run `elya run hello.elya`:

```elya
import elya/input / {IO}

pub fn main() {
  let name = input.line("What is your name?")
  io.println("Hello, " <> name <> "!")
}
```

`elya check hello.elya` looks for mistakes without running the program, and
`elya build hello.elya` makes a program you can run on its own. `elya debug
hello.elya` goes through it a line at a time, and `elya fmt hello.elya` puts
its spaces and indents right.

## 3. Seven things to try

**Your own types.** Save this as `shapes.elya`. It prints `12.56636` and
`12.0`.

```elya
type Shape { Circle(Float), Rect(Float, Float) }

fn area(s: Shape) -> Float {
  match s {
    Circle(r) -> 3.14159 *. r *. r
    Rect(w, h) -> w *. h
  }
}

pub fn main() / {IO} -> Unit {
  io.println(float.to_string(area(Circle(2.0))))
  io.println(float.to_string(area(Rect(3.0, 4.0))))
}
```

**A mistake.** Delete the line that starts with `Rect(w, h) ->` and run it
again. Elya should say which shape you forgot. Is the message clear?

**Effects**, Elya's main idea. `greet` asks for something without knowing who
answers; `main` decides the answer.

```elya
effect Ask { fn ask(what: String) -> String }

fn greet() / {Ask} -> String { "Hello " <> ask("name") }

pub fn main() / {IO} -> Unit {
  let text = handle { greet() } with {
    Ask.ask(what) -> resume("tester, your " <> what <> " was answered")
  }
  io.println(text)
}
```

**A condition the compiler checks.** `half(10)` is fine; `half(0)` is refused
before the program runs. Remove that line and it works.

```elya
fn half(x: Int) -> Int where x > 0 { x / 2 }

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(half(10)))
  io.println(int.to_string(half(0)))
}
```

**Something larger.** Download the repository's
[`examples/`](../examples/) and run one: `elya run 13_window.elya` opens a
window you can turn with the mouse and keys, `15_blocks.elya` is a wall to knock
over (space throws a ball), and `19_shader.elya` flies over hills. Or
`elya notebook first.md` opens a page in your browser with code that runs as
you write it.

**A small game.** The computer thinks of a number. `play` calls itself for each try; that is how Elya
repeats things.

```elya
import elya/input / {IO}

fn play(secret: Int, tries: Int) / {IO} -> Unit {
  let guess = input.whole("Your guess, 1 to 100?")
  if guess == secret {
    io.println("Yes! It took you " <> int.to_string(tries) <> " tries.")
  } else {
    io.println(if guess < secret { "Higher." } else { "Lower." })
    play(secret, tries + 1)
  }
}

pub fn main() { play(time.now_ms() % 100 + 1, 1) }
```

**Something of your own.** Change the game, or make a quiz, a calculator, a puzzle: anything
small. The [guide](guide/README.md) has a page for each part of the language, and
[`examples/`](../examples/) has whole programs. This is the most useful test.

## 4. Tell us what happened

[Open an issue](https://github.com/Elvineej/Programming-language-with-a-toolchain/issues/new/choose) for anything that:

- went wrong, or gave a wrong answer
- gave an error message you did not understand
- was hard to find out, in the install or the guide

Include the program, what it printed, and what you expected.

## What you may do with it

Under the [licence](../LICENSE.md) you may use Elya for personal, study and
hobby projects. You may not use it commercially, change it, or share copies;
send people the link instead.
