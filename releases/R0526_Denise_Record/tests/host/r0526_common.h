/*
 * r0526_common.h - the machine-level harness of R0526's tests (ADR-0066 Amendment A1). It uses only
 * the public API of the new machine, so it compiles against either tree: the committed tree and
 * the HEAD archive of the controls (R0526_AGAINST_HEAD). The programme is R0518's T5
 * (releases/R0518_Denise_Detached/tests/host/test_denise_process.c:136-157), re-implemented here
 * because that file defines main(): a Copper list writing COLOR00/01, sprites 0 and 2 armed, one
 * bitplane, a RESET instruction on request; no ROM, a BRA.S * loop at $0F00.
 */
#ifndef R0526_COMMON_H
#define R0526_COMMON_H
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_denise.h"
#include "aminds/am_display_sink.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t r26_fnv(uint64_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) { h ^= *b++; h *= 0x100000001b3ull; } return h; }
static void r26_w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void r26_reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }

static int r26_setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&m->memory, 0);
    r26_w16(m, 0x0F00u, 0x60FEu);                          /* BRA.S * */
    r26_w16(m, 0x0F10u, 0x4E70u); r26_w16(m, 0x0F12u, 0x60FEu);   /* RESET ; BRA.S * */
    r26_w16(m, 0x2F00u, 0xFFFFu); r26_w16(m, 0x2F02u, 0xFFFEu);
    r26_reg(m, 0x080, 0u); r26_reg(m, 0x082, 0x2F00u); r26_reg(m, 0x088, 0u);
    m->cpu.pc = 0x0F00u;
    return 1;
}
static void r26_sprite(am_machine_t *m, unsigned n, uint16_t pos)
{
    uint16_t b = (uint16_t)(0x140 + 8u * n);
    r26_reg(m, (uint16_t)(b + 2u), 0u);
    r26_reg(m, b, pos); r26_reg(m, (uint16_t)(b + 6u), 0xFFFFu); r26_reg(m, (uint16_t)(b + 4u), 0xFFFFu);
}
/* the T5 programme: sets the machine running (DMA on) */
static int r26_programme(am_machine_t *m)
{
    static const uint16_t cop[] = { 0x5041u, 0xFFFEu, 0x0182u, 0x0F00u, 0x5081u, 0xFFFEu, 0x0180u, 0x00F0u,
                                    0x60C1u, 0xFFFEu, 0x0182u, 0x000Fu, 0xFFFFu, 0xFFFEu };
    unsigned i; uint32_t a;
    if (!r26_setup(m)) return 0;
    for (i = 0; i < sizeof cop / sizeof cop[0]; i++) r26_w16(m, 0x2000u + 2u * i, cop[i]);
    for (a = 0; a < 0x3000u; a += 2u) r26_w16(m, 0x10000u + a, (uint16_t)(a * 0x9E37u));
    r26_reg(m, 0x0E0, 1u); r26_reg(m, 0x0E2, 0u);
    r26_reg(m, 0x08E, 0x2C81u); r26_reg(m, 0x090, 0x2CC1u); r26_reg(m, 0x092, 0x0038u); r26_reg(m, 0x094, 0x00D0u); r26_reg(m, 0x100, 0x1200u);
    r26_reg(m, 0x080, 0u); r26_reg(m, 0x082, 0x2000u); r26_reg(m, 0x088, 0u);
    r26_sprite(m, 0u, 0x4060u); r26_sprite(m, 2u, 0x4064u);
    r26_reg(m, 0x096, 0x8380u);
    return 1;
}
/* a rows hasher usable as a sink */
typedef struct { uint64_t h; unsigned long rows; unsigned long frames; } r26_rows_t;
static void r26_on_line(void *ctx, const am_display_line_t *l)
{
    r26_rows_t *r = ctx;
    r->h = r26_fnv(r->h, &l->vpos, sizeof l->vpos); r->h = r26_fnv(r->h, &l->units, sizeof l->units);
    r->h = r26_fnv(r->h, l->colour, (size_t)l->units * 2u); r->h = r26_fnv(r->h, l->code, l->units); r->h = r26_fnv(r->h, l->sprites, l->units);
    r->rows++;
}
#endif
