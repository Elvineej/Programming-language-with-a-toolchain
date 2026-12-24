# Notebooks

```
elya notebook first.md
```

opens a page in your browser with text and code that runs. The file is ordinary Markdown: what is in ```` ```elya ````
blocks is code, and what it gives stands under it, so it also reads well on GitHub. A file that is not there yet is
made.

![A notebook](notebook.png)

- **Shift+Enter** runs the cells down to this one and goes on to the next; so does its number, and **Run all** runs
  everything. **Stop** ends what runs too long.
- A cell is what you would write in `main`, with imports, functions and types among it. What it ends with is shown.
  Names of one cell are there in those after it.
- Text is Markdown: click it to change it, Escape when done. What you write is saved as you go.
- An error says its cell and the line in it. The cells before still give what they give.

Numbers, texts, `Bool`, `Json`, a `Matrix` or `Tensor` and a picture (`Image`) are shown. For a type of your own, say how:

```elya
import elya/shown / {IO, Draw}
type Pair { Pair(Int, Int) }
instance Shown(Pair) { fn shown(x) { match x { Pair(a, b) -> Says(int.to_string(a) <> " and " <> int.to_string(b)) } } }
```

`Pictured(image)` shows a picture instead, and `shown.picture(1, image)` shows one from anywhere in a cell.

**Every run starts from the first cell**, so what you see is always what the page as it stands gives: there is no
hidden state from a cell you have since changed. The other side of it: a cell that takes a minute takes it again each
time. Keep what it made in a file (`elya/bytes`), or run it on its own first.

## Jupyter

Elya is also a language of [Jupyter](https://jupyter.org). With Python and Jupyter there (`pip install jupyterlab`), once:

```
elya notebook --jupyter
```

![A page in JupyterLab](jupyter.png)

Then `jupyter lab` has Elya for new notebooks. It works as above: a cell knows the names of those run before it, what it ends with is
shown, pictures too, Tab completes, Shift+Tab tells about a function, and the square stops what runs too long.

- Each cell is run with those before it, as one program, and only what the new one gives is shown. So what an earlier cell does to a file or
  a computer elsewhere it does again.
- A cell that you change and run again takes its old place. One that declares a name anew, `fn area` say, replaces the cell
  that had it.

A page goes from one form to the other, with what it gave:

```
elya notebook first.md --to first.ipynb
elya notebook first.ipynb --to first.md
```

## Without a page

`elya notebook first.md --run` runs every cell and saves the file, with no page, and its status is 1 when a cell is
wrong. `--port 8000` serves it there without opening a browser. The page is for this computer only, and its address has
a key in it that no other page knows.
