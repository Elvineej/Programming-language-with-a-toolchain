# Elya on the ESP8266 (design)

Date: 2026-12-19. Status: done, run on the chip (X5). The maintainer has an ESP8266 on
their PC and asked for it as the first real board.

## Why it is not like the other boards

The ESP8266 is an Xtensa LX106 (call0 ABI, no FPU, 32-bit). Two things the
Cortex-M3 and RISC-V boards never needed:

- **A code generator.** Ubuntu's LLVM 18 has the Xtensa assembler but no
  code generation ("target does not support generation of this file
  type"). Espressif's LLVM fork (`espressif/llvm-project`, tag
  `esp-19.1.2_20250312`) has it, and knows the `esp8266` CPU.
- **Tail calls.** Elya's back end needs `musttail`: every loop is a tail
  call. Espressif's Xtensa back end has none (`LowerCall`: "TODO: Support
  tail call optimization"; a `musttail` call fails).

## X1. Tail calls in Xtensa LLVM (a patch to Espressif's LLVM)

On the call0 ABI only, for `fastcc`:

- **Arguments:** a `fastcc` function's 32-bit words go in a2-a13 (twelve),
  then as the C convention. a14 is left for a tail call's target and a15
  for the frame pointer.
- **Callee-saved:** a `fastcc` function keeps only a0 (the return address)
  for its caller; every other register is the caller's to keep. A C caller
  of a `fastcc` function sees a12-a15 clobbered and saves them itself.
- **The tail call:** from a `fastcc` function to a `fastcc` one, every
  argument in a register, nothing by value, no struct returned in memory,
  no variable-sized frame. The callee's address goes to a14 (from the
  constant pool: every call here is long), the arguments to their
  registers, then `TAIL_JX a14`. That is a return to the epilogue code
  (`isReturn`), so the epilogue (a0 restored, the stack pointer moved
  back) goes before it, and the callee returns to this function's caller.
  A `musttail` call that does not qualify is an error that names the rule.

Files: `XtensaCallingConv.td` (CSR_Xtensa_Fast), `XtensaRegisterInfo.cpp`
(save list and call mask by convention), `XtensaISelLowering.{h,cpp}`
(CC_Xtensa_Fast, the eligibility check, `lowerTailCall`, XtensaISD::TAIL),
`XtensaOperators.td` and `XtensaInstrInfo.td` (the node, `TAIL_JX`).

## X2. The IR for the board

The ESP8266 takes the same rewrite as 32-bit RISC-V (`board.elya`,
`worded`): every `tailcc` function becomes `fastcc` with twelve `i32` words
in and an `i64` out; a function or call needing more than twelve words is
refused by name ("... on esp8266").

## X3. The build (`elya build prog.elya --target esp8266`)

1. The IR to `llc-xtensa -mtriple=xtensa -mcpu=esp8266 -O2 -filetype=obj`
   (`llc-xtensa`: Espressif's `llc` with X1, on the PATH).
2. The runtime, `mem.c`, the board's `board.c` and `startup.S` to
   `xtensa-lx106-elf-gcc -mlongcalls -mtext-section-literals -Os`,
   freestanding.
3. The link with the board's `link.ld` and `libgcc`.
4. With `esptool` on the PATH, the flash files (`elf2image --version 1`):
   `prog-0x00000.bin` (what the ROM loads into RAM) and
   `prog-0x10000.bin` (the code run from flash). Without it, the ELF and a
   line saying how to make them.

## X4. The board

- **Memory:** IRAM (32 KiB at 0x40100000) holds only the start-up, which
  runs before the flash is mapped. The program and the runtime run from
  flash at 0x40210000 (flash offset 0x10000). DRAM (the 80 KiB at
  0x3FFE8000 below the ROM's 16 KiB) holds the constants (a byte read from
  flash faults), the data, the zeroed data, the collector's region, and the
  stack at the top (12 KiB by default).
- **Start:** `_start` sets the stack and calls `elya_board_start` (IRAM):
  the hardware watchdog off, the ROM's `Cache_Read_Enable(0, 0, 1)` (flash
  on at 0x40200000), `.bss` zeroed, then the collector's region and `main`.
- **Output:** UART0 TX (GPIO1, the USB serial port) at the rate the ROM
  left: 74880 baud with the usual 26 MHz crystal, the rate of the ROM's
  boot lines. The last line is `elya: exit N`, then the processor waits.
- **Clock:** the cycle counter (CCOUNT) at 52 MHz (`-DELYA_ESP8266_CPU_HZ`
  for another clock).
- **Not yet:** interrupts (`elya_platform_irq` answers -1), a stack guard,
  Float128 (no `__int128`).

## X5. Checks

- Here (no ESP8266, no emulator for the LX106): X1 on IR samples
  (`musttail` loops become `jx a14`, the epilogue before it, nothing left
  on the stack per iteration); the board programs that pass on riscv32
  build for esp8266 (ELF and flash files), and their size fits.
- On the maintainer's ESP8266: flash `hello` and a loop of a million tail
  calls and read the serial port at 74880 baud; the output and
  `elya: exit 0` are the check.

Result (2026-12-19, the maintainer's ESP8266EX, 26 MHz crystal, COM5,
esptool 5.3.1): the board test printed `hello from C` and `elya: exit 0`;
the demo (`hello`, a million tail calls, 200 lists of 500 built and summed
through the collector, a float printed) printed exactly what it prints on
the PC, then `elya: exit 0`.

All the board programs on the chip (2026-12-19, `test-all.ps1` on the
maintainer's PC): 22 of 23 print exactly what they print on the PC. The
23rd, `sort` (a merge sort of a 2,000-element list), stops with `elya: out
of memory` and status 1: it needs more than the ESP8266's 58 KiB of heap.
The same program on QEMU's RISC-V board with a 56 KiB or 96 KiB heap stops
the same way and passes with 128 KiB, so this is the chip's memory, and the
runtime saying so cleanly is the right behaviour.
