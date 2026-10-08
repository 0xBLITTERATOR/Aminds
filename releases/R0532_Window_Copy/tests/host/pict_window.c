/* R0532 T-PICT-W (ADR-0072 A1; specification section 5): R0528's pict.c by inclusion, built -DMODE_FORMH, with the board's copy
 * range declared right after am_machine_present_start (the four AM_CHIPSET_PAL_STD_WINDOW_* constants; overridable by -DW_L0=,
 * -DW_NL=, -DW_P0=, -DW_NP= for the mutants) and EVERY log slot's colour words set to 0xA5A5 first, so that a read of the board's
 * sink outside the window shows in the picture. R0528's files are not appended to: only included. */
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_chipset.h"
#ifndef W_L0
#define W_L0 AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE
#endif
#ifndef W_NL
#define W_NL AM_CHIPSET_PAL_STD_WINDOW_LINES
#endif
#ifndef W_P0
#define W_P0 AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD
#endif
#ifndef W_NP
#define W_NP AM_CHIPSET_PAL_STD_WINDOW_PERIODS
#endif
static am_status_t r0532_start(am_machine_t *mach, am_present_log_t *log)
{
    unsigned r, p;
    am_status_t st = am_machine_present_start(mach, log);
    if (st != AM_OK) return st;
    st = am_machine_present_window(mach, W_L0, W_NL, W_P0, W_NP);
    if (st != AM_OK) return st;
    for (r = 0u; r < AM_PRES_ROWS; r++)
        for (p = 0u; p < 912u; p++) log->rows[r].colour[p] = 0xA5A5u;
    return AM_OK;
}
#define am_machine_present_start(m, l) r0532_start((m), (l))
#include "../../../R0528_Presentation/tests/host/pict.c"
