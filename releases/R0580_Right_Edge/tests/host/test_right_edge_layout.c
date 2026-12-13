/*
 * R0580 - T-LAYOUT (specs/right_edge.txt 7.5, RE-8.1, RE-8.4; ADR-0037 A3, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)").
 *
 * THE FOUR BYTES' PLACE. den_hdiw, den_vlast, den_vprev, den_pgate are Denise's own state. Gate 3's choice (section 10; D-2 in
 * gate3_implementation_notes.txt): in am_denise_t they follow cont_n, the last member of the private image, in BOTH layouts - the AM_CORES
 * layout's tail slack before cell D (the 128-aligned replayed_serial; RE-8.4's preferred place) and the plain layout's tail padding - so
 * NO offset and NO size moves in either layout; in the Reference they are the last members of am_chipset_t (RE-8.1), after ipl_wr_ena_old.
 *
 * THE BASE FIGURES (d186f39e, measured at Gate 3 with this file's printing mode on the base headers) are pinned below as literals, each one
 * a measurement, not a choice: the size of am_denise_t and of am_machine_t, Denise's place in the machine, the row buffers (den_line,
 * den_code, den_spr: R-ROW-ALIGN, 16-aligned), den_spr_quiet, cont_serial/cont_hpos/cont_n, the ring and, in the AM_CORES layout, the cells
 * (replayed_serial = cell D, ring_r = cell R, lock) and the shared object and the record pool (R0541's T-LAYOUT figures; the board's
 * g_machine is 5,060,736 bytes, src/hal/rpi4/main.c:259). The Reference's am_chipset_t grows by its four bytes plus padding (9,400 -> 9,408);
 * nothing pins its size (its equality is a memcmp, RE-8.3 and reference/src/machine/am_chipset.c:192).
 *
 * Built three times: plain (the machine's default layout), with AM_CORES, and with R0580_TREE_REFERENCE. Header-only: links nothing.
 * Mutant RM35 (a field inserted before den_dl) moves den_line and every later offset: caught here.
 */
#include <stddef.h>
#include <stdio.h>

static int g_failures = 0;
static int g_checks = 0;
#define CHECK(cond, ...) \
    do { \
        g_checks++; \
        if (cond) { printf("  [PASS] "); printf(__VA_ARGS__); printf("\n"); } \
        else { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); g_failures++; } \
    } while (0)

