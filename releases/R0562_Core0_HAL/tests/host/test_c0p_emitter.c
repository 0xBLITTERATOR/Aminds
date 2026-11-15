/* R0562: the probe's REAL emitter (src/hal/rpi4/core0_probe.c, compiled on the host with the cycle read and the UART stubbed) prints the grammar the reader parses.
 * Stubs: am_pmu_rpi4_c0p_now (a counter that advances 7 cycles a read), uart0_puts (stdout), __real_am_bus_present (nothing). The program drives brackets as the board's loop does,
 * prints the calibration and two windows, and the shell test wraps them in a banner and status lines and feeds the result to r0562_map.py's reader. */
#include <stdint.h>
#include <stdio.h>
#include "core0_probe.h"
#include "aminds/am_bus.h"
uint64_t am_c0p_digest_stamp(void);
void am_c0p_digest_end(unsigned which, uint64_t t0);

static uint64_t g_now;
uint64_t am_pmu_rpi4_c0p_now(void) { g_now += 7u; return g_now; }
void uart0_puts(const char *s) { fputs(s, stdout); }
void __real_am_bus_present(am_bus_t *bus) { (void)bus; g_now += 100u; }
void __wrap_am_bus_present(am_bus_t *bus);

int main(void)
{
    unsigned w, i;

    c0p_calibrate();
    for (w = 0u; w < 2u; w++) {
        for (i = 0u; i < 1000u; i++) {
            uint64_t t0 = c0p_begin();
            c0p_line();
            g_now += 50u;
            c0p_end(C0P_STEP, t0);
            __wrap_am_bus_present(NULL);
            t0 = c0p_begin(); g_now += 30u; c0p_end_inner(C0P_DRAW, t0);
            t0 = am_c0p_digest_stamp(); g_now += 20u; am_c0p_digest_end(0u, t0);
            t0 = am_c0p_digest_stamp(); g_now += 5u; am_c0p_digest_end(1u, t0);
        }
        c0p_window_print(5u * (w + 1u));
    }
    return 0;
}
