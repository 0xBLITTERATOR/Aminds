/*
 * core0_probe.c - R0562 (his Q2 a; releases/R0562_Core0_HAL/specs/core0_probe.md): the core-0 probe's statics, its one linker wrap, its calibration and its printing.
 * Core 0 only. A source ONLY under AMINDS_CORE0_PROBE (src/hal/rpi4/CMakeLists.txt adds it inside that option's block; rule P3e). It carries no whole-file AM_CORES_C0P guard on purpose:
 * tests/check_component_observation.sh row (8) R15 refuses a unit that is empty in the OFF view, and a guard would make this one empty there (ADR-0085 A4 chose not to amend that frozen check).
 * Compiled without the option it fails loudly (core0_probe.h is empty then).
 */

#include "core0_probe.h"
#include "uart0.h"
#include "aminds/am_bus.h"

c0p_acc_t g_c0p[C0P_NSLOT];
uint64_t g_c0p_inner;
uint64_t g_c0p_lines;

/* the S line's order; one copy beside tests/target/r0562_map.py's SLOTS (rule P6) */
static const char *const k_c0p_names[C0P_NSLOT] = {
    "step", "pres", "draw", "sink", "drain", "bound", "field", "clean", "pace"
};

static uint64_t g_prev_cycles;

/* the one wrap (-Wl,--wrap=am_bus_present, CMakeLists.txt under AMINDS_CORE0_PROBE): the present drain, called from am_machine.c's step */
void __real_am_bus_present(am_bus_t *bus);

void __wrap_am_bus_present(am_bus_t *bus)
{
    uint64_t inner0 = g_c0p_inner;
    uint64_t t0 = c0p_begin();

    __real_am_bus_present(bus);
    c0p_end_excl(C0P_PRES, t0, inner0);
}

static void put_u(uint64_t v)
{
    char b[24];
    int i = 0;

    if (v == 0u) {
        uart0_puts("0");
        return;
    }
    while (v != 0u) {
        b[i++] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    }
    {
        char o[24];
        int k = 0;

        while (i > 0) {
            o[k++] = b[--i];
        }
        o[k] = '\0';
        uart0_puts(o);
    }
}

#define C0P_CAL_N 4096u

/* Section 6: `in` = the empty bracket's reading of itself (its stamps' difference); `full` = what N empty brackets back to back cost in all (an outer pair of stamps). */
void c0p_calibrate(void)
{
    uint64_t in_min = ~(uint64_t)0u;
    uint64_t in_sum = 0u;
    uint64_t o0;
    uint64_t o1;
    uint32_t i;

    for (i = 0u; i < C0P_CAL_N; i++) {
        uint64_t t0 = c0p_begin();
        uint64_t d = am_pmu_rpi4_c0p_now() - t0;

        in_sum += d;
        if (d < in_min) {
            in_min = d;
        }
    }
    o0 = am_pmu_rpi4_c0p_now();
    for (i = 0u; i < C0P_CAL_N; i++) {
        uint64_t t0 = c0p_begin();

        c0p_end(C0P_NSLOT - 1u, t0);      /* the slot update is part of `full`; the slot is cleared below */
    }
    o1 = am_pmu_rpi4_c0p_now();
    for (i = 0u; i < (unsigned)C0P_NSLOT; i++) {
        g_c0p[i].n = 0u;
        g_c0p[i].sum = 0u;
        g_c0p[i].max = 0u;
    }
    g_c0p_inner = 0u;
    g_c0p_lines = 0u;
    uart0_puts("[C0P] cal n=");
    put_u(C0P_CAL_N);
    uart0_puts(" in_min=");
    put_u(in_min);
    uart0_puts(" in_sum=");
    put_u(in_sum);
    uart0_puts(" full_sum=");
    put_u(o1 - o0);
    uart0_puts("\n");
    g_prev_cycles = am_pmu_rpi4_c0p_now();
}

void c0p_window_print(uint64_t t_sec)
{
    uint64_t now = am_pmu_rpi4_c0p_now();
    unsigned i;

    uart0_puts("[C0P] ");
    put_u(t_sec);
    uart0_puts(" W cyc=");
    put_u(now - g_prev_cycles);
    uart0_puts(" lines=");
    put_u(g_c0p_lines);
    uart0_puts("\n[C0P] ");
    put_u(t_sec);
    uart0_puts(" S");
    for (i = 0u; i < (unsigned)C0P_NSLOT; i++) {
        uart0_puts(" ");
        uart0_puts(k_c0p_names[i]);
        uart0_puts("=");
        put_u(g_c0p[i].n);
        uart0_puts("/");
        put_u(g_c0p[i].sum);
        uart0_puts("/");
        put_u(g_c0p[i].max);
        g_c0p[i].n = 0u;
        g_c0p[i].sum = 0u;
        g_c0p[i].max = 0u;
    }
    uart0_puts("\n");
    g_c0p_lines = 0u;
    g_c0p_inner = 0u;
    g_prev_cycles = am_pmu_rpi4_c0p_now();
}
