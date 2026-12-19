/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
 *
 * The ESP8266's platform (spec 2026-12-19-elya-esp8266 X4): the hardware
 * watchdog off, the flash mapped for the code run from it, the program's
 * bytes out of UART0 (TX, GPIO1: the board's USB serial port) at the baud
 * rate the ROM left (74880 with the usual 26 MHz crystal, the rate of the
 * ROM's own boot lines), a clock from the processor's cycle counter, the
 * collector's region, then `main`. Input (`io.read_line`) from UART0 RX,
 * echoed. At the end a last line `elya: exit N`
 * and the processor waits. No interrupts yet: `elya_platform_irq` says
 * none (-1). */
#include <stddef.h>
#include <stdint.h>

void elya_heap_init(void *base, size_t bytes);
int main(int argc, char **argv);
void elya_platform_exit(int code) __attribute__((noreturn));
void elya_board_start(void) __attribute__((section(".iram.text"), noreturn));

extern unsigned char __bss_start[], __bss_end[], __heap_start[], __heap_end[];

#define REG(a) (*(volatile uint32_t *)(a))
#define UART0_FIFO 0x60000000u
#define UART0_STATUS 0x6000001Cu
#define WDT_CTL 0x60000900u
/* The ROM's Cache_Read_Enable(odd_even, mb_count, no_idea): (0, 0, 1) maps
 * the flash's first megabyte at 0x40200000 (esp8266.rom.ld). */
#define ROM_CACHE_READ_ENABLE 0x40004678u

/* The processor's clock while the ROM's settings stand: 52 MHz with a
 * 26 MHz crystal. A board with another sets -DELYA_ESP8266_CPU_HZ. */
#ifndef ELYA_ESP8266_CPU_HZ
#define ELYA_ESP8266_CPU_HZ 52000000u
#endif

static void elya_board_put(unsigned char c) {
    while (((REG(UART0_STATUS) >> 16) & 0xFFu) >= 126u) {
    }
    REG(UART0_FIFO) = c;
}

/* Input from UART0 RX (spec 2026-12-19-elya-read-line): one byte, waiting
 * for it; a terminal's Enter (CR) is a newline, and each byte is echoed, so
 * what is typed shows. Never the end of the input. */
#define UART0_RXFIFO_CNT(st) ((st) & 0xFFu)
int64_t elya_platform_stdin_read(char *into, int64_t n) {
    if (n <= 0) {
        return 0;
    }
    while (UART0_RXFIFO_CNT(REG(UART0_STATUS)) == 0u) {
    }
    char c = (char)(REG(UART0_FIFO) & 0xFFu);
    if (c == '\r') {
        c = '\n';
    }
    if (c == '\n') {
        elya_board_put('\r');
    }
    elya_board_put((unsigned char)c);
    into[0] = c;
    return 1;
}

static void elya_board_text(const char *s) {
    while (*s) {
        elya_board_put((unsigned char)*s++);
    }
}

void elya_platform_write(int stream, const char *p, size_t n) {
    (void)stream;
    while (n--) {
        elya_board_put((unsigned char)*p++);
    }
}

void elya_platform_exit(int code) {
    char digits[12];
    int i = 11;
    int negative = code < 0;
    unsigned u = negative ? 0u - (unsigned)code : (unsigned)code;
    digits[i] = 0;
    do {
        digits[--i] = (char)('0' + u % 10);
        u /= 10;
    } while (u && i > 1);
    if (negative) {
        digits[--i] = '-';
    }
    elya_board_text("elya: exit ");
    elya_board_text(&digits[i]);
    elya_board_text("\n");
    while (((REG(UART0_STATUS) >> 16) & 0xFFu) != 0u) {
    }
    for (;;) {
        __asm__ volatile("waiti 15");
    }
}

/* CCOUNT counts the processor's cycles and wraps in 82 s at 52 MHz: each
 * read adds what passed since the last, so a program that reads the clock
 * at least that often sees it run on. */
static uint64_t elya_board_cycles;
static uint32_t elya_board_last;

int64_t elya_platform_now_ms(void) {
    uint32_t now;
    __asm__ volatile("rsr %0, ccount" : "=a"(now));
    elya_board_cycles += (uint32_t)(now - elya_board_last);
    elya_board_last = now;
    return (int64_t)(elya_board_cycles / (ELYA_ESP8266_CPU_HZ / 1000u));
}

void elya_platform_sleep_ms(int64_t ms) {
    int64_t until = elya_platform_now_ms() + ms;
    while (elya_platform_now_ms() < until) {
    }
}

int elya_platform_irq(int op, int64_t n) {
    (void)op;
    (void)n;
    return -1;
}

/* LLVM's checked 64-bit multiply (`llvm.smul.with.overflow.i64` on a 32-bit
 * target) calls compiler-rt's `__mulodi4`, which libgcc has not. GCC's own
 * builtin is inline here. */
int64_t __mulodi4(int64_t a, int64_t b, int *overflow) {
    int64_t r;
    *overflow = __builtin_mul_overflow(a, b, &r);
    return r;
}

static void elya_board_main(void) __attribute__((noreturn, noinline));
static void elya_board_main(void) {
    uint32_t now;
    __asm__ volatile("rsr %0, ccount" : "=a"(now));
    elya_board_last = now;
    elya_heap_init(__heap_start, (size_t)(__heap_end - __heap_start));
    elya_platform_exit(main(0, 0));
}

/* In IRAM: the flash is not mapped until the ROM's call returns. The
 * watchdog off (WDT_CTL's enable bit), the flash on, `.bss` zeroed a word
 * at a time (DRAM takes bytes, but this is quicker), then the rest from
 * flash. */
void elya_board_start(void) {
    REG(WDT_CTL) &= ~1u;
    ((void (*)(uint32_t, uint32_t, uint32_t))ROM_CACHE_READ_ENABLE)(0, 0, 1);
    for (uint32_t *p = (uint32_t *)__bss_start; p < (uint32_t *)__bss_end; p++) {
        *p = 0;
    }
    elya_board_main();
}
