/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
 *
 * The ESP8266's memory (spec 2026-12-19-elya-esp8266 X4):
 * - IRAM, 32 KiB at 0x40100000: the start-up, which runs before the flash
 *   is mapped;
 * - flash, mapped at 0x40200000 once the board's start has called the
 *   ROM's Cache_Read_Enable: the program and the runtime from 0x40210000
 *   (flash offset 0x10000, esptool's second file), code and its literals
 *   only, since flash and IRAM can be read only a 32-bit word at a time;
 * - DRAM, the 80 KiB at 0x3FFE8000 below the ROM's own: constants, data,
 *   zeroed data, the collector's region, then the stack at the top (12 KiB,
 *   or `--link -Wl,--defsym,ELYA_STACK_BYTES=n`).
 * Strings and other constants go to DRAM: a byte read from flash faults.
 * Tables read only a word at a time (`.irom.rodata`: the collector's
 * descriptors, the float tables) go to the flash. */
ENTRY(_start)
/* The ROM's integer and soft-float helpers (esp8266.rom.ld): the lx106
 * libgcc leaves them out, since every chip has them in its ROM. */
PROVIDE(__adddf3 = 0x4000c538);
PROVIDE(__addsf3 = 0x4000c180);
PROVIDE(__divdf3 = 0x4000cb94);
PROVIDE(__divdi3 = 0x4000ce60);
PROVIDE(__divsi3 = 0x4000dc88);
PROVIDE(__extendsfdf2 = 0x4000cdfc);
PROVIDE(__fixdfsi = 0x4000ccb8);
PROVIDE(__fixunsdfsi = 0x4000cd00);
PROVIDE(__fixunssfsi = 0x4000c4c4);
PROVIDE(__floatsidf = 0x4000e2f0);
PROVIDE(__floatsisf = 0x4000e2ac);
PROVIDE(__floatunsidf = 0x4000e2e8);
PROVIDE(__floatunsisf = 0x4000e2a4);
PROVIDE(__muldf3 = 0x4000c8f0);
PROVIDE(__muldi3 = 0x40000650);
PROVIDE(__mulsf3 = 0x4000c3dc);
PROVIDE(__subdf3 = 0x4000c688);
PROVIDE(__subsf3 = 0x4000c268);
PROVIDE(__truncdfsf2 = 0x4000cd5c);
PROVIDE(__udivdi3 = 0x4000d310);
PROVIDE(__udivsi3 = 0x4000e21c);
PROVIDE(__umoddi3 = 0x4000d770);
PROVIDE(__umodsi3 = 0x4000e268);
PROVIDE(__umulsidi3 = 0x4000dcf0);
MEMORY {
    iram (rx) : ORIGIN = 0x40100000, LENGTH = 0x8000
    irom (rx) : ORIGIN = 0x40210000, LENGTH = 0xE0000
    dram (rw) : ORIGIN = 0x3FFE8000, LENGTH = 0x14000
}
__stack_bytes = DEFINED(ELYA_STACK_BYTES) ? ELYA_STACK_BYTES : 12K;
SECTIONS {
    .iram.text : ALIGN(4) {
        *(.iram.literal .iram.text .iram.text.*)
    } > iram
    .irom0.text : ALIGN(4) {
        *(.literal .literal.* .text .text.*)
        . = ALIGN(8);
        *(.irom.rodata)
    } > irom
    .rodata : ALIGN(16) {
        *(.rodata .rodata.* .sdata2 .sdata2.*)
    } > dram
    .data : ALIGN(16) {
        *(.data .data.* .sdata .sdata.*)
        . = ALIGN(16);
    } > dram
    .bss (NOLOAD) : ALIGN(16) {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(16);
        __bss_end = .;
    } > dram
    __heap_start = .;
    __stack_top = ORIGIN(dram) + LENGTH(dram);
    __stack_bottom = __stack_top - __stack_bytes;
    __heap_end = __stack_bottom;
    /DISCARD/ : { *(.eh_frame .eh_frame.* .comment .note.*) }
    ASSERT(__stack_bytes % 16 == 0 && __stack_bytes >= 4K, "ELYA_STACK_BYTES: a multiple of 16, at least 4 KiB")
    ASSERT(__heap_start + 16K <= __heap_end, "the data leave the collector less than 16 KiB of DRAM")
}
