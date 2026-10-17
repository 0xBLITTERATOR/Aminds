/*
 * uart0.c
 *
 * PL011 UART0 driver for the Raspberry Pi 4 Model B (BCM2711),
 * 115200 8N1, polled. Register addresses and the GPIO pull-control
 * mechanism are BCM2711-specific and independently re-verified for
 * this Release rather than assumed from older Broadcom SoCs used by
 * earlier Pi models - see
 * releases/R0123_CPU_Bare_Metal_Bring_Up/specs/uart0_pl011_driver.md
 * for the full derivation and sources.
 */
#include <stddef.h>
#include "uart0.h"
#include <stdint.h>
#ifdef AM_CORES_FLIP_DIAG_HOOK
/* R0546 GATE 4 FINDING B1-HANG, DIAGNOSTIC kernels D10 and D10R only (-DAMINDS_FLIP_DIAG=D10|D10R; Francesco, 2026-10-17: "R0546: D10.";
 * releases/R0546_Flip_Core/docs/gate4_diag5_kernels.md): uart0_getc_nb's FR and DR reads with their crumbs (D10, D10R), the receive path the wait hook's kbd_input_poll takes (flip_diag_watch.h). The recorder writes only its area outside .data/.bss and
 * calls nothing. Never a product. */
#include "flip_diag_watch.h"
#endif

/*
 * R0483: the ONE seam through which this file touches hardware. A host test
 * that defines UART0_MMIO_RD/UART0_MMIO_WR before including this file gets a
 * driver that runs against a fake PL011; the shipped image defines neither and
 * gets the volatile access below. No other file may define them.
 */
#ifndef UART0_MMIO_RD
#define UART0_MMIO_RD(addr)    (*(volatile uint32_t *)(uintptr_t)(addr))
#define UART0_MMIO_WR(addr, v) (*(volatile uint32_t *)(uintptr_t)(addr) = (uint32_t)(v))
#endif
#define MMIO32(addr) UART0_MMIO_RD(addr)

/* BCM2711 low-peripheral-mode physical base, per the official
 * "BCM2711 ARM Peripherals" datasheet and the Linux kernel's own
 * `ttyAMA0 at MMIO 0xfe201000` boot log for this exact UART. */
#define GPIO_BASE 0xFE200000u
#define UART0_BASE 0xFE201000u

/* GPFSEL1 packs GPIO10-19, 3 bits per pin. GPIO14 occupies bits
 * 12-14, GPIO15 occupies bits 15-17. ALT0 = 0b100 selects PL011
 * UART0 TXD0/RXD0 on both pins. */
#define GPFSEL1 (GPIO_BASE + 0x04u)
#define GPFSEL1_GPIO14_SHIFT 12u
#define GPFSEL1_GPIO15_SHIFT 15u
#define GPFSEL_ALT0 4u

/* BCM2711 replaced the older GPPUD/GPPUDCLK0 clocked pull sequence
 * (used on BCM2835/2836/2837, i.e. Pi 1-3) with a direct 2-bit-per-pin
 * control register. GPIO_PUP_PDN_CNTRL_REG0 covers pins 0-15: GPIO14
 * occupies bits 28-29, GPIO15 occupies bits 30-31. 0b00 = no pull. */
#define GPIO_PUP_PDN_CNTRL_REG0 (GPIO_BASE + 0xE4u)
#define PUD_GPIO14_SHIFT 28u
#define PUD_GPIO15_SHIFT 30u

/* Standard ARM PrimeCell PL011 register offsets - this IP block is
 * unchanged across every Broadcom SoC used by any Raspberry Pi. */
#define UART0_DR (UART0_BASE + 0x00u)
#define UART0_FR (UART0_BASE + 0x18u)
#define UART0_IBRD (UART0_BASE + 0x24u)
#define UART0_FBRD (UART0_BASE + 0x28u)
#define UART0_LCRH (UART0_BASE + 0x2Cu)
#define UART0_CR (UART0_BASE + 0x30u)
#define UART0_IMSC (UART0_BASE + 0x38u)
#define UART0_ICR (UART0_BASE + 0x44u)

#define UART0_FR_TXFF (1u << 5)
#define UART0_FR_RXFE (1u << 4)

/*
 * R0474 - DR bits 11:8 are the PER-CHARACTER error flags, and the driver
 * already loads them on every read. BCM2711 ARM Peripherals, Table 173
 * (releases/R0474_Input_Drain_Cadence/docs/sources/):
 *
 *   "11 OE Overrun error. This bit is set to 1 if data is received and
 *    the receive FIFO is already full. This is cleared to 0 once there
 *    is an empty space in the FIFO and a new character can be written
 *    to it."
 *
 * The bit was being discarded by the `& 0xFFu` mask below - so the one
 * fact that distinguishes a lost byte from a bad cable was read 115,200
 * times a second and thrown away.
 */
