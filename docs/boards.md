# Running Elya on QEMU boards

An Elya program builds for two boards as well as for the machine it is built
on: a Cortex-M3 (QEMU's `mps2-an385`) and a 32-bit RISC-V (QEMU's `virt`,
`rv32imac`). The program, the runtime and the board's start-up are linked with
no C library; the program writes what it writes on a host, and stops with the
same status.

## What you need

- An `elya`: a release (its `lib/boards` holds the boards' files), or the
  compiler written in Elya built from this repository; or Rust's, built with
  the `boards` feature, which needs an LLVM 18 with the ARM and RISC-V back
  ends (the official LLVM release has them; a vcpkg LLVM built for x86 alone
  does not):

  ```sh
  cargo build -p elya-cli --release --features boards
  ```

- `clang` and `ld.lld` (version 18).
- For the Cortex-M3, `arm-none-eabi-gcc`; for RISC-V,
  `riscv64-unknown-elf-gcc` (or `riscv32-unknown-elf-gcc`) with the
  `rv32imac/ilp32` multilib. Only their `libgcc` is used: 64-bit division and
  soft floats.
- To run the result, `qemu-system-arm` or `qemu-system-riscv32`.

With Rust's `elya`, `ELYA_CLANG`, `ELYA_LLD`, `ELYA_ARM_GCC` and
`ELYA_RISCV_GCC` name a tool when it is not on `PATH` under its usual name; a
missing tool is an error naming it. The compiler written in Elya uses `clang`
and links with the board's GCC (`arm-none-eabi-gcc`, `riscv64-unknown-elf-gcc`)
from `PATH`, which brings its `libgcc` (spec 2026-12-12-elya-board-targets).

## Build and run

```sh
elya build prog.elya --target cortex-m3          # writes prog.elf
qemu-system-arm -M mps2-an385 -display none -serial none -monitor none \
  -semihosting-config enable=on,target=native -kernel prog.elf

elya build prog.elya --target riscv32 -o prog-rv.elf
qemu-system-riscv32 -M virt -bios none -display none -serial none -monitor none \
  -semihosting-config enable=on,target=native -kernel prog-rv.elf
```

`--target host` is the ordinary build. Do not run QEMU with `-nographic`: it
makes QEMU's standard output non-blocking, and a write to a full pipe then
fails (the program stops with status 70).

### Output on the serial port (`--board-io uart`)

Semihosting asks a debugger to write and to stop; on a chip with no
debugger attached it stops the processor. Built with `--board-io uart`
(the compiler written in Elya; spec 2026-12-12-elya-bare-metal B1), a
program writes `io.println` and `io.eprintln` to the board's first serial
port (the MPS2's CMSDK UART0, `virt`'s NS16550), ends with a last line
`elya: exit <status>`, and then parks the processor:

```sh
elya build prog.elya --target riscv32 --board-io uart -o prog-uart.elf
qemu-system-riscv32 -M virt -bios none -display none -serial stdio -monitor none \
  -kernel prog-uart.elf          # stop QEMU after the `elya: exit` line
```

### Device registers (`mmio`)

`mmio.read8`, `mmio.read16`, `mmio.read32` (an address, the register's
value) and `mmio.write8`, `mmio.write16`, `mmio.write32` (an address and a
value) read and write a device register with a volatile access of that
width (spec 2026-12-12-elya-bare-metal B2). They perform `IO`. An address
outside 32 bits fails by name; on a host, where there are no device
registers, any of them fails by name. Keep the addresses in a handler of an
effect of your own, so the same program can run against a fake device:

```elya
effect Leds { fn set(v: Int) -> Unit }

// On the MPS2 board: FPGAIO LED0. A test handles `Leds` with a list instead.
fn on_board(body) {
  handle { body() } with {
    Leds.set(v) -> { mmio.write32(1073905664, v)  resume(Unit) }
  }
}

pub fn main() { on_board(fn() { set(3) }) }
```

`tests/boards/mmio/` holds a program for each board, run by
`scripts/boards.sh` (the MPS2 FPGA's LED register; the RISC-V CLINT's
`mtimecmp` and `mtime`).

### Interrupts, by polling (`irq`)

`irq.enable(line)`, `irq.disable(line)` and `irq.pending(line) -> Bool`
(spec 2026-12-12-elya-bare-metal B4). An interrupt never runs Elya code: the
board's handler sets the line's flag and masks the line, and the program
asks `irq.pending` when it chooses (it answers the flag and clears it), then
clears the device's request and enables the line again. Lines are the
board's: the Cortex-M3's NVIC interrupts 0 to 47, the RISC-V PLIC's sources
1 to 95; another line fails by name, and so does any `irq` call on a host.

```elya
// The MPS2's timer 0, line 8: 10 ms at 25 MHz.
mmio.write32(1073741832, 250000)    // RELOAD
mmio.write32(1073741824, 9)         // CTRL: enable, interrupt
irq.enable(8)
// ... later, in the program's own loop:
if irq.pending(8) {
  mmio.write32(1073741836, 1)       // INTCLEAR
  irq.enable(8)
}
```

The board programs `cortex-m3-timer-irq` and `riscv32-rtc-irq` (the
Goldfish RTC's alarm) in `tests/boards/mmio/` run both in QEMU.

## What a program sees

- Standard output and standard error, through semihosting; its exit status, as
  on a host.
- A clock: `time.now_ms` counts from the MPS2 FPGA's 100 Hz counter on the
  Cortex-M3 (steps of 10 ms) and from `mtime` on RISC-V; `time.sleep_ms` waits
  on it.
- No files, no arguments, no input, no environment variables, no settings
  (`ELYA_GC_STRESS` and the like are a host's): `io.file_exists` answers
  `False`, `io.arg_count()` 0, `io.read_stdin()` the empty string, and
  `io.read_file` and `io.write_file` stop with
  `elya: cannot read `<path>`: this platform has no files`, status 1.
  `io.run` stops with `elya: cannot run `<program>`: this platform cannot
  run programs`. `io.exit(status)` ends the program as the board's `exit`
  hook does, `io.os()` answers `none` and `io.exe_path()` answers `""`.
- A recursion deeper than the stack stops with
  `elya: native stack overflow: recursion deeper than the 1024 KiB stack`,
  status 1, as on a host: a 4 KiB guard below the stack (the MPU on the
  Cortex-M3, a locked PMP entry on RISC-V) catches it before it reaches
  anything else. Any other fault is named with where it was
  (`elya: hard fault at pc ...` or `elya: trap mcause ...`), status 70.

## Memory

| | Cortex-M3 (`mps2-an385`) | RISC-V (`virt`) |
|---|---|---|
| Code | 4 MiB at 0 | in RAM, first |
| RAM | 4 MiB at `0x20000000` | 128 MiB at `0x80000000` |
| In RAM, in order | guard, stack, data, fault stack, heap | code, guard, stack, data, trap stack, heap |
| Stack | 1 MiB | 1 MiB |
| Heap | the rest of RAM | the rest of RAM |

The board files are in `crates/codegen/boards/` (`cortex-m3/`, `riscv32/`, and
`common/mem.c`); `elya_codegen::link_for` links with them.

## Limits

- Floats are soft (no FPU is used).
- On RISC-V every Elya function takes twelve 32-bit words of arguments; one
  needing more (a handler clause for an operation of six Ints) is refused by
  name (spec `2026-11-14-elya-riscv-board`).
- On the Cortex-M3 some calls are padded to work around an LLVM 18 bug (spec
  `2026-11-13-elya-boards`, D4).
- The stack and the heap sizes are the link script's (`ELYA_STACK_BYTES`,
  `ELYA_HEAP_BYTES` as `--defsym`); `elya build` does not set them yet.
