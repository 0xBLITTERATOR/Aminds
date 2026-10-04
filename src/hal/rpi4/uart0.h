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

#include <stdint.h>

void uart0_init(void);
void uart0_putc(char c);

/*
 * R0483 - the transmit ring. A print is a copy; the wire is fed by
 * uart0_tx_drain(), which never blocks and which the running loop calls from
 * its drain hook. uart0_tx_flush() blocks until the ring is empty (the FIFO
 * may still hold up to 32 bytes). The two counters are for the status line:
 * `stalls` > 0 means a print found the ring full and fell back to the old
 * synchronous behaviour - never a lost byte, but a stopped machine.
 */
uint32_t uart0_tx_drain(void);
void     uart0_tx_flush(void);
uint32_t uart0_tx_stalls(void);
uint32_t uart0_tx_max_fill(void);
/* R0522 (ADR-0070 D4): the bytes the transmit ring can take now, so the hash
 * image's buffer moves a line into it only when the whole line fits. */
uint32_t uart0_tx_room(void);
char uart0_getc(void);
/* R0422: non-blocking RX. 1 if a byte is waiting in the RX FIFO, else 0.
 * The packet decoder drains available bytes without blocking the main
 * loop; the link is unidirectional RP2040 -> Pi (packet contract §1). */
int  uart0_rx_ready(void);
int  uart0_getc_nb(void);   /* the waiting byte 0..255, or -1 if none */

/*
 * R0474 - how many RECEIVE OVERRUNS the UART has reported.
 *
 * WHY IT EXISTS. Until this release a dropped byte was invisible: the
 * driver read DR and masked the error flags away, so the only trace was
 * downstream, as a packet the decoder could not validate - and a bad
 * frame cannot tell an overrun from a bad cable. Francesco's sitting of
 * 2026-09-20 lost 229 bytes that way while the mouse moved.
 *
 * WHAT IT COUNTS, exactly. BCM2711 ARM Peripherals, Table 173: "11 OE
 * Overrun error. This bit is set to 1 if data is received and the
 * receive FIFO is already full." So this counts overrun EVENTS, not
 * bytes lost: a burst that overflows repeatedly may lose more than it
 * counts. It is a floor, and R-DR2 says so.
 */
uint32_t uart0_rx_overruns(void);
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
