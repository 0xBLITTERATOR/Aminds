/* R0449 Gate 0 - isolated reproduction of graphics.library 1.3's LINE-mode blit
 * programming against the host model (scratchpad instrument, not repository code).
 *
 * graphics' Draw() (rom+056C0..05778, decoded by hand) programs a line as:
 *   BLTBMOD, BLTAMOD, BLTAFWM/ALWM=$FFFF, BLTADAT=$8000, BLTCMOD=BytesPerRow,
 *   then per plane: BLTCON0:BLTCON1 (long), BLTAPTL, BLTCPT, BLTDPT (= BLTCPT), BLTBDAT, BLTSIZE.
 *   BLTDMOD is never written; BLTADAT is loaded BEFORE the line's START (ASH) is set, once per Draw.
 * Variants isolate the two differences from node0129's recipe:
 *   dmod   : 0 = leave BLTDMOD stale (graphics), 1 = BLTDMOD = BytesPerRow (node0129)
 *   order  : 0 = ADAT before CON0 with a DIFFERENT stale ASH in force (graphics), 1 = CON0 before ADAT (node011F warning)
 *   reload : 0 = second plane's blit reuses the ADAT load (graphics), 1 = ADAT reloaded before each plane's blit
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"

#define PLANE1 0x00010000u
#define PLANE2 0x00012000u
#define BPR    40u
#define ROWS   200u

static am_machine_t g_m;
static void cw(uint8_t sel, uint16_t v) { (void)am_chipset_custom_write(&g_m.chipset, sel, v); }
static void put(uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&g_m.memory, a, v); }
static uint16_t peek(uint32_t a) { uint16_t v = 0; (void)am_memory_storage_read16(&g_m.memory, a, &v); return v; }
static int pix(uint32_t base, int x, int y) { uint16_t w = peek(base + (uint32_t)y * BPR + (uint32_t)((x >> 4) * 2)); return (w >> (15 - (x & 15))) & 1; }
static void finish(void) { unsigned g = 0; while (g_m.chipset.blt_busy && g < 200000u) { (void)am_bus_elapse(&g_m.bus, 1u, &g_m.memory); g++; } }

static void machine_up(void)
{
    static const unsigned char vec[8] = { 0, 2, 0, 0, 0, 1, 0, 0 };
    memset(&g_m, 0, sizeof g_m);
    if (am_machine_init(&g_m) != AM_OK || am_memory_load_rom(&g_m.memory, vec, 8u) != AM_OK || am_machine_reset(&g_m) != AM_OK) { fprintf(stderr, "init failed\n"); exit(1); }
    (void)am_memory_set_overlay(&g_m.memory, 0);
    put(0x2800u, 0xFFFFu); put(0x2802u, 0xFFFEu);
    cw(AM_CHIPSET_CUSTOM_COP1LCH, 0); cw(AM_CHIPSET_CUSTOM_COP1LCL, 0x2800u); (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    cw(AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu); cw(AM_CHIPSET_CUSTOM_DMACON, 0x8000u | 0x0200u | 0x0040u);
}

/* Table 6-3 / node001A octant code from the signed deltas */
static uint16_t octant_code(int dx, int dy)
{
    int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    if (adx >= ady) {   /* shallow: SUD = 1; AUL = left; SUL = up */
        return (uint16_t)(0x10u | (dx < 0 ? 0x04u : 0u) | (dy < 0 ? 0x08u : 0u));
    }                   /* steep: SUD = 0; AUL = up; SUL = left */
    return (uint16_t)((dy < 0 ? 0x04u : 0u) | (dx < 0 ? 0x08u : 0u));
}

