# Running Elya on boards

An Elya program builds for three boards as well as for the machine it is built
on: a Cortex-M3 (QEMU's `mps2-an385`), a 32-bit RISC-V (QEMU's `virt`,
`rv32imac`) and a real ESP8266 (see the end). The program, the runtime and the board's start-up are linked with
no C library; the program writes what it writes on a host, and stops with the
same status.

## What you need

- An `elya`: a release (its `lib/boards` holds the boards' files), or one
  built from this repository with `scripts/bootstrap.sh`.

- `clang` and `ld.lld` (version 18).
- For the Cortex-M3, `arm-none-eabi-gcc`; for RISC-V,
  `riscv64-unknown-elf-gcc` (or `riscv32-unknown-elf-gcc`) with the
  `rv32imac/ilp32` multilib. Only their `libgcc` is used: 64-bit division and
  soft floats.
- To run the result, `qemu-system-arm` or `qemu-system-riscv32`.

`elya` uses `clang`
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
  `False`, `io.arg_count()` 0, `io.read_stdin()` and `io.read_line()` the
  empty string (on the ESP8266, `io.read_line()` reads the serial port), and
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

The board files are in `runtime/boards/` (`cortex-m3/`, `riscv32/`, and
`common/mem.c`), a release's `lib/boards/`.

## Limits

- Floats are soft (no FPU is used).
- On RISC-V every Elya function takes twelve 32-bit words of arguments; one
  needing more (a handler clause for an operation of six Ints) is refused by
  name (spec `2026-11-14-elya-riscv-board`).
- On the Cortex-M3 some calls are padded to work around an LLVM 18 bug (spec
  `2026-11-13-elya-boards`, D4).
- The stack and the heap sizes are the link script's (`ELYA_STACK_BYTES`,
  `ELYA_HEAP_BYTES` as `--defsym`); `elya build` does not set them yet.

## A real board: the ESP8266

`--target esp8266` builds for the ESP8266 (Xtensa LX106; spec
`2026-12-19-elya-esp8266`). There is no emulator for it: the check is the
chip.

You need, on the `PATH`:

- `llc-xtensa`: Espressif's LLVM `llc` (`espressif/llvm-project`) with the
  tail-call patch of the spec's X1. The ordinary LLVM has no Xtensa code
  generator, and Espressif's has no tail calls without the patch.
- `xtensa-lx106-elf-gcc` (Ubuntu's `gcc-xtensa-lx106`, or the ESP8266
  toolchain of the Arduino core or PlatformIO): it compiles the runtime and
  links, with its `libgcc`.
- `esptool` (`pip install esptool`), for the flash files and for flashing.

```sh
elya build prog.elya --target esp8266        # prog.elf, prog.elf-0x00000.bin, prog.elf-0x10000.bin
esptool --chip esp8266 --port COM3 write-flash 0x00000 prog.elf-0x00000.bin 0x10000 prog.elf-0x10000.bin
```

Then open the serial port at **74880 baud** (the rate the ROM leaves with
the usual 26 MHz crystal, the rate of its own boot lines) and press the
board's reset button: the program's output follows the ROM's lines, then
`elya: exit 0`.

| | ESP8266 |
|---|---|
| Code | the start-up in IRAM (`0x40100000`), the rest from flash at `0x40210000` |
| RAM | DRAM, the 80 KiB at `0x3FFE8000` |
| In RAM, in order | constants, data, zeroed data, heap, stack |
| Stack | 12 KiB (`--link -Wl,--defsym,ELYA_STACK_BYTES=n`) |
| Heap | what the rest leaves (about 40 KiB) |

Input: `io.read_line()` reads a line typed in the serial monitor (Enter
ends it; what is typed is echoed).

Limits: as on RISC-V, twelve 32-bit words of arguments per function; no
interrupts yet; no stack guard (a recursion deeper than the stack resets
the chip); no Float128.