#ifdef R0580_TREE_REFERENCE
#include "aminds/am_chipset.h"
int main(void)
{
    size_t a = offsetof(am_chipset_t, den_hdiw), b = offsetof(am_chipset_t, den_vlast), c = offsetof(am_chipset_t, den_vprev), d = offsetof(am_chipset_t, den_pgate);
    size_t end = d + 1u, al = _Alignof(am_chipset_t), last_end = (end + al - 1u) / al * al;
    printf("R0580 T-LAYOUT the FROZEN REFERENCE: sizeof(am_chipset_t) %zu; ipl_wr_ena_old %zu; den_hdiw %zu den_vlast %zu den_vprev %zu den_pgate %zu\n",
           sizeof(am_chipset_t), offsetof(am_chipset_t, ipl_wr_ena_old), a, b, c, d);
    CHECK(offsetof(am_chipset_t, ipl_wr_ena_old) == 9398u, "*** T-LAYOUT the Reference's last pre-R0580 member ipl_wr_ena_old stays at 9398 (base)");
    CHECK(a == 9400u && b == a + 1u && c == a + 2u && d == a + 3u, "*** T-LAYOUT the four bytes follow it, in order (9400..9403)");
    CHECK(last_end == sizeof(am_chipset_t), "*** T-LAYOUT den_pgate is the last member: nothing follows it but padding (%zu rounded to %zu = sizeof %zu)", end, al, sizeof(am_chipset_t));
    printf("R0580 T-LAYOUT the Reference: %d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
#else
#include "aminds/am_machine.h"
#define OFF(m) offsetof(am_denise_t, m)
int main(void)
{
#ifdef AM_CORES
    const char *lay = "AM_CORES";
    const size_t den_size = 1892992u, mach_size = 5060736u, den_at = 1324928u, cont_serial = 8064u, ring = 8832u;
#else
    const char *lay = "plain";
    const size_t den_size = 15744u, mach_size = 1486112u, den_at = 1324576u, cont_serial = 15728u, ring = 8336u;   /* R0586: was mach_size 1486096u, den_at 1324560u, CC-51 (am_cpu_t 100 -> 112) */
#endif
    size_t next;
    printf("R0580 T-LAYOUT the machine, %s layout: sizeof(am_denise_t) %zu, sizeof(am_machine_t) %zu, denise at %zu; den_line %zu den_code %zu den_spr %zu "
           "den_spr_quiet %zu cont_serial %zu cont_hpos %zu cont_n %zu ring %zu; den_hdiw %zu den_vlast %zu den_vprev %zu den_pgate %zu\n",
           lay, sizeof(am_denise_t), sizeof(am_machine_t), offsetof(am_machine_t, denise), OFF(den_line), OFF(den_code), OFF(den_spr), OFF(den_spr_quiet),
           OFF(cont_serial), OFF(cont_hpos), OFF(cont_n), OFF(ring), OFF(den_hdiw), OFF(den_vlast), OFF(den_vprev), OFF(den_pgate));
    CHECK(sizeof(am_denise_t) == den_size && sizeof(am_machine_t) == mach_size && offsetof(am_machine_t, denise) == den_at,
          "*** T-LAYOUT %s: am_denise_t %zu, am_machine_t %zu, Denise at %zu - the base's (%zu, %zu, %zu)", lay, sizeof(am_denise_t), sizeof(am_machine_t),
          offsetof(am_machine_t, denise), den_size, mach_size, den_at);
    CHECK(OFF(den_line) == 544u && OFF(den_code) == 4192u && OFF(den_spr) == 6016u && OFF(den_spr_quiet) == 7844u,
          "*** T-LAYOUT %s: the row buffers and den_spr_quiet at the base's offsets (544, 4192, 6016; 7844)", lay);
    CHECK(OFF(cont_serial) == cont_serial && OFF(cont_hpos) == cont_serial + 8u && OFF(cont_n) == cont_serial + 10u && OFF(ring) == ring,
          "*** T-LAYOUT %s: cont_serial, cont_hpos, cont_n and the ring at the base's offsets (%zu, +8, +10; %zu)", lay, cont_serial, ring);
#ifdef AM_CORES
    CHECK(OFF(replayed_serial) == 8192u && OFF(ring_r) == 8320u && OFF(lock) == 8448u
          && offsetof(am_machine_t, cores) == 3217920u && offsetof(am_machine_t, den_rec) == 3218176u,
          "*** T-LAYOUT AM_CORES: cells D (8192), R (8320), the lock (8448), the shared object (3217920) and the pool (3218176) at the base's offsets");
    next = OFF(replayed_serial);
#else
    next = sizeof(am_denise_t);
#endif
    CHECK(OFF(den_hdiw) == OFF(cont_n) + 2u && OFF(den_vlast) == OFF(den_hdiw) + 1u && OFF(den_vprev) == OFF(den_hdiw) + 2u
          && OFF(den_pgate) == OFF(den_hdiw) + 3u && OFF(den_pgate) < next,
          "*** T-LAYOUT %s: the four bytes follow cont_n (%zu..%zu) inside the slack before %s (%zu)", lay, OFF(den_hdiw), OFF(den_pgate),
#ifdef AM_CORES
          "cell D",
#else
          "the end of am_denise_t",
#endif
          next);
    printf("R0580 T-LAYOUT the machine %s: %d checks, %d failed\n", lay, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
#endif