/* one Draw() as graphics does it, into planes 1 and 2 with LF $EA / $2A (pen 1) */
static void gfx_draw(int x1, int y1, int x2, int y2, int dmod, int order, int reload, uint16_t stale_ash)
{
    int dx = x2 - x1, dy = y2 - y1, adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
    int major = adx > ady ? adx : ady, minor = adx > ady ? ady : adx;
    int16_t aptl = (int16_t)(4 * minor - 2 * major);         /* node0129's scale (node0020 prints 2Y-X; scale-invariant) */
    uint16_t con1 = (uint16_t)(octant_code(dx, dy) | 0x0001u | (aptl < 0 ? 0x0040u : 0u));
    uint16_t con0_base = (uint16_t)(((uint16_t)(x1 & 15) << 12) | 0x0B00u);
    uint32_t off = (uint32_t)y1 * BPR + (uint32_t)((x1 >> 4) * 2);
    int plane;
    if (order == 0) { cw(AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)((stale_ash << 12) | 0x0B00u | 0xCAu)); }   /* a previous blit's ASH in force */
    cw(AM_CHIPSET_CUSTOM_BLTBMOD, (uint16_t)(4 * minor));
    cw(AM_CHIPSET_CUSTOM_BLTAMOD, (uint16_t)(4 * (minor - major)));
    cw(AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu); cw(AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    if (order == 0) { cw(AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u); }
    cw(AM_CHIPSET_CUSTOM_BLTCMOD, BPR);
    if (dmod) { cw(AM_CHIPSET_CUSTOM_BLTDMOD, BPR); }
    for (plane = 0; plane < 2; plane++) {
        uint32_t base = plane ? PLANE2 : PLANE1;
        cw(AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(con0_base | (plane ? 0x2Au : 0xEAu)));
        cw(AM_CHIPSET_CUSTOM_BLTCON1, con1);
        if (order == 1 && (plane == 0 || reload)) { cw(AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u); }
        if (order == 0 && reload && plane == 1) { cw(AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u); }
        cw(AM_CHIPSET_CUSTOM_BLTAPTL, (uint16_t)aptl);
        cw(AM_CHIPSET_CUSTOM_BLTCPTH, (uint16_t)((base + off) >> 16)); cw(AM_CHIPSET_CUSTOM_BLTCPTL, (uint16_t)((base + off) & 0xFFFEu));
        cw(AM_CHIPSET_CUSTOM_BLTDPTH, (uint16_t)((base + off) >> 16)); cw(AM_CHIPSET_CUSTOM_BLTDPTL, (uint16_t)((base + off) & 0xFFFEu));
        cw(AM_CHIPSET_CUSTOM_BLTBDAT, 0xFFFFu);
        cw(AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)(((major + 1) << 6) | 2));
        finish();
    }
}

static void report(int x1, int y1, int x2, int y2)
{
    int x, y, n1 = 0, n2 = 0; int e1 = pix(PLANE1, x1, y1), e2 = pix(PLANE1, x2, y2);
    int major = (abs(x2 - x1) > abs(y2 - y1) ? abs(x2 - x1) : abs(y2 - y1)) + 1;
    printf("   line (%3d,%3d)->(%3d,%3d) plane1 set:", x1, y1, x2, y2);
    for (y = 0; y < (int)ROWS; y++) for (x = 0; x < 320; x++) if (pix(PLANE1, x, y)) { n1++; if (n1 <= 6) printf(" (%d,%d)", x, y); }
    for (y = 0; y < (int)ROWS; y++) for (x = 0; x < 320; x++) if (!pix(PLANE2, x, y)) n2++;
    printf("%s count=%d/%d endpoints=%d%d | plane2 cleared=%d endpoints=%d%d\n", n1 > 6 ? " ..." : "", n1, major, e1, e2, n2, !pix(PLANE2, x1, y1), !pix(PLANE2, x2, y2));
}

int main(void)
{
    struct { const char *tag; int dmod, order, reload; } v[] = {
        { "V0 graphics as-is: DMOD stale 0, ADAT before CON0 (stale ASH), one ADAT load for both planes", 0, 0, 0 },
        { "V1 DMOD=BPR only (ADAT order and single load as graphics)", 1, 0, 0 },
        { "V2 DMOD=BPR + CON0 before ADAT, one ADAT load for both planes", 1, 1, 0 },
        { "V3 DMOD=BPR + CON0 before ADAT + ADAT reloaded per plane (node0129/node011F recipe)", 1, 1, 1 },
        { "V4 DMOD stale 0 + CON0 before ADAT + ADAT per plane", 0, 1, 1 },
    };
    struct { int x1, y1, x2, y2; } L[] = { { 128, 51, 128, 73 }, { 195, 51, 206, 62 }, { 105, 112, 105, 51 }, { 40, 20, 90, 35 } };
    unsigned i, k;
    for (i = 0; i < sizeof v / sizeof v[0]; i++) {
        printf("== %s\n", v[i].tag);
        for (k = 0; k < sizeof L / sizeof L[0]; k++) {
            uint32_t a;
            machine_up();
            for (a = 0; a < BPR * ROWS; a += 2) put(PLANE2 + a, 0xFFFFu);   /* plane 2 all ones: LF $2A must CLEAR the line */
            gfx_draw(L[k].x1, L[k].y1, L[k].x2, L[k].y2, v[i].dmod, v[i].order, v[i].reload, (uint16_t)((L[k].x1 + 5) & 15));
            report(L[k].x1, L[k].y1, L[k].x2, L[k].y2);
        }
    }
    return 0;
}
