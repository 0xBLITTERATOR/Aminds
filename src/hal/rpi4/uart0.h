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
void uart0_puts(const char *s);

#endif
