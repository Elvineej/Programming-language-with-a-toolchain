# Type classes

A *class* names some functions that many types can have; an *instance*
gives them for one type. A function written against the class works for
every type that has an instance.

```elya
type List(a) { Nil, Cons(a, List(a)) }

class Num(a) {
  fn add(x: a, y: a) -> a
  fn zero() -> a
}

instance Num(Int) {
  fn add(x, y) { x + y }
  fn zero() { 0 }
}

instance Num(Float) {
  fn add(x, y) { x +. y }
  fn zero() { 0.0 }
}

fn sum(xs: List(a)) -> a {
  match xs { Nil -> zero()  Cons(x, rest) -> add(x, sum(rest)) }
}

pub fn main() {
  io.println(int.to_string(sum(Cons(1, Cons(2, Cons(3, Nil))))))
  io.println(float.to_string(sum(Cons(1.5, Cons(2.25, Nil)))))
}
```

```
6
3.75
```

## Classes

`class Name(a) { … }` has one type variable and lists its methods, each
written like an effect's operation: parameters with their types, and a
result. Each method must take the class's type itself as a parameter, or
give it as its result (`zero() -> a`): that is where the instance is found.

A method is called like any function: `add(x, y)`. It is a function of the
file that declares the class, so another file calls it `m.add(x, y)`
(with `pub class`); a method can also be passed as a value.

## Instances

`instance Name(T) { fn … }` gives the class's methods for `T`, which is a
type's name, with or without arguments: `instance Show(Int)`,
`instance Show(Point)`, `instance Show(List(a))`. An instance's methods may
leave their types out; they are pure unless they say otherwise.

When the class is in the same file, an instance's method takes its types
from the class's signature (the class's variable replaced by the
instance's type), so a method of the wrong type is an ordinary type error.

## Defaults

A method in a class may have a body: its *default*, used by an instance
that does not give the method. A default may call the class's other
methods:

```elya
class Eq(a) {
  fn eq(x: a, y: a) -> Bool
  fn ne(x: a, y: a) -> Bool { !eq(x, y) }
}
instance Eq(Int) { fn eq(x, y) { x == y } }
```

`ne(1, 2)` is `True`, through the default. An instance may give every
method, some, or none (`instance Describe(Dog) { }`, all defaults).

An instance for a generic type may use the class at its argument, as
`show` for a list shows each item:

```elya
class Show(a) { fn show(x: a) -> String }
instance Show(Int) { fn show(x) { int.to_string(x) } }
instance Show(List(a)) { fn show(xs) { "[" <> items(xs) <> "]" } }

fn items(xs: List(a)) -> String {
  match xs { Nil -> ""  Cons(x, Nil) -> show(x)  Cons(x, rest) -> show(x) <> ", " <> items(rest) }
}
```

`show(Cons(Cons(1, Nil), Cons(Cons(2, Cons(3, Nil)), Nil)))` is
`[[1], [2, 3]]`.

## Superclasses

A class may need another for the same type: `class Ord(a) : Eq(a)` says
every instance of `Ord` comes with one of `Eq`, so `Ord`'s defaults can use
`eq`:

```elya
class Eq(a) { fn eq(x: a, y: a) -> Bool }
class Ord(a) : Eq(a) {
  fn lt(x: a, y: a) -> Bool
  fn le(x: a, y: a) -> Bool { lt(x, y) || eq(x, y) }
}
```

An `instance Ord(T)` without an `instance Eq(T)` is an error (E0441). A
class may name several superclasses: `class Num(a) : Eq(a), Show(a)`.

## Constraints

A function may say which classes its type variables need, after its
result type:

```elya
fn sum(xs: List(a)) -> a where Num(a) {
  match xs { Nil -> zero()  Cons(x, rest) -> add(x, sum(rest)) }
}
fn report(x: a, xs: List(b)) -> String where Show(a), Num(b) { show(x) }
```

Then a use of the function at a type with no instance is an error where it
is used, by `elya check` too:

```
[E0440] Error: no instance Num(String): `sum` needs Num(a)
```

A constraint is optional: a function without one still works at every type
that has the instances it uses, found when the program is built. Each
constraint names one class and one of the function's type variables.

## When an instance is missing

A method used where the type that picks its instance is known, with no
instance for that type, is an error (`elya check` too):

```
[E0440] Error: no instance Show(String) for `show`
```

Inside a generic function the type is not known until the function is
used, so there the instance is found when the program is built, and a
missing one is refused by name:

```
elya: build: unsupported class method `show`: no instance Show(Bool)
```

An instance whose method has another type than the class says is refused
when built the same way.

## Values of different types

A `List(a)` holds values of one type. To hold several types that share
classes, name them together with `any`:

```elya
class Area(a) { fn area(x: a) -> Float  fn scale(x: a, k: Float) -> a }
class Show(a) { fn show(x: a) -> String }

type Drawable = any(Area, Show)

let shapes = Cons(Drawable(Circle(1.0)), Cons(Drawable(Square(2.0)), Nil))
```

`Drawable(x)` takes a value of any type with those instances. A
`Drawable` has the instances itself, so `area(d)`, `show(d)` and functions
that want them work on it; `scale(d, 2.0)` is a `Drawable` again. A
superclass comes with its class.

What it holds is not known afterwards: it cannot be taken apart with
`match` or compared with `==`, and it cannot hold a `linear` value. Each
method must take one value of the class's type, and give it back alone or
not at all, so a class with `same(x: a, y: a)` cannot be in an `any`
(E0444): the two might be of different types.

## Not yet

Constraints that are required (a class method used at a type variable
without one is accepted), methods with type variables of their own in an
`any`, classes with more than one type, and operators
(`+`) through a class.

## Classes over type constructors

A class's variable can stand for a type constructor such as `List` or
`Maybe`: write it applied, `f(a)`, and name the constructor alone in the
instance (spec `2026-12-19-elya-higher-kinds`).

```elya
type Maybe(a) { None, Some(a) }

class Functor(f) { fn map(x: f(a), g: fn(a) -> b) -> f(b) }
instance Functor(List) { fn map(x, g) { match x { Nil -> Nil  Cons(h, t) -> Cons(g(h), map(t, g)) } } }
instance Functor(Maybe) { fn map(x, g) { match x { None -> None  Some(v) -> Some(g(v)) } } }

fn twice(x: f(Int)) -> f(Int) where Functor(f) { map(x, fn(n: Int) { n * 2 }) }
```

`map` then works on lists and on `Maybe`, and `twice` on anything with a
`Functor`. A constructor of more arguments works too: `f(a)` against
`Map(String, Int)` makes `f` `Map(String)`. A type declaration can apply
its parameter too: `type Labelled(f) { Labelled(String, f(Int)) }` holds a
list of Ints, a `Maybe(Int)`, or any other container of Ints.

