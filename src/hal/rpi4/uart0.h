/*
 * uart0.h
 *
 * Direct, concrete driver for the Raspberry Pi 4's PL011 UART0
 * (GPIO14 TXD0 / GPIO15 RXD0), 115200 8N1, polled (no interrupts).
 *
 * Per ADR-0008, this is deliberately NOT an abstract HAL interface -
 * R0123 has no caller to abstract away from yet. Confined to
 * src/hal/rpi4/ per the same ADR; never included from src/machine/.
 */
#ifndef AMINDS_HAL_RPI4_UART0_H
#define AMINDS_HAL_RPI4_UART0_H

void uart0_init(void);
void uart0_putc(char c);
char uart0_getc(void);
/* R0422: non-blocking RX. 1 if a byte is waiting in the RX FIFO, else 0.
 * The packet decoder drains available bytes without blocking the main
 * loop; the link is unidirectional RP2040 -> Pi (packet contract §1). */
int  uart0_rx_ready(void);
int  uart0_getc_nb(void);   /* the waiting byte 0..255, or -1 if none */
void uart0_puts(const char *s);

/*
 * R0453 - a hook the driver calls while it SPINS on a full TX FIFO. The
 * polled UART blocks the core ~87 us per character at 115200 8N1 once
 * its FIFO is full, ~3 ms per line (R0447 boot 6, heard as crackles);
 * with the audio drain installed here the wait feeds the PWM FIFO, the
 * same shape as am_fb_rpi4_set_wait_hook (R0447) - C-AO-R1's companion
 * rule "every core wait feeds the FIFO". The driver knows nothing of
 * audio. INVARIANT: the hook must never print (it would recurse through
 * this wait) - tools/check_rpi4_boot_image.sh pins that the audio
 * driver makes no uart0_ call. NULL uninstalls.
 */
void uart0_set_wait_hook(void (*hook)(void *), void *ctx);

#endif
