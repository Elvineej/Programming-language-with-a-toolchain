# Bare metal (2026-12-12, draft)

The maintainer's order: after self-hosting, bare metal (Elya with no
operating system), then the long roadmap. This is what bare metal still
needs, measured against what exists.

## What exists

- Two QEMU boards, a Cortex-M3 (`mps2-an385`) and a 32-bit RISC-V (`virt`,
  `rv32imac`), each with start-up code, a linker script and a board file
  (`crates/codegen/boards/`), and a runtime built `ELYA_FREESTANDING`: no C
  library, the collector over a fixed heap the linker script gives, a clock
  that stands still, no files, arguments or input.
- `elya build --target cortex-m3|riscv32` in both compilers; the eleven
  board programs agree with the host in QEMU, in CI (`scripts/boards.sh`).
- Output and the exit status go through **semihosting**: the program asks
  the debugger (QEMU) to write and to stop. On a real chip with no debugger
  attached, a semihosting call stops the processor: today nothing runs on
  real hardware.

## B1. Output without a debugger: the UART (built)

Each board writes `io.println` and `io.eprintln` to its serial port (the
`mps2-an385`'s CMSDK UART0 at 0x40004000; `virt`'s NS16550 at 0x10000000)
when built with `--board-io uart`; semihosting stays the default for QEMU in
CI, where it also carries the exit status. With the UART, the end of `main`
(or `io.exit`) writes the status as a last line `elya: exit N` and parks the
processor (`wfi` in a loop). `scripts/boards.sh` runs each program both ways
on QEMU (`-serial stdio` for the UART).

## B2. Registers: `mmio` (built)

Builtins that read and write a device register at an address:
`mmio.read32(addr: Int) -> Int`, `mmio.write32(addr: Int, value: Int) ->
Unit`, and the 8- and 16-bit forms. They perform `IO` (a register read is
an observation; a write changes the world), so a program states it touches
hardware, and a handler of a user's own effect (`effect Gpio { set(pin,
on) }`) is where the addresses live: the same program runs against a fake
board in a test by handling `Gpio` differently. Volatile loads and stores
in both back ends; on the host, `mmio.*` fails by name ("no device
registers on a hosted program"). Not recorded in traces: a replay of a
program that touched hardware is refused by name. Built: the front ends
(both, so the self-hosted passes still agree with Rust's on every file),
the back end in Elya and the runtime (`elya_mmio_read`/`elya_mmio_write`:
volatile on a board, a failure by name on a host); Rust's back end does
not build them (it is frozen). A program for each board in
`tests/boards/mmio/`, compared with its own expectation.

## B3. Time: a real clock (exists)

Measured: both boards already have one (`time.now_ms` from the MPS2 FPGA's
100 Hz counter on the Cortex-M3, the CLINT's `mtime` on RISC-V;
`time.sleep_ms` waits on it). What is left is a board program that uses it
in CI (the clock example, as a board program, on both).

## B4. Interrupts, by polling (built)

An interrupt runs code the program did not call, possibly mid-allocation,
so it cannot run an Elya closure directly while the collector may move
objects. First form: an interrupt sets a flag the runtime keeps per line
(`irq.pending(n) -> Bool`, `irq.enable(n)`), and the program polls it from
its own loop or a handler of a `Tick` effect: every interrupt's effect is
handled at a point the program chose. Handlers run at interrupt time are a
later spec, after the collector can be paused.

Built as `irq.enable(n)`, `irq.disable(n)`, `irq.pending(n) -> Bool`
(performing `IO`; a host fails by name). The handler sets line n's flag and
masks the line (a level-triggered source would otherwise interrupt again
before the program has looked); `pending` answers and clears the flag with
interrupts held off. Cortex-M3: the 48 external vectors enter
`elya_board_irq`, which reads IPSR and masks in the NVIC. RISC-V: the trap
entry keeps the program's sp in mscratch, saves the caller-saved registers
on its own stack, and for an interrupt (mcause's top bit) runs
`elya_board_irq` (claim, flag, mask, complete) and returns with `mret`;
lines are the PLIC's sources 1 to 95. Tested in QEMU: the MPS2's CMSDK timer
0 (line 8) and the virt board's Goldfish RTC alarm (source 11), each twice;
control: a handler that sets no flag gives "no tick" / "no alarm".

## B5. Real hardware

A board profile is a directory (`boards/<name>/`: start-up, linker script,
board file, its UART's and timer's addresses). Two real chips match the two
targets: an STM32F103 ("blue pill", Cortex-M3, 64 KiB flash, 20 KiB RAM)
and an ESP32-C3 (RV32IMC, 400 KiB RAM; needs the compressed instructions
the `riscv32` target already emits). Which ones to support depends on the
hardware the maintainer has: to be asked before B5 starts. Flashing is the
vendor's tool (`st-flash`, `espflash`), documented, not wrapped.

## Order

B1 and B3's board program (both testable on QEMU in CI), B2, B4 (all
built), then B5 with the maintainer's boards. In the compiler written in Elya only: Rust's is frozen
until it is removed (its board build keeps semihosting).
