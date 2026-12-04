/*
 * denise_scenario.c - R0518's comparison programme (specs/denise_process.md
 * section 6, T1-T3 and T6). ONE source, built TWICE: against the new machine
 * (aminds_machine, target r0518_scenario_new) and against the Frozen
 * Reference (aminds_reference, target r0518_scenario_ref). The two libraries
 * define the same symbols, so they cannot share one executable; the test
 * runs both and compares their output. Only API the two trees share is used.
 *
 *   phase   T1: a Copper list writing COLOR01 at three positions and a 68000
 *           loop writing COLOR00, one bitplane displayed; every row printed
 *   bpl     T2: six planes by DMA and a 68000 loop writing BPL1DAT; rows
 *   clx     T3: sprites 0 and 2 overlap on one line; CLXDAT read ten colour
 *           clocks after the collision, on the same line
 *   nasty   T6: a long nasty blit with sprites 0 and 2 overlapping on every
 *           line; CLXDAT after the blit
 *
 * Output: "R vpos units fnv" per row, then the scenario's own lines.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_display_sink.h"
#include <stdio.h>
#include <string.h>

static am_machine_t g_m;
static unsigned long g_rows;

static uint64_t fnv(uint64_t h, const void *p, size_t n)
{
    const unsigned char *b = (const unsigned char *)p;
    while (n--) { h ^= *b++; h *= 0x100000001b3ull; }
    return h;
}
static void on_line(void *ctx, const am_display_line_t *l)
{
    uint64_t h = 0xcbf29ce484222325ull;
    (void)ctx;
    h = fnv(h, l->colour, (size_t)l->units * sizeof l->colour[0]);
    h = fnv(h, l->code, l->units);
    h = fnv(h, l->sprites, l->units);
    printf("R %u %u %016llx\n", (unsigned)l->vpos, (unsigned)l->units, (unsigned long long)h);
    g_rows++;
}
static const am_display_sink_t g_sink = { on_line, NULL, NULL };

static void w16(uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&g_m.memory, a, v); }
static void reg(uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&g_m.chipset, off, v); }
static uint16_t clx(void) { uint16_t v = 0xEEEEu; (void)am_chipset_custom_read_effect(&g_m.chipset, AM_CHIPSET_CUSTOM_CLXDAT, &v); return v; }
static int setup(void)
{
    memset(&g_m, 0, sizeof g_m);
    if (am_machine_init(&g_m) != AM_OK || am_machine_reset(&g_m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&g_m.memory, 0);
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2's sort; ADR-0037 A3 C-DN13/C-DN15 and the ADR-0039 annotation N2, RATIFIED 2026-12-04; Gate 3 finding G3-F2:
     * this file is not in RE-10.2's named list): was no DIWSTRT write, the reset window (DIWSTRT = DIWSTOP = 0: HSTART 0, HSTOP 256), OPEN under the
     * old interval and CLOSED under the flip-flop (HSTART 0 never matches Denise's counter 2..455), so the sprite-sprite collisions of T3, T5's RESET case
     * and T6 (C-CX1: only inside the window) never registered. HSTART = AM_DEN_PICTURE_END_P with DIWSTOP still 0 gives the old horizontal span
     * from the picture end to 256 (the gate's clear and the HSTART match on the same position, the clear first) and the old vertical 0..255. */
    reg(0x08E, (uint16_t)AM_DEN_PICTURE_END_P);
    w16(0x0F00u, 0x60FEu);                     /* BRA.S * - the idle 68000 */
    g_m.cpu.pc = 0x0F00u;
    return 1;
}
static void copper_park(void)
{
    w16(0x2F00u, 0xFFFFu); w16(0x2F02u, 0xFFFEu);
    reg(0x080, 0u); reg(0x082, 0x2F00u); reg(0x088, 0u);
}
static void display(unsigned planes)
{
    unsigned p;
    uint32_t a;
    uint16_t x = 0xACE1u;
    for (p = 0; p < planes; p++) {
        uint32_t base = 0x10000u + p * 0x3000u;
        for (a = 0; a < 0x3000u; a += 2u) { x = (uint16_t)((x >> 1) ^ (-(x & 1u) & 0xB400u)); w16(base + a, x); }
        reg((uint16_t)(0x0E0 + 4u * p), (uint16_t)(base >> 16)); reg((uint16_t)(0x0E2 + 4u * p), (uint16_t)(base & 0xFFFFu));
    }
    reg(0x08E, 0x2C81u); reg(0x090, 0x2CC1u); reg(0x092, 0x0038u); reg(0x094, 0x00D0u);
    reg(0x108, 0u); reg(0x10A, 0u);
    reg(0x100, (uint16_t)((planes << 12) | 0x0200u));
    for (p = 0; p < 32u; p++) reg((uint16_t)(0x180 + 2u * p), (uint16_t)(0x111u * (p & 15u) ^ (p << 4)));
}
static void sprite(unsigned n, uint16_t pos, int arm)
{
    uint16_t b = (uint16_t)(0x140 + 8u * n);
    reg((uint16_t)(b + 2u), 0u);                 /* CTL: disarm */
    if (!arm) return;
    reg(b, pos);
    reg((uint16_t)(b + 6u), 0xFFFFu);            /* DATB */
    reg((uint16_t)(b + 4u), 0xFFFFu);            /* DATA: arms (node0040) */
}
static int run_rows(unsigned long n)
{
    unsigned long guard = 0;
    while (g_rows < n && guard++ < 50000000ul) if (am_machine_step(&g_m) != AM_OK) return 0;
    return g_rows >= n;
}
static int elapse_to(unsigned vpos, unsigned hpos)
{
    unsigned long guard = 0;
    while (!(g_m.timing.vpos == vpos && g_m.timing.hpos == hpos) && guard++ < 1000000ul)
        if (am_bus_elapse(&g_m.bus, 1u, &g_m.memory) != AM_OK) return 0;
    return g_m.timing.vpos == vpos && g_m.timing.hpos == hpos;
}

