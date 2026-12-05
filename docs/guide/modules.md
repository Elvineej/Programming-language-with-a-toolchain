# Modules

A program need not live in one file. Elya's modules let you split a program
into smaller pieces, give each piece an interface, and say what effects a
dependency may perform.

A *module* is a file. An *import* makes its public functions and its type
and effect declarations available to another file. An import can also grant
effects: a dependency that can perform an effect must be given permission
to do so.

Every example below is a complete program in its own directory in
[`modules/`](modules/). Run one from the repository root with

```sh
cargo run -p elya-cli -- run docs/guide/modules/01_import/main.elya
```

or `elya run docs/guide/modules/01_import/main.elya` with the `elya` binary.

The output shown is what the program prints. `elya run --value` also
prints the value returned by `main`.

## 1. Importing a module

`import m` loads the file `m.elya` beside the root program and binds the
name `m`. A function declared `pub fn` in that file can be called as
`m.f(...)` in the importing file.

[`main.elya`](modules/01_import/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import m

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(m.twice(21)))
}
```

[`m.elya`](modules/01_import/m.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn twice(n: Int) -> Int {
  n * 2
}
```

Output:

```text
42
```

The import does not bring `twice` into scope on its own: write
`m.twice(21)`, not `twice(21)`. A public module function is also a value,
so `let f = m.twice` followed by `f(21)` works too.

Only the root program's `main` is the entry point. A function named
`main` in an imported module is an ordinary function.

## 2. Paths and aliases

A module path can have several components. `import a/b` loads
`a/b.elya` and binds the last component, `b`. An `as` clause gives
the import another name.

[`main.elya`](modules/02_paths_and_aliases/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import a/b
import a/b as c

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(b.three()))
  io.println(int.to_string(c.three()))
}
```

[`a/b.elya`](modules/02_paths_and_aliases/a/b.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn three() -> Int {
  3
}
```

Output:

```text
3
3
```

Both names refer to the same module: each module is loaded once, however
many files import it. Paths are always relative to the root program's
directory, not the directory of the file writing the import.

Aliases are useful when two paths end in the same name. Each import
name in a file must be distinct and must not clash with a builtin
module's name. Imports cannot form a cycle.

## 3. Public and private functions

`pub` marks a function as part of a module's interface. Without it,
the function is private to its file. A public function can use private
helpers without exposing them to its callers.

[`main.elya`](modules/03_visibility/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import util

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(util.quad(10)))
}
```

[`util.elya`](modules/03_visibility/util.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

fn twice(n: Int) -> Int {
  n * 2
}

pub fn quad(n: Int) -> Int {
  twice(twice(n))
}
```

Output:

```text
40
```

The importing file can call `util.quad`, but not `util.twice`: the
latter is rejected with E0602, `` `twice` is private to module `util` ``.
Inside `util.elya`, both functions are available by their unqualified
names.

Private functions let you change how a module works without changing
the interface its callers use.

## 4. Types and constructors

Unlike functions, types and constructors cross an import unqualified.
A type declaration is visible in its own file and in every file that
imports its module directly; it needs no `pub` marker.

[`main.elya`](modules/04_types/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import values

fn get(o: Lookup(Int)) -> Int {
  match o {
    Found(n) -> n
    Missing -> 0
  }
}

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(get(values.find(7))))
  io.println(int.to_string(get(values.find(0))))
  io.println(int.to_string(get(Found(42))))
}
```

[`values.elya`](modules/04_types/values.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

type Lookup(a) {
  Missing,
  Found(a)
}

pub fn find(n: Int) -> Lookup(Int) {
  if n > 0 { Found(n) } else { Missing }
}
```

Output:

```text
7
0
42
```

Notice the difference: the function is `values.find`, but the type
is `Lookup(Int)` and the constructors are `Found` and `Missing`. The
importing file can construct values as well as inspect values the module
returns.

Types and constructors must have unique names in their respective
name spaces across the program. An import does not re-export the
declarations of its dependencies: a file that uses a type or constructor
must import the module that declares it directly.

## 5. Effects across modules

Effects and their operations cross an import in the same way as types
and constructors. A module can declare an effect, perform its operations,
and leave their meaning to a handler in the importing file.

An import must grant the effect when the module's public interface
can perform it.

