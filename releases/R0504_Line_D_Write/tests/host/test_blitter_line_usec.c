/* R0504 - LINE-mode D write follows USEC (ratified 2026-09-29, see the
 * release document). T1 USEA+USEC+USED draws; T2 USEA+USEC draws the same;
 * T3 USEA+USED draws nothing; T4 SING still one pixel per row without USED;
 * T5 AREA mode still gated by USED; T6 BZERO unaffected. Harness: R0496's,
 * restated (a release's tests live in its own directory). */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stdio.h>
#include <string.h>
static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)
#define USEA 0x0800u
#define USEC 0x0200u
#define USED 0x0100u
#define LINEM 0x0001u
#define SING 0x0002u
#define SIGN 0x0040u
#define PARK 0x2800u
#define PLANE 0x10000u
#define MOD 4u
static am_machine_t g_m;
static void cw(am_machine_t *m, uint8_t s, uint16_t v) { (void)am_chipset_custom_write(&m->chipset, s, v); }
static void put(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static uint16_t get(am_machine_t *m, uint32_t a) { uint16_t v = 0; (void)am_memory_storage_read16(&m->memory, a, &v); return v; }
static void ptr(am_machine_t *m, uint8_t h, uint8_t l, uint32_t a) { cw(m, h, (uint16_t)((a >> 16) & 7u)); cw(m, l, (uint16_t)(a & 0xFFFEu)); }
static int fresh(am_machine_t *m)
{
    uint32_t a;
    memset(m, 0, sizeof(*m));
    if (am_machine_init(m) != AM_OK) return 0;
    put(m, PARK, 0xFFFFu); put(m, PARK + 2u, 0xFFFEu);
    cw(m, AM_CHIPSET_CUSTOM_COP1LCH, 0u); cw(m, AM_CHIPSET_CUSTOM_COP1LCL, PARK);
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    cw(m, AM_CHIPSET_CUSTOM_DMACON, 0x8240u);
    for (a = PLANE; a < PLANE + 64u; a += 2u) put(m, a, 0u);
    return 1;
}
/* node0129's programme, octant major-down/minor-right: `len` rows, `dx` to the right */
static void line(am_machine_t *m, uint16_t en, uint16_t c1x, unsigned x1, int dx, unsigned len)
{
    int dy = (int)len - 1, acc = 4 * dx - 2 * dy;
    uint32_t start = PLANE + ((x1 >> 4) << 1);
    cw(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(((x1 & 15u) << 12) | en | 0x4Au));
    cw(m, AM_CHIPSET_CUSTOM_BLTCON1, (uint16_t)(LINEM | c1x | (acc < 0 ? SIGN : 0u)));
    cw(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu); cw(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    cw(m, AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u); cw(m, AM_CHIPSET_CUSTOM_BLTBDAT, 0xFFFFu);
    cw(m, AM_CHIPSET_CUSTOM_BLTAMOD, (uint16_t)(int16_t)(4 * (dx - dy)));
    cw(m, AM_CHIPSET_CUSTOM_BLTBMOD, (uint16_t)(int16_t)(4 * dx));
    cw(m, AM_CHIPSET_CUSTOM_BLTCMOD, MOD); cw(m, AM_CHIPSET_CUSTOM_BLTDMOD, MOD);
    cw(m, AM_CHIPSET_CUSTOM_BLTAPTH, 0u); cw(m, AM_CHIPSET_CUSTOM_BLTAPTL, (uint16_t)(int16_t)acc);
    ptr(m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, start);
    ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, start);
    cw(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((len << 6) | 2u));
    (void)am_bus_elapse(&m->bus, 4000u, &m->memory);
}
static unsigned rows_eq(am_machine_t *m, uint16_t w, unsigned rows) { unsigned r, n = 0; for (r = 0; r < rows; r++) if (get(m, PLANE + r * MOD) == w) n++; return n; }
static unsigned bits(am_machine_t *m, unsigned rows) { unsigned r, n = 0; for (r = 0; r < rows; r++) { uint16_t w = (uint16_t)(get(m, PLANE + r * MOD) | get(m, PLANE + r * MOD + 2u)); while (w) { n += w & 1u; w >>= 1; } } return n; }
static unsigned rows_lit(am_machine_t *m, unsigned rows) { unsigned r, n = 0; for (r = 0; r < rows; r++) if (get(m, PLANE + r * MOD) | get(m, PLANE + r * MOD + 2u)) n++; return n; }
int main(void)
{
    am_machine_t *m = &g_m;
    printf("R0504 - the LINE-mode D write follows USEC\n");
    if (!fresh(m)) return 2;
    line(m, USEA | USEC | USED, 0u, 5u, 0, 8u);
    CHECK(m->chipset.blt_busy == 0u && rows_eq(m, 0x0400u, 8u) == 8u, "T1 USEA+USEC+USED: 8 rows carry the pixel at x=5");
    if (!fresh(m)) return 2;
    line(m, USEA | USEC, 0u, 5u, 0, 8u);
    CHECK(m->chipset.blt_busy == 0u && rows_eq(m, 0x0400u, 8u) == 8u, "T2 USEA+USEC without USED: the same 8 pixels (the demo's $xA4A)");
    CHECK(m->chipset.blt_zero == 0u, "T6 BZERO is 0 after T2");
    if (!fresh(m)) return 2;
    line(m, USEA | USED, 0u, 5u, 0, 8u);
    CHECK(m->chipset.blt_busy == 0u && rows_lit(m, 8u) == 0u, "T3 USEA+USED without USEC: nothing drawn (C-BL23)");
    if (!fresh(m)) return 2;
    line(m, USEA | USEC, SING, 2u, 5, 8u);
    CHECK(m->chipset.blt_busy == 0u && rows_lit(m, 8u) == 8u && bits(m, 8u) == 8u, "T4 SING without USED: exactly one pixel per scan line");
    if (!fresh(m)) return 2;
    put(m, PLANE + 0x20u, 0xA5A5u);
    cw(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USEC | 0xF0u)); cw(m, AM_CHIPSET_CUSTOM_BLTCON1, 0u);
    cw(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu); cw(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    cw(m, AM_CHIPSET_CUSTOM_BLTAMOD, 0u); cw(m, AM_CHIPSET_CUSTOM_BLTCMOD, 0u); cw(m, AM_CHIPSET_CUSTOM_BLTDMOD, 0u);
    ptr(m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, PLANE + 0x20u);
    ptr(m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, PLANE);
    ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, PLANE);
    cw(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 1u));
    (void)am_bus_elapse(&m->bus, 400u, &m->memory);
    CHECK(m->chipset.blt_busy == 0u && get(m, PLANE) == 0u, "T5 AREA mode without USED: destination untouched");
    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