int main(int argc, char **argv)
{
    const char *s = argc > 1 ? argv[1] : "";
    if (!setup()) return 2;
    if (strcmp(s, "phase") == 0) {
        static const uint16_t cop[] = { 0x5041u, 0xFFFEu, 0x0182u, 0x0F00u, 0x5081u, 0xFFFEu, 0x0182u, 0x00F0u,
                                        0x60C1u, 0xFFFEu, 0x0182u, 0x000Fu, 0xFFFFu, 0xFFFEu };
        unsigned i;
        for (i = 0; i < sizeof cop / sizeof cop[0]; i++) w16(0x2000u + 2u * i, cop[i]);
        display(1u);
        reg(0x080, 0u); reg(0x082, 0x2000u); reg(0x088, 0u);
        /* MOVE.W D0,$DFF180 ; ADDQ.W #1,D0 ; BRA.S loop */
        w16(0x1000u, 0x33C0u); w16(0x1002u, 0x00DFu); w16(0x1004u, 0xF180u); w16(0x1006u, 0x5240u); w16(0x1008u, 0x60F6u);
        g_m.cpu.pc = 0x1000u;
        reg(0x096, 0x8380u);                     /* SET DMAEN BPLEN COPEN */
        (void)am_bus_display_attach(&g_m.bus, &g_sink);
        if (!run_rows(700ul)) return 3;
    } else if (strcmp(s, "bpl") == 0) {
        copper_park();
        display(6u);
        /* MOVE.W D0,$DFF110 ; ROL.W #3,D0 ; BRA.S loop */
        w16(0x1000u, 0x33C0u); w16(0x1002u, 0x00DFu); w16(0x1004u, 0xF110u); w16(0x1006u, 0xE758u); w16(0x1008u, 0x60F6u);
        g_m.cpu.pc = 0x1000u; g_m.cpu.d[0] = 0x1357u;
        reg(0x096, 0x8300u);                     /* SET DMAEN BPLEN */
        (void)am_bus_display_attach(&g_m.bus, &g_sink);
        if (!run_rows(700ul)) return 3;
    } else if (strcmp(s, "clx") == 0) {
        copper_park();
        if (!elapse_to(0x60u, 2u)) return 3;
        sprite(0u, 0x6040u, 1); sprite(2u, 0x6040u, 1);
        (void)clx();
        if (!elapse_to(0x60u, 100u)) return 3;
        printf("C10 %04x\n", (unsigned)clx());
    } else if (strcmp(s, "nasty") == 0) {
        unsigned long guard = 0;
        copper_park();
        if (!elapse_to(0x30u, 2u)) return 3;
        sprite(0u, 0x3040u, 1); sprite(2u, 0x3040u, 1);
        reg(0x096, 0x8000u | 0x0400u | 0x0200u | 0x0040u);   /* SET BLTPRI DMAEN BLTEN */
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTCON0, 0x09F0u);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTCON1, 0u);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAMOD, 0u);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTDMOD, 0u);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0001u);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTAPTL, 0x0000u);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTDPTH, 0x0002u);
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTDPTL, 0x0000u);
        (void)clx();
        (void)am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((64u << 6) | 32u));
        while (g_m.chipset.blt_busy && guard++ < 100000ul) if (am_machine_step(&g_m) != AM_OK) return 4;
        printf("NASTY %04x\n", (unsigned)g_m.chipset.clxdat);
    } else {
        fprintf(stderr, "usage: %s phase|bpl|clx|nasty\n", argv[0]);
        return 2;
    }
    printf("END rows=%lu\n", g_rows);
    return 0;
}
