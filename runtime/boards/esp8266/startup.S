/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
 *
 * The ESP8266's start-up (spec 2026-12-19-elya-esp8266 X4): Xtensa LX106,
 * call0 ABI. The ROM's boot loader has copied the code for RAM (IRAM) and
 * the data (DRAM) out of flash and calls here, in IRAM. The flash is not
 * mapped yet, so this and `elya_board_start` stay in IRAM: a stack of the
 * program's own at the top of DRAM, then the board's start, which maps the
 * flash and runs the program. Literals are in the text (-mtext-section-literals). */
    .section .iram.text, "ax"
    .literal_position
    .literal .Lstack_top, __stack_top
    .literal .Lstart, elya_board_start
    .align 4
    .global _start
    .type _start, @function
_start:
    l32r a1, .Lstack_top
    movi a0, 0
    l32r a2, .Lstart
    callx0 a2
.Lstopped:
    waiti 15
    j .Lstopped
    .size _start, . - _start
