/* R0528: the synthetic ROMs of T-FULL / T-SINKRESET / T-NOLOG - a copy, with its origin cited, of the assembler and the two
 * recipes R0522's frozen test uses (releases/R0522_Board_Hash/tests/host/test_board_method.c:464-501, the helpers; :745-757,
 * run B: "a synthetic ROM - a multi-line nasty blit, then a step across two field wraps"). Not an include of that test's main:
 * the recipe is reproduced so that this release's tests do not depend on another release's test file (CLAUDE.md, tests live in
 * the release's own directory). The ROM is 256 KB at $FC0000; the reset vectors are the ROM's own. */
#ifndef R0528_SYNTH_ROM_H
#define R0528_SYNTH_ROM_H
#include <stdint.h>
#include <string.h>
typedef struct { unsigned char *r; unsigned at; } asm_t;
static void w16(asm_t *a, uint16_t v) { a->r[a->at] = (unsigned char)(v >> 8); a->r[a->at + 1] = (unsigned char)v; a->at += 2; }
static void w32(asm_t *a, uint32_t v) { w16(a, (uint16_t)(v >> 16)); w16(a, (uint16_t)v); }
#define ROM_BASE 0xFC0000u
static void rom_init(asm_t *a, unsigned char *r)
{
    memset(r, 0, 262144); a->r = r; a->at = 0;
    w32(a, 0x00040000u); w32(a, ROM_BASE + 0x10u);   /* SSP, PC */
    a->at = 0x10;
    w16(a, 0x4FF9); w32(a, 0x00040000u);                       /* lea $40000,a7 */
    w16(a, 0x13FC); w16(a, 0x0003); w32(a, 0x00BFE201u);       /* move.b #3,$BFE201: CIA-A DDRA */
    w16(a, 0x13FC); w16(a, 0x0002); w32(a, 0x00BFE001u);       /* move.b #2,$BFE001: OVL off */
    w16(a, 0x4DF9); w32(a, 0x00DFF000u);                       /* lea $DFF000,a6 */
    w16(a, 0x3D7C); w16(a, 0x7FFF); w16(a, 0x009A);            /* INTENA off */
    w16(a, 0x3D7C); w16(a, 0x7FFF); w16(a, 0x009C);            /* INTREQ clear */
    w16(a, 0x3D7C); w16(a, 0x7FFF); w16(a, 0x0096);            /* DMACON off */
}
static void rom_delay(asm_t *a, uint32_t n)
{
    w16(a, 0x203C); w32(a, n);                                 /* move.l #n,d0 */
    w16(a, 0x5380); w16(a, 0x66FC);                            /* L: subq.l #1,d0 ; bne.s L */
}
static void rom_nasty_blit(asm_t *a, uint16_t bltsize)
{
    w16(a, 0x3D7C); w16(a, 0x8640); w16(a, 0x0096);            /* DMACON: SET BLTPRI DMAEN BLTEN */
    w16(a, 0x3D7C); w16(a, 0x09F0); w16(a, 0x0040);            /* BLTCON0: A -> D */
    w16(a, 0x3D7C); w16(a, 0x0000); w16(a, 0x0042);            /* BLTCON1 */
    w16(a, 0x3D7C); w16(a, 0xFFFF); w16(a, 0x0044);            /* BLTAFWM */
    w16(a, 0x3D7C); w16(a, 0xFFFF); w16(a, 0x0046);            /* BLTALWM */
    w16(a, 0x3D7C); w16(a, 0x0000); w16(a, 0x0064);            /* BLTAMOD */
    w16(a, 0x3D7C); w16(a, 0x0000); w16(a, 0x0066);            /* BLTDMOD */
    w16(a, 0x2D7C); w32(a, 0x00010000u); w16(a, 0x0050);       /* BLTAPT */
    w16(a, 0x2D7C); w32(a, 0x00020000u); w16(a, 0x0054);       /* BLTDPT */
    w16(a, 0x3D7C); w16(a, bltsize); w16(a, 0x0058);           /* BLTSIZE: the blit starts */
    w16(a, 0x33C0); w32(a, 0x00030000u);                       /* move.w d0,$30000: the 68000 waits for the bus */
}
static void rom_park(asm_t *a) { w16(a, 0x60FE); }             /* bra.s * */
/* run B's recipe: a delay, a multi-line blit, a delay, the 1024 x 64-word blit that holds one step across two field wraps (585 lines) */
static void rom_run_b(unsigned char *rom)
{
    asm_t a;
    rom_init(&a, rom);
    rom_delay(&a, 14000u);                                     /* to field ~1.8 */
    rom_nasty_blit(&a, (uint16_t)((64u << 6) | 32u));          /* 2,048 words: several lines */
    rom_delay(&a, 30000u);                                     /* to field ~5.6 */
    rom_nasty_blit(&a, 0x0000u);                               /* 1024 x 64 words: about 1.85 fields */
    rom_park(&a);
}
static void rom_parked(unsigned char *rom) { asm_t a; rom_init(&a, rom); rom_park(&a); }
#endif
