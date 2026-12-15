# Elya: type classes, first slice

Date: 2026-12-15. Roadmap: the type-system list's first item, "type
classes: generic mathematical interfaces". Compiler in Elya only.

## C1 Syntax

```
[pub] class Name(a) { fn m(x: a, …) -> T  … }
instance Name(T) { fn m(x, …) { … }  … }
```

`class` and `instance` are words only at the top level and followed by a
type's name, so programs may still name values so. A class's methods are
written as an effect's operations (typed parameters, a result).

## C2 Desugaring, in the parser

- A class's method `m` becomes an ordinary generic function `m`, typed by
  its signature, pure, whose body is `$class.Name.m.w(params)`. `w` is the
  position of the first parameter whose type is the class's variable, or
  `r` when only the result is; neither is refused (E0100).
- An instance's method `m` becomes the function `inst$Name$Head$m` (`Head`
  the instance type's name without arguments or module), public, pure
  unless it declares a row.

So resolution, type checking and inference are unchanged: a method is a
generic function, its uses are checked against its signature, and each
instance's functions are checked on their own (pure, so an instance cannot
perform effects the class's signature hides).

## C3 Instances are picked by the monomorphiser

When a generic function is made at ground types, `$class.Name.m.w(args)`
is ground too: the type at `w` names `Head`, and the call becomes a call of
`inst$Name$Head$m` (found in any module) at the argument and result types,
made like any generic function's instance. So an instance for `List(a)`
using `show` at `a` works, each use resolved where `a` is known, and a
method passed as a value works (its use is an instance of the method's
function).

No such function: the call becomes `$noinst.Name.Type.m`; an instance whose
function does not fit those types: `$badinst.…`. The back end's check
(the one that refuses unsupported programs) names either:
`class method `show`: no instance Show(String)`.

This is checking at instantiation, as C++ templates do: inside a generic
function a missing instance is found when the program is built, without a
source position (C4 finds the others). A later slice adds constraints to schemes
(`where Num(a)`), checked by the type checker.

## C4 Missing instances found by the checker

After inference without errors, in a program with a class, each use of a
method (a name, or `m.name`) is looked up in the recorded types: when the
type at the method's `w` is ground, and no function
`inst$Class$Head$method` exists in the program, E0440 at the use ("no
instance Show(String) for `show`", label "used at `String` here"). A use
whose type there still has a variable (inside a generic function) is left
to C3. A program without a class is not walked, so its diagnostics are
unchanged.

## C5 Defaults

A class's method may be followed by a block: its default, the generic pure
function `default$Class$method` (its span its block's, apart from the
method's). Each instance also declares a marker, `inst$Class$Head$(it: T) ->
Int`, saying it exists. In C3, no instance function for the method, but the
marker and a default: the default is called, made at the call's types (so
its own calls of the class's methods resolve at that type). C4 accepts the
same. The class method's `$class` callee has a one-byte span of its own, so
its function type and the call's result type are recorded apart.

## C6 Typed instances

After parsing a file, each instance method whose class is in the same file
takes the types it leaves out from the class's signature, the class's
variable (the annotation at `w`) replaced by the instance's type (the
marker's parameter). So a method of the wrong type is an ordinary type
error (E0400) there; across files, C3 still refuses it by name.

## C7 `where` constraints

`fn f(...) -> T where Class(v), ... { ... }` (`where` a word only there).
parse_fn carries each constraint out as a first statement `$where.Class.v()`
of the body; the module's loop takes them out again and declares a marker
`where$f$Class$v` (a function returning 0) for each. In C4, a use of `f`
(a name or `m.f`) is checked against each marker: `v`'s first place in
`f`'s written parameter types, then its result, is followed into the use's
recorded function type; when that type is ground and the instance's marker
(C5) is missing, E0440 "no instance Num(String): `sum` needs Num(a)" at
the use. Constraints are optional: none is required for a class method used
at a variable (the monomorphiser still checks those), and nothing is
checked inside the constrained function.

## C8 Superclasses

`class C(a) : S(a), T(a) { ... }`: each superclass is a marker `super$C$S`
(the variable must be the class's own). After C4, each instance marker
`inst$C$H$` of a class with superclasses needs `inst$S$H$` for each, or
E0441 at the instance's type ("instance Ord(Bool) needs an instance
Eq(Bool)"). The superclass's methods are usable in the class's defaults
as they always were (resolved at the instance's type when made).

## Checks

`tests/golden/elya-only/classes.elya`: Num at Int, Float and Float32 through
one generic `sum`; Show at Int, Bool, String, a data type, and `List(a)`
nested; a method passed to `map`. `classes_refused.elya`: a method without
the class's type. `classes_no_instance.elya`: E0440. `tests/cli/classes.sh`: no instance, a wrong instance,
and `class`/`instance` as ordinary names. A class in one file with
instances in two files was tried by hand.

## Later

Required constraints; classes over type constructors (`Functor`,
needs higher-kinded types); operators through `Num`.
