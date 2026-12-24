# A notebook run without its page (spec 2026-12-24-elya-notebook): each cell's output
# stands under it, a wrong one says so by its own number, and the cells before it
# still give theirs. Running it again changes nothing.
cat > n.md <<'E'
# A *notebook*

```elya
import elya/tensor
let x = 6
x * 7
```

Functions stay; braces { in "text }" do not count:

```elya
fn twice(n: Int) -> Int {
  n * 2   // } {
}
io.println("}")

twice(x)
```

```elya
import elya/draw / {Draw}
let grey = Rgb(0.5, 0.5, 0.5)
draw.image(4, 3, fn() { clear(grey) })
```

```sh
not Elya's
```

```elya
type Pair { Pair(Int, Int) }
Pair(1, x)
```

```elya
tensor.matrix(2, 2, fn(i: Int, j: Int) { float.of_int(i + j) })
```
E
cp n.md wrong.md
"$ELYA" notebook n.md --run 2> /dev/null; echo "status $?"
cat n.md
cp n.md once.md; "$ELYA" notebook n.md --run; cmp n.md once.md && echo same
printf '\n```elya\nlet s = "a"\ns + 1\n```\n\n```elya\n1 / 0\n```\n' >> wrong.md
"$ELYA" notebook wrong.md --run; echo "status $?"
sed -n '/^let s/,$p' wrong.md; grep -c '^42$' wrong.md
printf '```elya\nio.println("first")\n```\n\n```elya\nlet n = 0\n1 / n\n```\n' > stops.md
"$ELYA" notebook stops.md --run; echo "status $?"
cat stops.md
"$ELYA" notebook; echo "status $?"
# Jupyter's files, there and back.
"$ELYA" notebook n.md --to j.ipynb; echo "status $?"
grep -o '"nbformat": 4' j.ipynb
"$ELYA" notebook j.ipynb --to back.md; echo "status $?"
sed 's/back-/n-/' back.md | cmp - n.md && echo the same page
for p in n-*.png; do cmp "$p" "back-${p#n-}" && echo the same picture; done
"$ELYA" notebook j.ipynb; echo "status $?"
"$ELYA" notebook n.md --to n.txt; echo "status $?"
ls
