# Packages (design)

Date: 2026-12-24. Status: done. The maintainer: "Add package manager, a debugger, a formatter".

- **P1, a package is a repository on GitHub, a version a tag** `v1.2.0`. No server of ours to keep up, no account to make. The versions are read from
  `info/refs`, what git itself asks, so there is no limit on questions; the files come as `archive/refs/tags/v1.2.0.tar.gz`, or a commit's.
- **P2, `elya.toml`** says what is wanted (`shapes = "github:ann/shapes@v1.2.0"`, or `path:../shapes`, read where it stands), **`elya.lock`** what was got, with one
  SHA-256 over the names and contents of the files. A sum that differs stops.
- **P3, one version of each package in a program**, the newest of those wanted that are alike (the first number the same, or the first two while it is 0): a
  minimum is what `elya.toml` says. Others are a conflict that is told, with who wants what.
- **P4, a package can do what its import grants** (E0606, as any module), and `elya add` says what that would be, asked of the checker with a program that grants
  nothing. Nothing is run when a package is fetched: no scripts, no links, only modules, the manifest and the license are taken.
- **P5, names**: `import shapes` is a file of the project's, else the package's. Inside, a package's module is `-shapes/area` (`resolve.elya`), so the two are never
  taken for one another, and a package never sees the project's files, only its own and other packages'.
- **P6, all or nothing**: fetched into `.elya/next`, which becomes `.elya/packages` when everything is there.
- **P7, with the computer's `curl` and `tar`**, which Windows has since 2018. `https` only.

`ELYA_GITHUB` names another place, for `tests/cli/packages.sh`.

Not here: private repositories, other places than GitHub, a list to search, C files in a package, finer effects than `IO`.