[`main.elya`](modules/05_effects/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import pricing / {Price}

pub fn main() / {IO} -> Unit {
  let result = handle {
    pricing.total(6)
  } with {
    Price.rate() -> resume(7)
    return(x) -> x
  }
  io.println(int.to_string(result))
}
```

[`pricing.elya`](modules/05_effects/pricing.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

effect Price {
  fn rate() -> Int
}

pub fn total(quantity: Int) / {Price} -> Int {
  quantity * rate()
}
```

Output:

```text
42
```

The module knows how to calculate a total, but it does not decide
the price. The importing file supplies that decision by handling
`Price.rate` and resuming with `7`.

The import grants `Price`; the handler gives `Price` its meaning.
These are separate responsibilities. The grant does not install a
handler, and installing a handler does not supply a grant.

See the [effects guide](effects.md) for how handlers and `resume` work.

## 6. Granting an effect

An ordinary module import grants exactly the effects listed after
`/`. An import without a list, such as `import m`, grants nothing:
it is equivalent to `import m / {}`.

The built-in effect `IO` is a capability like any other effect.
A module whose public interface can perform `IO` must be granted it.

[`main.elya`](modules/06_grants/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import m / {IO}

pub fn main() / {IO} -> Unit {
  m.greet()
}
```

[`m.elya`](modules/06_grants/m.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn greet() / {IO} -> Unit {
  io.println("hello from m")
}
```

Output:

```text
hello from m
```

The importing file explicitly allows `m` to perform `IO`. The runtime
handles that effect, just as it handles the importing file's own `IO`.

The checker looks at what the module's public functions expose,
including their inferred effects. A function returned by a module
that can perform `IO` needs the grant too; returning a function does
not hide its effects.

An effect a module performs and handles entirely inside itself need
not be granted if its public interface does not expose it. Similarly,
a callback supplied by the importing file may perform an effect of
its own without that effect necessarily belonging to the module.

Grants are checked at every import boundary. If a module imports a
dependency and exposes its effects through its own interface, the
module's importer must grant those effects too.

A grant may list more effects than the module uses, but each name
must be `IO` or an effect visible in the importing file.

## 7. Standard modules

The `elya/` prefix is reserved for the standard library. Some standard
modules, such as `elya/math`, are written in Elya itself and are
supplied by the toolchain. Others, such as `elya/io` and `elya/int`,
name builtins.

[`main.elya`](modules/07_standard/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import elya/math

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(math.gcd(84, 30)))
  io.println(int.to_string(math.pow(2, 10)))
  io.println(int.to_string(math.isqrt(81)))
}
```

Output:

```text
6
1024
9
```

No local `elya/math.elya` file is needed. The toolchain supplies
[`src/std/math.elya`](../../src/std/math.elya), and the import binds
its public functions under `math`.

Its functions used here are pure, so no effect grant is needed.
Standard modules written in Elya use the ordinary module import
and grant rules.

Builtin modules are already in scope: `io.println` and
`int.to_string` work without imports. An explicit `import elya/io`
is allowed, but a builtin module cannot be renamed or given an
effect list.

Other standard modules include `elya/map` for maps, `elya/console`
and `elya/clock` for effects and their handlers, `elya/files` for
files, and `elya/async` for cooperative scheduling.

## 8. A missing grant

Imports are checked before the program runs. This program imports
the same effectful module as example 6, but forgets the grant.

[`main.elya`](modules/08_missing_grant/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import m

pub fn main() / {IO} -> Unit {
  m.greet()
}
```

[`m.elya`](modules/08_missing_grant/m.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn greet() / {IO} -> Unit {
  io.println("hello from m")
}
```

`elya check docs/guide/modules/08_missing_grant/main.elya` rejects it:

```text
[E0606] Error: module `m` can perform `IO`, which this import does not grant
```

The diagnostic points to the import and names the public function
that exposes the effect. Nothing is printed by `greet`: the program
never starts.

The `/ {IO}` on `main` describes what `main` may perform; it does
not grant `IO` to its dependencies. If `m` is meant to perform
`IO`, change the import to `import m / {IO}`. Otherwise, change the
module so its interface no longer exposes `IO`.

## 9. Invalid grant lists

An import's effect list must name effects the importing file can
see, and each name may appear only once.

[`main.elya`](modules/09_duplicate_grant/main.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

import m / {IO, IO}

pub fn main() / {IO} -> Unit {
  io.println(int.to_string(m.answer()))
}
```

[`m.elya`](modules/09_duplicate_grant/m.elya)

```elya
// Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
// SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)

pub fn answer() -> Int {
  42
}
```

`elya check docs/guide/modules/09_duplicate_grant/main.elya` rejects it:

```text
[E0607] Error: `IO` is listed twice
```

Remove the second `IO` to fix the list. Since `m.answer` is pure,
the whole list can be removed too. A list naming an unknown or
invisible effect is also E0607.

Other module errors you may meet:

| Code | Meaning |
|------|---------|
| E0600 | The imported module does not exist. |
| E0601 | The imports form a cycle. |
| E0602 | The referenced function is private to its module. |
| E0603 | The module has no function of that name. |
| E0604 | An import name clashes with another name, or a builtin module is renamed. |
| E0605 | A declaration belongs to a module this file does not import. |
| E0606 | The module's interface exposes an effect its import does not grant. |
| E0607 | A grant names an invisible effect or names an effect twice. |
| E0608 | A builtin module import has an effect list. |

To find the cause of a module error, start at the import: which file
does it name, which declarations does it make available, and which
effects does it grant?

## Further reading

The [effects guide](effects.md) explains the effects that imports
grant. The [standard library](../../src/std/) contains larger
modules written in Elya itself, and
[`tests/modules.rs`](../../tests/modules.rs) contains more multi-file
programs and examples of module diagnostics.