#define UART0_DR_OE (1u << 11)

static uint32_t g_uart0_rx_overruns;

/*
 * R0483 - THE TRANSMIT BUFFER, and why the console stopped the machine.
 *
 * uart0_putc spun on TXFF until the PL011's transmit FIFO had room. A 378-byte
 * status line at 115200 8N1 is 32.8 ms, and for all of it NO COLOUR CLOCK
 * ADVANCED: the wait hook kept feeding the audio DMA from the ring, but the
 * ring is filled only by a RUNNING machine, and the machine was in this loop.
 * The ring holds 41 ms at target. One status line drained 79 % of it, the
 * elastic controller then took ~1.6 s at +2 % to refill it, and five seconds
 * later the next line landed. Francesco heard it on 2026-09-22 as a gap in the
 * demo's music every five seconds AT ratio=100 - and the ratio said nothing,
 * because the machine "stood still" rather than running slow. It is the same
 * stop that made lead_min5_us negative on every Kickstart run since R0454;
 * nobody had connected it to the ear.
 *
 * NOW A PRINT IS A COPY INTO THIS RING, and the bytes leave from
 * uart0_tx_drain(), which the Kickstart loop already calls ~28,000 times a
 * second through its drain hook. A print costs the caller microseconds; the
 * wire still takes 32.8 ms, but the machine runs through it.
 *
 * TWO PROPERTIES ARE KEPT ON PURPOSE. (1) ORDER: every byte goes through the
 * ring, so nothing can overtake. (2) NO SILENT LOSS: if the ring is full,
 * putc drains synchronously - the OLD behaviour, never a dropped byte - and
 * counts it in g_uart0_tx_stalls so a capture can see that the ring was too
 * small for what was printed. 4 KiB holds ten status lines.
 *
 * BOOT-TIME PRINTS ARE UNCHANGED IN EFFECT: before the loop nobody drains, so
 * they fill the ring and then stall through it exactly as before. The gain is
 * where the machine runs, which is the only place a stop can be heard.
 */
#define UART0_TX_RING_POW2 12u
#define UART0_TX_RING_CAP  (1u << UART0_TX_RING_POW2)   /* 4096 bytes */
static uint8_t  g_uart0_tx_ring[UART0_TX_RING_CAP];
static uint32_t g_uart0_tx_head;      /* next byte to write into the ring */
static uint32_t g_uart0_tx_tail;      /* next byte to send to the PL011  */
static uint32_t g_uart0_tx_stalls;    /* putc found the ring full         */
static uint32_t g_uart0_tx_max_fill;  /* the deepest the ring has been    */

void uart0_init(void)
{
    uint32_t sel;
    uint32_t pud;

    /* 1. Disable UART0 before reconfiguring anything under it. */
    UART0_MMIO_WR(UART0_CR, 0u);

    /* 2. GPIO14/GPIO15 -> ALT0. */
    sel = MMIO32(GPFSEL1);
    sel &= ~((7u << GPFSEL1_GPIO14_SHIFT) | (7u << GPFSEL1_GPIO15_SHIFT));
    sel |= (GPFSEL_ALT0 << GPFSEL1_GPIO14_SHIFT) | (GPFSEL_ALT0 << GPFSEL1_GPIO15_SHIFT);
    UART0_MMIO_WR(GPFSEL1, sel);

    /* 3. No pull-up/down on GPIO14/GPIO15 (BCM2711 direct register). */
    pud = MMIO32(GPIO_PUP_PDN_CNTRL_REG0);
    pud &= ~((3u << PUD_GPIO14_SHIFT) | (3u << PUD_GPIO15_SHIFT));
    UART0_MMIO_WR(GPIO_PUP_PDN_CNTRL_REG0, pud);

    /* 4. Clear any pending interrupt status left over from firmware. */
    UART0_MMIO_WR(UART0_ICR, 0x7FFu);

    /* 5. 115200 baud against a 48 MHz UARTCLK, pinned explicitly via
     *    config.txt's own init_uart_clock=48000000 rather than relying
     *    on the firmware's undocumented default.
     *    divisor = 48000000 / (16 * 115200) = 26.041666...
     *    IBRD = 26 (integer part).
     *    FBRD = round(0.041666... * 64) = round(2.6666...) = 3. */
    UART0_MMIO_WR(UART0_IBRD, 26u);
    UART0_MMIO_WR(UART0_FBRD, 3u);

    /* 6. 8 data bits, FIFOs enabled. Written AFTER IBRD/FBRD: the
     *    PL011 only latches a new baud-rate divisor on a write to
     *    LCRH. WLEN = 0b11 (bits 6:5), FEN = bit 4. */
    UART0_MMIO_WR(UART0_LCRH, (3u << 5) | (1u << 4));

    /* 7. Polled operation only in this Release - mask all interrupts. */
    UART0_MMIO_WR(UART0_IMSC, 0u);

    /* 8. Enable UART0, transmit and receive. */
    UART0_MMIO_WR(UART0_CR, (1u << 0) | (1u << 8) | (1u << 9));
}

