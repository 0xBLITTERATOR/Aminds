/*
 * test_games_a_wordsync.c - R0565 A (Pang): the DSKLEN write that STARTS the transfer closes the WORDSYNC gate (ADR-0031
 * Amendment A3, convention CC-42, RATIFIED 2026-11-22; releases/R0565_Games_Corrections/specs/spec.md section A).
 *
 * A composed machine, the Copper parked, the drive boundary driven directly with a synthetic word stream (no ADF): words are
 * offered through am_chipset_disk_input one per line, and time runs a whole line after each so the controller's three fixed
 * slots move every admitted word to chip RAM (the harness shape of tests/machine/test_disk_dma.c). What reached RAM is read
 * back through the untimed storage path. A READ of LENGTH 4, DSKSYNC = $4489, ADKCON WORDSYNC set unless stated.
 *
 * Fail-first: T-A1, T-A2 and T-A3 FAIL on the base; T-A4, T-A5, T-A6 are regression guards (F-DK4, M-11, WORDSYNC clear).
 */
#include "r0565_common.h"

#define SYNC      0x4489u
#define BUF       0x00004000u
#define LINE      227u
#define D1        0x1111u
#define D2        0x2222u
#define D3        0x3333u
#define D4        0x4444u

static am_machine_t *g_m;

static void dsklen(uint16_t v) { chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DSKLEN, v); }

static void feed(uint16_t word)
{
    (void)am_chipset_disk_input(&g_m->chipset, word);
    (void)elapse(g_m, LINE);
}

static void setup(int wordsync)
{
    unsigned i;

    if (g_m != NULL) {
        free(g_m);
    }
    g_m = new_machine();
    park_copper(g_m);
    for (i = 0u; i < 16u; i++) {
        seed16(g_m, BUF + 2u * i, 0xEEEEu);   /* poison */
    }
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DSKPTH, (uint16_t)((BUF >> 16) & 7u));
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DSKPTL, (uint16_t)(BUF & 0xFFFEu));
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DSKSYNC, SYNC);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_ADKCON,
               wordsync ? (uint16_t)(0x8000u | AM_CHIPSET_ADKCON_WORDSYNC) : (uint16_t)AM_CHIPSET_ADKCON_WORDSYNC);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_DSKEN));
    (void)elapse(g_m, LINE);
}

static int buf_is(uint32_t at, uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    return peek16(g_m, at) == a && peek16(g_m, at + 2u) == b && peek16(g_m, at + 4u) == c && peek16(g_m, at + 6u) == d;
}

static void show(const char *what, uint32_t at)
{
    printf("      %s: $%04X $%04X $%04X $%04X $%04X $%04X\n", what, peek16(g_m, at), peek16(g_m, at + 2u),
           peek16(g_m, at + 4u), peek16(g_m, at + 6u), peek16(g_m, at + 8u), peek16(g_m, at + 10u));
}

static void t_a1(void)
{
    printf("T-A1: disarm; a sync passes; arm; start; then S D1 D2 D3 D4\n");
    setup(1);
    dsklen(0x4000u);                 /* disarm (bit 15 clear) */
    feed(SYNC);                      /* a mark passes under the head while disarmed */
    dsklen((uint16_t)(0x8000u | 4u));   /* arm */
    dsklen((uint16_t)(0x8000u | 4u));   /* start: "This actually starts the DMA" (node0192 step 4) */
    feed(SYNC); feed(D1); feed(D2); feed(D3); feed(D4);
    show("RAM", BUF);
    CHECK(buf_is(BUF, D1, D2, D3, D4), "*** T-A1: the four words admitted are D1..D4 (the first after the first post-start match)");
}

static void t_a2(void)
{
    printf("T-A2: disarm; arm; a sync passes; start; then S D1 D2 D3 D4\n");
    setup(1);
    dsklen(0x4000u);
    dsklen((uint16_t)(0x8000u | 4u));   /* arm only */
    feed(SYNC);                      /* a mark passes after the arming write, before the start */
    dsklen((uint16_t)(0x8000u | 4u));   /* start */
    feed(SYNC); feed(D1); feed(D2); feed(D3); feed(D4);
    show("RAM", BUF);
    CHECK(buf_is(BUF, D1, D2, D3, D4), "*** T-A2: the four words admitted are D1..D4");
}

static void t_a3(void)
{
    printf("T-A3 (CC-42): a start written over a running transfer re-arms the WORDSYNC wait\n");
    setup(1);
    dsklen(0x4000u);
    dsklen((uint16_t)(0x8000u | 6u));
    dsklen((uint16_t)(0x8000u | 6u));   /* start, LENGTH 6 */
    feed(SYNC); feed(0xA0A0u); feed(0xB0B0u);   /* synced; two words admitted */
    CHECK(peek16(g_m, BUF) == 0xA0A0u && peek16(g_m, BUF + 2u) == 0xB0B0u && g_m->chipset.dsk_active == 1u,
          "two words admitted, the transfer still running");
    dsklen((uint16_t)(0x8000u | 4u));   /* bit 15 again, previous bit 15 set: a start over the running transfer */
    feed(0x5A5Au);                   /* X1 */
    feed(SYNC); feed(D1); feed(D2); feed(D3); feed(D4);
    show("RAM", BUF);
    CHECK(buf_is(BUF + 4u, D1, D2, D3, D4), "*** T-A3: X1 is not admitted; D1..D4 follow the post-restart match (CC-42)");
}

static void t_a4(void)
{
    printf("T-A4 (guard, F-DK4): a sync passing while disarmed sets DSKSYN in INTREQ\n");
    setup(1);
    dsklen(0x4000u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)AM_CHIPSET_INT_DSKSYN);   /* clear */
    feed(SYNC);
    CHECK((g_m->chipset.intreq & AM_CHIPSET_INT_DSKSYN) != 0u, "T-A4: INTREQ DSKSYN is set by the pre-start match");
}

static void t_a5(void)
{
    printf("T-A5 (guard, M-11): a DMACON suspend and resume keeps the gate open\n");
    setup(1);
    dsklen(0x4000u);
    dsklen((uint16_t)(0x8000u | 4u));
    dsklen((uint16_t)(0x8000u | 4u));
    feed(SYNC); feed(D1);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)AM_CHIPSET_DMACON_DSKEN);   /* DSKEN off */
    (void)elapse(g_m, LINE);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DSKEN));
    feed(D2);
    show("RAM", BUF);
    CHECK(peek16(g_m, BUF) == D1 && peek16(g_m, BUF + 2u) == D2, "T-A5: D2 admitted after the resume without a new sync");
}

static void t_a6(void)
{
    printf("T-A6 (guard): WORDSYNC clear admits from the first word after the start\n");
    setup(0);
    dsklen(0x4000u);
    dsklen((uint16_t)(0x8000u | 4u));
    dsklen((uint16_t)(0x8000u | 4u));
    feed(D1); feed(D2); feed(D3); feed(D4);
    show("RAM", BUF);
    CHECK(buf_is(BUF, D1, D2, D3, D4), "T-A6: D1..D4 admitted with WORDSYNC clear");
}

int main(void)
{
    printf("R0565 A - the WORDSYNC gate closed by the starting write (ADR-0031 A3, CC-42), %s\n", TREE_NAME);
    t_a1();
    t_a2();
    t_a3();
    t_a4();
    t_a5();
    t_a6();
    free(g_m);
    return r0565_finish("test_games_a_wordsync");
}
