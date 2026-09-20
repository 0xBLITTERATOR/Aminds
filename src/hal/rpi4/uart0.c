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

#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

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

void uart0_init(void)
{
    uint32_t sel;
    uint32_t pud;

    /* 1. Disable UART0 before reconfiguring anything under it. */
    MMIO32(UART0_CR) = 0u;

    /* 2. GPIO14/GPIO15 -> ALT0. */
    sel = MMIO32(GPFSEL1);
    sel &= ~((7u << GPFSEL1_GPIO14_SHIFT) | (7u << GPFSEL1_GPIO15_SHIFT));
    sel |= (GPFSEL_ALT0 << GPFSEL1_GPIO14_SHIFT) | (GPFSEL_ALT0 << GPFSEL1_GPIO15_SHIFT);
    MMIO32(GPFSEL1) = sel;

    /* 3. No pull-up/down on GPIO14/GPIO15 (BCM2711 direct register). */
    pud = MMIO32(GPIO_PUP_PDN_CNTRL_REG0);
    pud &= ~((3u << PUD_GPIO14_SHIFT) | (3u << PUD_GPIO15_SHIFT));
    MMIO32(GPIO_PUP_PDN_CNTRL_REG0) = pud;

    /* 4. Clear any pending interrupt status left over from firmware. */
    MMIO32(UART0_ICR) = 0x7FFu;

    /* 5. 115200 baud against a 48 MHz UARTCLK, pinned explicitly via
     *    config.txt's own init_uart_clock=48000000 rather than relying
     *    on the firmware's undocumented default.
     *    divisor = 48000000 / (16 * 115200) = 26.041666...
     *    IBRD = 26 (integer part).
     *    FBRD = round(0.041666... * 64) = round(2.6666...) = 3. */
    MMIO32(UART0_IBRD) = 26u;
    MMIO32(UART0_FBRD) = 3u;

    /* 6. 8 data bits, FIFOs enabled. Written AFTER IBRD/FBRD: the
     *    PL011 only latches a new baud-rate divisor on a write to
     *    LCRH. WLEN = 0b11 (bits 6:5), FEN = bit 4. */
    MMIO32(UART0_LCRH) = (3u << 5) | (1u << 4);

    /* 7. Polled operation only in this Release - mask all interrupts. */
    MMIO32(UART0_IMSC) = 0u;

    /* 8. Enable UART0, transmit and receive. */
    MMIO32(UART0_CR) = (1u << 0) | (1u << 8) | (1u << 9);
}

static void (*g_uart0_wait_hook)(void *);
static void *g_uart0_wait_hook_ctx;

void uart0_set_wait_hook(void (*hook)(void *), void *ctx)
{
    g_uart0_wait_hook = hook;
    g_uart0_wait_hook_ctx = ctx;
}

void uart0_putc(char c)
{
    while ((MMIO32(UART0_FR) & UART0_FR_TXFF) != 0u) {
        if (g_uart0_wait_hook != NULL) {
            g_uart0_wait_hook(g_uart0_wait_hook_ctx);   /* R0453: feed the audio FIFO while spinning */
        }
    }
    MMIO32(UART0_DR) = (uint32_t)(uint8_t)c;
}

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

    if ((MMIO32(UART0_FR) & UART0_FR_RXFE) != 0u) {
        return -1;
    }
    /* ONE read: the flags and the character arrive together, and reading
     * DR twice would be reading two different characters. */
    dr = MMIO32(UART0_DR);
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
