# Tensors and learning

## `elya/tensor`

A tensor is numbers in up to four directions. It never changes: every operation gives a new one, made on
every core when it is large, so you can hold it in as many places as you like.

```elya
import elya/tensor

let a = tensor.matrix(2, 3, fn(row, col) { float.of_int(row * 3 + col) })
let b = tensor.add(a, tensor.of_array(tensor.one(3), xs))     // a row of 3, added to each row
let c = tensor.dot(a, tensor.transpose(b))                    // the product of matrices
io.println(tensor.to_string(c))
```

- **Sizes**: `one(n)`, `two(rows, cols)`, `three(a, rows, cols)`, `four(a, b, rows, cols)`. Two tensors go together when each part
  of their sizes is the same or 1; what is 1 is used again for each of the other's.
- **Making**: `of_array(size, xs)`, `matrix(rows, cols, f)`, `build(size, f)`, `full(size, x)`, `number(x)`, `normal(size, seed)`.
- **Number by number**: `add`, `sub`, `mul`, `div`, `least`, `most`, `above`; `exp`, `log`, `tanh`, `sigmoid`, `relu`, `sqrt`, `square`,
  `abs`, `sin`, `cos`, `scale(k, more, a)`; `map(f, a)` for any function.
- **Fewer**: `sum`, `mean`; `sum_along(part, a)` and `most_along(part, a)`, where part 2 is the rows and 3 the columns; `best(a)`, each row's
  column with the largest number; `softmax`.
- **Matrices and pictures**: `dot`, `transpose`, `reshape`, `rows`, `cols`, `pick`, `under`; `conv(pictures, filters, edge)`, `pool(k, a)`.
- **Reading**: `get(a, row, col)`, `at(a, i, j, row, col)`, `value(a)` for one of a single number, `numbers(a)`.

A mistake with sizes stops the program and says both sizes. [`elya/shaped`](#elyashaped-sizes-the-compiler-checks) finds it before.

### Faster, with fewer digits

A tensor has numbers of 64 bits. `tensor.single(t)` gives one of 32: seven digits, half the memory and about twice the speed. Whatever
is made from it has 32 bits too, so it is enough to do it to a model's weights and what it learns from. Large products and
filters of such tensors are worked out on the graphics card when there is one that can. `tensor.double(t)` goes back.

## `elya/learn`

![What a small network says of every place, after learning from the points](learnt.png)

`examples/17_learn.elya` makes this picture in about a second. Write what is calculated with `learn`'s functions instead of
`tensor`'s, and `learn.slopes` finds which way to change each number to make the result smaller:

```elya
import elya/learn / {Learn}

fn off_by(ws: Vars) / {Learn} -> Var {
  match ws { VarAnd(w, VarAnd(b, _)) -> learn.error(learn.layer(learn.given(x), w, b), right) }
}
match learn.slopes(TensorAnd(w, TensorAnd(b, TensorsEnd)), off_by) {
  Learned(how_far, slopes) -> …
}
```

- `learn.down(rate, tensors, slopes)` takes one step. `learn.adam(tensors)` and `learn.better(rate, adam, slopes)` take better ones;
  `learn.now(adam)` is where they are.
- `learn.error(a, right)` is the mean square off; `learn.surprise(a, right)` is for telling things apart: rows of numbers,
  and the column that should be the largest.
- `learn.given(t)` is a tensor that is not learnt.
- `learn.step(a, result, back)` adds an operation of your own.

A network with two layers of filters learnt handwritten digits (8 by 8 dots) from 1,500 of them and read 294 of 297 others
rightly, in 40 seconds on two cores.

## `elya/shaped`: sizes the compiler checks

A `Tensor` finds out that its sizes do not fit when the program runs. A `Grid(r, c)` has them in its type:

```elya
import elya/shaped / {Learn}

let a = shaped.matrix(2, 3, fn(i, j) { float.of_int(i + j) })
let b = shaped.matrix(3, 4, fn(i, j) { 1.0 })
shaped.dot(a, b)       // a Grid(2, 4)
shaped.dot(b, a)       // a type error: expected `3`, found `4`

fn layer(x: Grid(n, 2), w: Grid(2, 8)) -> Grid(n, 8) { shaped.dot(x, w) }
```

- `Stack(n, colours, r, c)` is for pictures: `shaped.conv` works out the size that is left, and `shaped.halved` wants even ones.
- `GridVar` and `StackVar` are the same for `learn`: `shaped.learnt(2, 8, w)` says what size `w` is to have, and the
  network is then checked before the program runs.
- `shaped.any(t)` is for a tensor read from a file: `match` it with `AnyGrid(r, c, g)`, then `if c == 3 { .. }`.
- `shaped.tensor_of(g)` gives the tensor back, for what is not in `elya/shaped`.

How sizes in types work is in [Sizes in types](sizes.md).

## `elya/random`

Chance that is the same each time. A `Seed` is a value, and number `i` of a seed is always the same number:

```elya
let s = random.seed(42)            // random.seed(time.now_ms()) for another each time
let x = random.float(s, 0)         // from 0 to 1
let n = random.normal(s, 1)        // around 0
let k = random.below(s, 2, 6)      // 0 to 5
let t = random.split(s, 7)         // a seed of its own for another part of the program
```
