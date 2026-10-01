/* line_probe: our blitter's line pixels vs a reference rasteriser built from
   the AHRM's own programme (node0128): octant code, BLTAPT = 4dy-2dx,
   AMOD = 4(dy-dx), BMOD = 4dy, SIGN from the initial accumulator; per pixel:
   plot; if !SIGN step minor and acc += AMOD else acc += BMOD; step major;
   SIGN = acc < 0. SING: one dot per row (first plotted after each row change,
   first pixel plotted). Also A->B vs B->A through our blitter. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_chipset.h"
#include "aminds/am_bus.h"
#define PLANE 0x10000u
#define STRIDE 44u
#define W 352
#define H 290
static am_machine_t g_m;
static void cw(am_machine_t *m, uint8_t s, uint16_t v) { (void)am_chipset_custom_write(&m->chipset, s, v); }
static void put(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static uint16_t get(am_machine_t *m, uint32_t a) { uint16_t v = 0; (void)am_memory_storage_read16(&m->memory, a, &v); return v; }
static void ptr(am_machine_t *m, uint8_t h, uint8_t l, uint32_t a) { cw(m, h, (uint16_t)((a >> 16) & 7u)); cw(m, l, (uint16_t)(a & 0xFFFEu)); }
static void fresh(am_machine_t *m) { uint32_t a; memset(m, 0, sizeof *m); am_machine_init(m); put(m, 0x2800u, 0xFFFFu); put(m, 0x2802u, 0xFFFEu); cw(m, AM_CHIPSET_CUSTOM_COP1LCH, 0); cw(m, AM_CHIPSET_CUSTOM_COP1LCL, 0x2800u); (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1); cw(m, AM_CHIPSET_CUSTOM_DMACON, 0x8240u); for (a = PLANE; a < PLANE + STRIDE * H; a += 2) put(m, a, 0); }
/* octant code bits 4..2 per Table 6-3, from the signed deltas */
static unsigned octant_code(int sx, int sy, int xmajor) {
    /* Figure 6-8: octant 0 = right-down-xmajor... derive from the table: codes:
       xmajor: right/down -> 6 (000)? We use the mapping WinUAE/AHRM share:
       SUD = !xmajor? No: SUD (bit4) = 1 when the MINOR axis is vertical, i.e. x-major. */
    unsigned sud = xmajor ? 0x10u : 0u;
    unsigned sul, aul;
    if (xmajor) { sul = (sy < 0) ? 0x08u : 0u; aul = (sx < 0) ? 0x04u : 0u; }
    else        { sul = (sx < 0) ? 0x08u : 0u; aul = (sy < 0) ? 0x04u : 0u; }
    return sud | sul | aul;
}
static void draw_ours(am_machine_t *m, int x1, int y1, int x2, int y2) {
    int adx = abs(x2 - x1), ady = abs(y2 - y1), xmajor = adx >= ady;
    int dx = xmajor ? adx : ady, dy = xmajor ? ady : adx;      /* dx = major, dy = minor */
    int acc = 4 * dy - 2 * dx; unsigned len = (unsigned)dx + 1u;
    uint32_t start = PLANE + (uint32_t)y1 * STRIDE + (uint32_t)((x1 >> 4) << 1);
    cw(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(((x1 & 15) << 12) | 0x0B00u | 0x4Au));   /* USEA|USEC|USED, XOR line */
    cw(m, AM_CHIPSET_CUSTOM_BLTCON1, (uint16_t)(0x0001u | 0x0002u | octant_code(x2 - x1, y2 - y1, xmajor) | (acc < 0 ? 0x0040u : 0u)));
    cw(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu); cw(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    cw(m, AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u); cw(m, AM_CHIPSET_CUSTOM_BLTBDAT, 0xFFFFu);
    cw(m, AM_CHIPSET_CUSTOM_BLTAMOD, (uint16_t)(int16_t)(4 * (dy - dx))); cw(m, AM_CHIPSET_CUSTOM_BLTBMOD, (uint16_t)(int16_t)(4 * dy));
    cw(m, AM_CHIPSET_CUSTOM_BLTCMOD, STRIDE); cw(m, AM_CHIPSET_CUSTOM_BLTDMOD, STRIDE);
    cw(m, AM_CHIPSET_CUSTOM_BLTAPTH, 0u); cw(m, AM_CHIPSET_CUSTOM_BLTAPTL, (uint16_t)(int16_t)acc);
    ptr(m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, start); ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, start);
    cw(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((len << 6) | 2u));
    (void)am_bus_elapse(&m->bus, 20000u, &m->memory);
}
static void read_plane(am_machine_t *m, unsigned char *bits) { unsigned y, x; for (y = 0; y < H; y++) for (x = 0; x < W; x++) { uint16_t w = get(m, PLANE + y * STRIDE + ((x >> 4) << 1)); bits[y * W + x] = (unsigned char)((w >> (15 - (x & 15))) & 1u); } }
/* reference: the AHRM programme executed literally, with SING */
static void draw_ref(unsigned char *bits, int x1, int y1, int x2, int y2) {
    int adx = abs(x2 - x1), ady = abs(y2 - y1), xmajor = adx >= ady;
    int dx = xmajor ? adx : ady, dy = xmajor ? ady : adx; int acc = 4 * dy - 2 * dx; int sign = acc < 0;
    int sx = (x2 > x1) ? 1 : -1, sy = (y2 > y1) ? 1 : -1; int x = x1, y = y1; int i; int dot_done = 0;
    for (i = 0; i <= dx; i++) {
        if (x >= 0 && x < W && y >= 0 && y < H && !dot_done) { bits[y * W + x] ^= 1u; dot_done = 1; }
        if (!sign) { if (xmajor) { y += sy; dot_done = 0; } else { x += sx; } acc += 4 * (dy - dx); }
        else acc += 4 * dy;
        if (xmajor) x += sx; else { y += sy; dot_done = 0; }
        sign = acc < 0;
    }
}
int main(void) {
    static unsigned char a[W * H], b[W * H], r[W * H]; int seed = 12345, t, diffs_dir = 0, diffs_ref = 0, diffs_ref_rev = 0; char first[256] = "";
    for (t = 0; t < 400; t++) {
        int x1 = (seed = seed * 1103515245 + 12345, (seed >> 16) & 0xFF) + 20, y1 = (seed = seed * 1103515245 + 12345, (seed >> 16) % 200) + 20;
        int x2 = x1 + ((seed = seed * 1103515245 + 12345, (seed >> 16) % 121) - 60), y2 = y1 + ((seed = seed * 1103515245 + 12345, (seed >> 16) % 121) - 60);
        if (x2 < 0 || x2 >= W || y2 < 0 || y2 >= H || (x1 == x2 && y1 == y2)) continue;
        fresh(&g_m); draw_ours(&g_m, x1, y1, x2, y2); read_plane(&g_m, a);
        fresh(&g_m); draw_ours(&g_m, x2, y2, x1, y1); read_plane(&g_m, b);
        memset(r, 0, sizeof r); draw_ref(r, x1, y1, x2, y2);
        { int da = memcmp(a, b, sizeof a) != 0, dr = memcmp(a, r, sizeof a) != 0; unsigned char r2[W * H]; memset(r2, 0, sizeof r2); draw_ref(r2, x2, y2, x1, y1); int dr2 = memcmp(b, r2, sizeof b) != 0;
          diffs_dir += da; diffs_ref += dr; diffs_ref_rev += dr2;
          if ((dr || dr2) && !first[0]) { int n = 0, k; for (k = 0; k < W * H; k++) n += (a[k] != r[k]); snprintf(first, sizeof first, "first ref mismatch: (%d,%d)->(%d,%d) xmajor=%d %d px differ fwd, rev %s", x1, y1, x2, y2, abs(x2-x1) >= abs(y2-y1), n, dr2 ? "also" : "ok"); } }
    }
    printf("segments where A->B and B->A pixel sets differ (ours): %d\nsegments where ours != AHRM-programme reference (fwd): %d (rev): %d\n%s\n", diffs_dir, diffs_ref, diffs_ref_rev, first);
    return 0;
}
