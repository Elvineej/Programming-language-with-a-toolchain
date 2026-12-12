# Board targets in the driver in Elya

Date: 2026-12-12. The last item of driver parity, and the start of bare
metal (the maintainer's order of 2026-12-11).

## Why

Rust's `elya build --target cortex-m3|riscv32` builds an ELF that QEMU (and
a real board) runs with no operating system: the program compiled for the
board's processor, the runtime built freestanding (`-DELYA_FREESTANDING`,
no C library), `boards/common/mem.c`, the board's `board.c` and
`startup.s`, linked by `ld.lld` with the board's `link.ld` and its GCC's
`libgcc`. The driver in Elya builds for the host only.

## What

- **B1** `elya build <file> --target cortex-m3|riscv32 [-o <out>]`: the
  IR as for the host, then clang for the board (`--target=thumbv7m-none-eabi
  -mcpu=cortex-m3 -mfloat-abi=soft`, or `--target=riscv32-unknown-elf
  -march=rv32imac -mabi=ilp32`, `-O2`), the runtime, `mem.c`, `board.c`
  and `startup.s` freestanding (and with short enums, as the board's libgcc
  is built), then the board's GCC links them with `-nostdlib -T link.ld
  -lgcc`, which finds its own libgcc (the driver cannot read a program's
  output, so it cannot ask `-print-libgcc-file-name` and hand the path to
  `ld.lld` as Rust's does). The boards' files are a release's `lib/boards`
  (`scripts/bootstrap.sh` lays them out), else the repository's. `--target
  host` is the default; the output defaults to `<stem>.elf` on a board; an
  unknown target names the targets (status 2).
- **B2** The IR made for the machine: its triple and data layout, and
  `nounwind` on every function (no unwinder on a board).
- **B3** 32-bit ARM: a `tailcc` signature whose stacked arguments end 1 to 8
  bytes past a multiple of 16 gets one more `i64` parameter, `poison` at
  every call (Rust's `arm_tail`: LLVM 18's two roundings of the callee-popped
  area disagree there).
- **B4** 32-bit RISC-V: LLVM 18 has no `tailcc` there, so every Elya
  function gets one type, twelve `i32` words in and an `i64` out under
  `fastcc`, a parameter one word (a pointer by `ptrtoint`, a Bool
  zero-extended) or two (an `Int`, low half first), the rest `poison`
  (Rust's `rv_tail`); a function needing more words is refused by name.
- **B5** `run` and `check` stay host-only (`--target` with them is a usage
  error, status 2); a board program is run by QEMU (`docs/boards.md`).

The rewriting is a pass over the IR's text (`selfhost/board.elya`): the
back end writes each `define` on one line ending ` {` with `entry:` next,
and each call on one line ending with its arguments.

## Checks

- `scripts/boards.sh <elya>`: the eleven programs of Rust's board test
  (`tests/boards/`) built for both boards and run in QEMU print what the same
  compiler's `run` prints on the host, stdout and stderr each, with its
  status: 22 agree. The release workflow runs it on Linux with the
  bootstrapped compiler.
- Negative controls: without B3's padding, three programs hard-fault on the
  Cortex-M3 (closures, queens, sort); without B4, clang stops on every
  RISC-V program ("Unsupported calling convention"); without B2, the link
  needs libgcc's unwinder (`abort` undefined).