static void (*g_uart0_wait_hook)(void *);
static void *g_uart0_wait_hook_ctx;

void uart0_set_wait_hook(void (*hook)(void *), void *ctx)
{
    g_uart0_wait_hook = hook;
    g_uart0_wait_hook_ctx = ctx;
}

/* Move bytes from the ring to the PL011 while its FIFO has room. Never
 * blocks. Returns the number of bytes still waiting. */
uint32_t uart0_tx_drain(void)
{
    while (g_uart0_tx_tail != g_uart0_tx_head
            && (MMIO32(UART0_FR) & UART0_FR_TXFF) == 0u) {
        UART0_MMIO_WR(UART0_DR, (uint32_t)g_uart0_tx_ring[g_uart0_tx_tail
                                                      & (UART0_TX_RING_CAP - 1u)]);
        g_uart0_tx_tail++;
    }
    return g_uart0_tx_head - g_uart0_tx_tail;
}

void uart0_putc(char c)
{
    uint32_t fill = g_uart0_tx_head - g_uart0_tx_tail;

    if (fill >= UART0_TX_RING_CAP) {
        /* The ring is full: drain SYNCHRONOUSLY until one byte fits. This is
         * the pre-R0483 behaviour and it never loses a byte; it is counted
         * so a capture can tell the ring was undersized for what was
         * printed. */
        g_uart0_tx_stalls++;
        do {
            if (g_uart0_wait_hook != NULL) {
                g_uart0_wait_hook(g_uart0_wait_hook_ctx);   /* R0453: feed the audio FIFO */
            }
            (void)uart0_tx_drain();
        } while (g_uart0_tx_head - g_uart0_tx_tail >= UART0_TX_RING_CAP);
        fill = g_uart0_tx_head - g_uart0_tx_tail;
    }
    g_uart0_tx_ring[g_uart0_tx_head & (UART0_TX_RING_CAP - 1u)] = (uint8_t)c;
    g_uart0_tx_head++;
    if (fill + 1u > g_uart0_tx_max_fill) {
        g_uart0_tx_max_fill = fill + 1u;
    }
    /* Opportunistic: if the FIFO has room now, start the wire now. Costs one
     * register read; keeps short prints as prompt as before. */
    (void)uart0_tx_drain();
}

/* Block until everything printed has LEFT THE RING (not the wire). For the
 * points where the order against something else matters - a halt, a panic. */
void uart0_tx_flush(void)
{
    while (uart0_tx_drain() != 0u) {
        if (g_uart0_wait_hook != NULL) {
            g_uart0_wait_hook(g_uart0_wait_hook_ctx);
        }
    }
}

uint32_t uart0_tx_stalls(void)   { return g_uart0_tx_stalls; }
/* R0522 (ADR-0070 D4): never blocks; what putc can take without a stall. */
uint32_t uart0_tx_room(void)     { return UART0_TX_RING_CAP - (g_uart0_tx_head - g_uart0_tx_tail); }
uint32_t uart0_tx_max_fill(void) { return g_uart0_tx_max_fill; }

char uart0_getc(void)
{
    while ((MMIO32(UART0_FR) & UART0_FR_RXFE) != 0u) {
    }
    return (char)(MMIO32(UART0_DR) & 0xFFu);
}

int uart0_rx_ready(void)
{
    return ((MMIO32(UART0_FR) & UART0_FR_RXFE) == 0u) ? 1 : 0;
}

int uart0_getc_nb(void)
{
    uint32_t dr;

#ifdef AM_CORES_FLIP_DIAG_HOOK
    if ((FDW_RD32(UART0_FR) & UART0_FR_RXFE) != 0u) {   /* R0546 B1-HANG, D10/D10R: the same read, its site before and its value after */
#else
    if ((MMIO32(UART0_FR) & UART0_FR_RXFE) != 0u) {
#endif
        return -1;
    }
    /* ONE read: the flags and the character arrive together, and reading
     * DR twice would be reading two different characters. */
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_RPC();   /* R0546 B1-HANG, D10/D10R: before the DR read (still ONE read of DR) */
#endif
    dr = MMIO32(UART0_DR);
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_PCV(dr);   /* R0546 B1-HANG, D10/D10R: the value read */
#endif
    if ((dr & UART0_DR_OE) != 0u) {
        g_uart0_rx_overruns++;
    }
    return (int)(dr & 0xFFu);
}

uint32_t uart0_rx_overruns(void)
{
    return g_uart0_rx_overruns;
}

void uart0_puts(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') {
            uart0_putc('\r');
        }
        uart0_putc(*s);
        s++;
    }
}
