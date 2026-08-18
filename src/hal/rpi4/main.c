/*
 * main.c
 *
 * R0123 bring-up entry point. Proves the board boots to a known state
 * and PL011 UART0 works in both directions: prints a banner, then
 * echoes every character typed back to the terminal. No connection of
 * any kind to aminds_machine / the emulation core - out of scope for
 * this Release, see
 * releases/R0123_CPU_Bare_Metal_Bring_Up/R0123_CPU_Bare_Metal_Bring_Up.md.
 */
#include "uart0.h"

void kernel_main(void);

void kernel_main(void)
{
    uart0_init();

    uart0_puts("\r\n");
    uart0_puts("Aminds R0123 - Raspberry Pi 4 Bare-Metal Bring-Up\r\n");
    uart0_puts("PL011 UART0 (GPIO14/15, 115200 8N1) is alive.\r\n");
    uart0_puts("Type a character to see it echoed back:\r\n");

    for (;;) {
        char c = uart0_getc();
        uart0_putc(c);
        if (c == '\r') {
            uart0_putc('\n');
        }
    }
}
