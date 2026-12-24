# Packages: what others wrote

A package is a folder of modules that somebody put on GitHub. Elya fetches it, keeps it where it is, and says what it may do.

## A project

```sh
elya new app
cd app
elya run main.elya
```

makes a folder with a program and `elya.toml`, which says what the project uses.

## Using a package

```sh
elya add ann/shapes            # the newest version on github.com/ann/shapes
elya add ann/shapes@v1.2.0     # this one
```

```text
fetching ann/shapes v1.2.0
added shapes v1.2.0
  import shapes
It can only calculate: no files, no network, nothing printed.
```

The last lines matter. **A package cannot do more than your `import` lets it.** One that wants to print, read files or use the network says
so, and then its import has to say `import talk / {IO}`; without that, your program does not compile. A new version that wants more than the
old one stops compiling too, until you agree.

`import shapes` gives `shapes.elya` of that package, and `import shapes/area` its `area.elya`. A file of your own with the same name comes first.

| | |
|---|---|
| `elya add ann/shapes` | fetch it, or another version of it |
| `elya remove shapes` | take it away |
| `elya update` | newer versions that are like those there are: 1.3 for 1.2, not 2.0 (0.3.2 for 0.3.1, not 0.4) |
| `elya install` | fetch everything again, for example after `git clone` |

Two files say what there is. Keep both with your project:

- `elya.toml` is yours: the name, and what you asked for.
- `elya.lock` is Elya's: exactly what was fetched, with a sum (SHA-256) of its files. If an author puts something else under the same
  version, `elya install` notices and stops.

The files themselves are in `.elya/`, which need not be kept.

If two packages want versions of a third that are alike, the newer one is used. If they are not alike, Elya says who wants what.

## Making a package

```sh
elya new shapes --lib
```

makes `shapes.elya`, with what others will get, and `try.elya`, to try it. When it is good, put the folder on GitHub (in a repository
of its own) and give the version a tag:

```sh
git tag v1.0.0
git push origin v1.0.0
```

Others can `elya add you/shapes` from then on. Add 1 to the first number when something that worked no longer does, to the second for
something new, to the third for a mistake put right. What it needs itself goes into its own `elya.toml`, with `elya add`.

While you work on two things at once, `elya add path:../shapes` uses the folder beside your project, as it is now.

## Good to know

- Packages come from public repositories on GitHub. There is no list of all of them yet.
- Only `.elya` files, `elya.toml` and the license are taken. Nothing in a package is run when it is fetched.
- What a package may do is as fine as its effects are: `IO` is files, network and printing together.
