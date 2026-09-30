/* R0505 - the Copper's SKIP compares at the third free even slot after its
 * second word (WinUAE 975a167c custom.cpp: COP_skip_in2, COP_skip1, COP_skip).
 * A SKIP whose IR2 is fetched at hpos 4 compares the beam at hpos 10:
 *   T1  target h=$08 -> skipped   (the demo's programme; the old instant, hpos 4, did not skip)
 *   T2  target h=$0A -> skipped   (10 >= 10)
 *   T3  target h=$0C -> not skipped (10 < 12) - pins the instant to one slot
 *   T4  IR1 of the instruction after the SKIP is fetched four even slots after IR2
 * Harness restated from tests/machine/test_copper.c; a release's tests live in
 * its own directory. Bus-only (am_bus_elapse), no CPU, no ROM. */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_timing.h"
#include <stdio.h>
#include <string.h>
static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)
#define LIST 0x2000u
#define LINE_CCK 227u
static am_machine_t g_m;
static void cw(am_machine_t *m, uint8_t s, uint16_t v) { (void)am_chipset_custom_write(&m->chipset, s, v); }
static void put(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static int elapse(am_machine_t *m, uint32_t n) { return am_bus_elapse(&m->bus, n, &m->memory) == AM_OK; }
static uint16_t wait1(unsigned vp, unsigned hp) { return (uint16_t)(((vp & 0xFFu) << 8) | (hp & 0xFEu) | 1u); }
static uint16_t wait2(void) { return 0xFFFEu; }            /* BFD=1, full mask */
static uint16_t skip2(void) { return 0xFFFFu; }
/* list: WAIT v=10 h=0 ; SKIP v=10 h=<h> ; MOVE COLOR01 <- $0F00 ; MOVE COLOR02 <- $00F0 ; WAIT end */
static int run(am_machine_t *m, unsigned h)
{
    uint32_t a = LIST;
    memset(m, 0, sizeof(*m));
    if (am_machine_init(m) != AM_OK) return 0;
    put(m, a, wait1(10u, 0u));   put(m, a + 2u, wait2());  a += 4u;
    put(m, a, wait1(10u, h));    put(m, a + 2u, skip2());  a += 4u;
    put(m, a, 0x0182u);          put(m, a + 2u, 0x0F00u);  a += 4u;   /* COLOR01 */
    put(m, a, 0x0184u);          put(m, a + 2u, 0x00F0u);  a += 4u;   /* COLOR02 */
    put(m, a, 0xFFFFu);          put(m, a + 2u, 0xFFFEu);
    cw(m, AM_CHIPSET_CUSTOM_COP1LCH, 0u); cw(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)LIST);
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    cw(m, AM_CHIPSET_CUSTOM_DMACON, 0x8280u);                         /* SET | DMAEN | COPEN */
    return elapse(m, 12u * LINE_CCK);                                  /* through line 11 */
}
int main(void)
{
    am_machine_t *m = &g_m;
    printf("R0505 - the Copper SKIP's comparison instant\n");
    if (!run(m, 0x08u)) return 2;
    CHECK(m->chipset.den_color[2] == 0x00F0u, "T1 list ran to its second MOVE");
    CHECK(m->chipset.den_color[1] == 0x0000u, "T1 SKIP h=$08 with IR2 at hpos 4 skips the MOVE (compare at hpos 10)");
    if (!run(m, 0x0Au)) return 2;
    CHECK(m->chipset.den_color[1] == 0x0000u, "T2 SKIP h=$0A skips (10 >= 10)");
    if (!run(m, 0x0Cu)) return 2;
    CHECK(m->chipset.den_color[1] == 0x0F00u, "T3 SKIP h=$0C does not skip (10 < 12) - the instant is one slot, not a window");
    /* T4: trace the fetch of the instruction after the SKIP */
    {
        uint32_t a = LIST; unsigned h_ir1 = 0xFFFFu; uint32_t pc_prev;
        memset(m, 0, sizeof(*m)); if (am_machine_init(m) != AM_OK) return 2;
        put(m, a, wait1(10u, 0u)); put(m, a + 2u, wait2()); a += 4u;
        put(m, a, wait1(10u, 0x0Cu)); put(m, a + 2u, skip2()); a += 4u;      /* not skipped */
        put(m, a, 0x0182u); put(m, a + 2u, 0x0F00u); a += 4u;
        put(m, a, 0xFFFFu); put(m, a + 2u, 0xFFFEu);
        cw(m, AM_CHIPSET_CUSTOM_COP1LCH, 0u); cw(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)LIST);
        (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
        cw(m, AM_CHIPSET_CUSTOM_DMACON, 0x8280u);
        if (!elapse(m, 10u * LINE_CCK)) return 2;
        pc_prev = m->chipset.cop_pc;
        while (m->timing.vpos == 10u) {
            if (!elapse(m, 1u)) return 2;
            if (m->chipset.cop_pc == LIST + 10u && pc_prev == LIST + 8u) { h_ir1 = m->timing.hpos; break; }
            pc_prev = m->chipset.cop_pc;
        }
        printf("  (IR1 of the MOVE after the SKIP fetched at hpos %u; SKIP's IR2 at hpos 4)\n", h_ir1);
        CHECK(h_ir1 == 12u, "T4 the next IR1 is fetched at hpos 12: IR2(4), idle(6), idle(8), compare(10), IR1(12)");
    }
    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
