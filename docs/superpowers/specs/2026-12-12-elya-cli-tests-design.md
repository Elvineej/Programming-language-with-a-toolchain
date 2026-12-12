# The CLI tests (2026-12-12)

The golden programs check what a program does; they leave out on purpose
what depends on the host (files, arguments, standard input, `io.run`,
`io.os`, `io.exe_path`, the clock, traces) and the CLI itself (`build`'s
output, usage errors, `--version`, the dumps). The Rust tests that check
those (`run_cli`, `build_cli`, `help_cli`, `files_and_arguments`, `trace`,
`timers`, `io_run`, `io_os`, `io_exe_path`; see the test inventory of the
same day) drive Rust's own CLI or evaluator, so they go with Rust. This is
their replacement, which runs any `elya`.

## C0. The set and its runner

`tests/cli/<name>.sh` is a POSIX shell script; `scripts/cli.sh <elya>` runs
each in an empty directory of its own with `ELYA` naming the compiler and
`X` the executables' suffix, no input, a limit of 120 seconds, and compares
its stdout, stderr and status with `tests/cli/<name>.expect` (a header
`status N stdout B stderr B`, then the bytes). `--write` records what the
given compiler does. A script prints only what every compiler and platform
must agree on: paths relative, a platform's name tested rather than
printed, a message tested for its words (`grep -c`) where the compilers'
wording may differ.

The expectations are recorded with the compiler in Elya and checked by
reading them against the Rust tests' assertions; the release workflow runs
the set on Linux and Windows with the compiler it has just bootstrapped.

## C1. `run`'s arguments, as Rust's

The set found that the driver in Elya took a stray argument before `--` as
nothing at all: `run p.elya --record t.tr` ran live and wrote no trace,
`run --record --replay p.elya` wrote a trace named `--replay`, and
`run --record p.elya p.elya` **overwrote the program with its trace**.
Now, as Rust's: elya's own arguments up to `--` may only be the flags the
command takes (`--runtime`, `--std`, `--target`, `--dump`, and `-o` for
`build`), each with its value, or it is a usage error (status 2); a trace
path that starts with `--` or is the program itself is refused by name.

## C2. `run` leaves nothing behind

`run` built the program beside the source as `build` would, and left it and
its `.ll` there; with a file of the user's of that name (`p` beside `p.elya`)
it overwrote it. Now `run` builds `<stem>-elya-run` (`.exe` on Windows),
and removes it and its `.ll` once the program has ended, as Rust's `run`
leaves nothing. `build` still leaves its `.ll`: the bootstrap's fixed point
compares them.

## C3. `io.remove_file`

C2 needs a file removed, and the language had no way to: `io.remove_file(path)`
removes a file (never a directory), performing `IO`, failing by name as
`io.write_file` does (`cannot remove `p`: no such file or directory`, `...: it
is a directory`), and is recorded and replayed as `io.write_file` is (a
replay removes nothing). In both compilers, the evaluator, both back ends and
the runtime; a board has no files, so there it always fails by name.

A compiler that builds the driver must know `io.remove_file`, so the first
release (v0.1.0) must be this commit or later.
