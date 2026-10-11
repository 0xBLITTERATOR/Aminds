/* R0532 T-WIN (ADR-0072 Amendment A1, specification section 5): the log's copy range.
 *   (a) the setter: every refusal returns AM_ERROR_INVALID_ARGUMENT and leaves the log byte-identical; the success case; the
 *       defaults after am_machine_present_start; refusals from inside a sink callback and with rows pending;
 *   (b) bus_pres_push_row directly, on a hand-built bus, for a grid of row lengths x ranges x source offsets: the slot's colour
 *       equals the source exactly over [first, end) and is the poison everywhere else; the row's header, marker, parity and
 *       RESET stamp are those of an unwindowed push; a row outside the declared lines changes no colour word and is appended;
 *   (c) a real machine on a ROM that sets COLOR00: the windowed machine's rows equal the unwindowed machine's over the window and
 *       are the poison elsewhere; the same vpos/units sequence;
 *   (d) defaults: no range declared = whole rows identical to a machine that never calls the setter.
 * Includes src/machine/am_bus.c textually (as tests/machine/test_cpu_dispatch_index.c includes am_cpu.c) so that the static
 * producer is reachable; links aminds_machine for the rest. */
#ifndef AM_BUS_C_PATH   /* the mutant runner points this at a mutated copy */
#define AM_BUS_C_PATH "../../../../src/machine/am_bus.c"
#endif
#include AM_BUS_C_PATH
#include <stdio.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "../../../R0528_Presentation/tests/host/synth_rom.h"

static int g_n, g_fail;
#define CHECK(c, msg) do { g_n++; if (!(c)) { g_fail++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, (msg)); } } while (0)
#define POISON 0xA5A5u

/* ---------------- (a) the setter ---------------- */
static am_machine_t MA, MB;
static am_present_log_t LA, LB, snap;
static unsigned char ROM[262144];
static am_display_sink_t DS_A, DS_B;
static int cb_call_rc = -1;
static am_machine_t *cb_machine;
static void cb_on_line(void *ctx, const am_display_line_t *line)
{
    (void)ctx; (void)line;
    if (cb_machine != NULL && cb_call_rc == -1) cb_call_rc = (int)am_machine_present_window(cb_machine, 44u, 256u, 258u, 640u);
}
static void nop_line(void *ctx, const am_display_line_t *line) { (void)ctx; (void)line; }
static void nop_frame(void *ctx) { (void)ctx; }

static void test_setter(void)
{
    am_status_t st;
    printf("T-WIN (a): the setter\n");
    CHECK(am_machine_present_window(NULL, 44u, 256u, 258u, 640u) == AM_ERROR_INVALID_ARGUMENT, "NULL machine");
    memset(&MA, 0, sizeof MA);
    CHECK(am_machine_present_window(&MA, 44u, 256u, 258u, 640u) == AM_ERROR_NOT_INITIALIZED, "machine not composed");
    memset(ROM, 0, sizeof ROM); rom_parked(ROM);
    CHECK(am_machine_init(&MA) == AM_OK, "init");
    CHECK(am_memory_load_rom(&MA.memory, ROM, (uint32_t)sizeof ROM) == AM_OK, "rom");
    CHECK(am_machine_reset(&MA) == AM_OK, "reset");
    DS_A.on_line = cb_on_line; DS_A.on_frame = nop_frame; DS_A.ctx = NULL;
    CHECK(am_machine_attach_display_sink(&MA, &DS_A) == AM_OK, "display sink");
    CHECK(am_machine_present_window(&MA, 44u, 256u, 258u, 640u) == AM_ERROR_INVALID_ARGUMENT, "no log attached");
    memset(&LA, 0xCC, sizeof LA);
    CHECK(am_machine_present_start(&MA, &LA) == AM_OK, "present_start");
    CHECK(LA.win_pers == 0u && LA.win_lines == 0u && LA.win_line0 == 0u && LA.win_per0 == 0u, "no range declared after present_start (W9)");
#define REFUSED(call, msg) do { memcpy(&snap, &LA, sizeof LA); st = (call); \
        CHECK(st == AM_ERROR_INVALID_ARGUMENT, msg); CHECK(memcmp(&snap, &LA, sizeof LA) == 0, msg " (log changed)"); } while (0)
    REFUSED(am_machine_present_window(&MA, 44u, 0u, 258u, 640u), "lines zero");
    REFUSED(am_machine_present_window(&MA, 44u, 256u, 258u, 0u), "periods zero");
    REFUSED(am_machine_present_window(&MA, 65535u, 1u, 0u, 1u), "first_line + lines = 65536");
    REFUSED(am_machine_present_window(&MA, 65280u, 256u, 0u, 1u), "first_line + lines = 65536 (second)");
    REFUSED(am_machine_present_window(&MA, 0u, 65536u, 0u, 1u), "lines 65536 (16-bit wrap, W11)");
    REFUSED(am_machine_present_window(&MA, 65536u + 44u, 1u, 0u, 1u), "first_line above 16 bits (W11)");
    REFUSED(am_machine_present_window(&MA, 0u, 1u, 258u, 655u), "first_period + periods = 913");
    REFUSED(am_machine_present_window(&MA, 0u, 1u, 913u, 1u), "first_period above 912");
    CHECK(am_machine_present_window(&MA, 65534u, 1u, 0u, 1u) == AM_OK, "first_line + lines = 65535 accepted");
    CHECK(am_machine_present_window(&MA, 0u, 65535u, 0u, 912u) == AM_OK, "lines 65535, periods 912 accepted");
    CHECK(am_machine_present_window(&MA, 0u, 1u, 911u, 1u) == AM_OK, "first_period + periods = 912 accepted");
    CHECK(am_machine_present_window(&MA, 44u, 256u, 258u, 640u) == AM_OK, "the board's range");
    CHECK(LA.win_line0 == 44u && LA.win_lines == 256u && LA.win_per0 == 258u && LA.win_pers == 640u, "the four words stored");
    CHECK(am_machine_present_window(&MA, 1u, 2u, 3u, 4u) == AM_OK && LA.win_line0 == 1u && LA.win_lines == 2u && LA.win_per0 == 3u && LA.win_pers == 4u, "the last call wins");
    CHECK(am_machine_present_window(&MA, 44u, 256u, 258u, 640u) == AM_OK, "restore");
    /* rows pending: step without draining (am_bus_elapse-style harness) is not available through the API; use the bus-level push */
    LA.row_w++;
    REFUSED(am_bus_present_window(&MA.bus, 44u, 256u, 258u, 640u), "rows pending (W10)");
    LA.row_w--;
    LA.draining = 1u;
    REFUSED(am_bus_present_window(&MA.bus, 44u, 256u, 258u, 640u), "draining (W10)");
    LA.draining = 0u;
    CHECK(am_bus_present_window(NULL, 44u, 256u, 258u, 640u) == AM_ERROR_INVALID_ARGUMENT, "NULL bus");
    /* from inside a sink callback of a logged machine: refused (the machine's own entry via draining) */
    cb_machine = &MA; cb_call_rc = -1;
    {   int i; for (i = 0; i < 400000 && cb_call_rc == -1; i++) if (am_machine_step(&MA) != AM_OK) break; }
    CHECK(cb_call_rc == (int)AM_ERROR_INVALID_ARGUMENT, "refused from inside on_line");
    CHECK(LA.win_line0 == 44u && LA.win_pers == 640u, "the range unchanged by the refused call");
    cb_machine = NULL;
}
#undef REFUSED

/* ---------------- (b) bus_pres_push_row directly ---------------- */
static am_bus_t bus;
static am_timing_t tim;
static am_chipset_t chip;
static am_display_sink_t dsink;
static am_present_log_t LB2;
static uint16_t srcbuf[912 + 8];
static void fill_log_poison(am_present_log_t *l)
{
    unsigned r, p;
    for (r = 0; r < AM_PRES_ROWS; r++) for (p = 0; p < 912u; p++) l->rows[r].colour[p] = POISON;
}
#ifdef AM_CORES
static am_denise_t DEN_MARK;   /* R0541 (ADR-0080 D7.3): the hand-built bus's Denise, under AM_CORES only (push_case) */
#endif
static void push_case(unsigned units, int have_range, unsigned l0, unsigned nl, unsigned p0, unsigned np, unsigned off, unsigned vpos, int marker, unsigned flags)
{
    am_display_line_t line;
    am_pres_row_t ref_hdr, *slot;
    unsigned p, n, first, end, bad = 0;
    uint16_t *src = srcbuf + off;
    /* two logs: LB2 windowed (or not), LB unwindowed, same push */
    unsigned q;
    for (q = 0; q < 912u + 8u; q++) srcbuf[q] = (uint16_t)(q < off ? 0x7777u : (q - off + 1u));
    for (q = off + units; q < 912u + 8u; q++) srcbuf[q] = 0x5A5Au;           /* beyond units: poison in the source (W7) */
    memset(&bus, 0, sizeof bus); memset(&tim, 0, sizeof tim);
    bus.initialized = 1; bus.timing = &tim; bus.chipset = &chip; bus.display = &dsink;
    dsink.on_frame = marker ? nop_frame : NULL; dsink.on_line = nop_line;
    tim.vpos = marker ? 0u : 5u; tim.hpos = marker ? 0u : 9u; tim.lace = 1u; tim.lof = 1u;
#ifdef AM_CORES
    /* R0541 (ADR-0080 D7.3, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; SPEC 6 (c): amended where it lives,
     * under AM_CORES ONLY - the whole frozen suite runs against the ON machine): under AM_CORES the log's marker is the ROW's mark
     * (am_denise_ring_mark), not the timing's, so the hand-built bus is given a Denise whose oldest undelivered row carries the mark the
     * timing above describes (end of field, lace 1, lof 1). The OFF build reads the timing, unchanged. */
    (void)am_denise_init(&DEN_MARK);
    DEN_MARK.ring[0].eof = marker ? 7u : 0u;
    atomic_store_explicit(&DEN_MARK.ring_w, 1u, memory_order_relaxed);
    bus.denise = &DEN_MARK;
#endif
    memset(&line, 0, sizeof line);
    line.colour = src; line.units = (uint16_t)units; line.vpos = (uint16_t)vpos; line.frame = 3u; line.serial = 77u; line.flags = (uint8_t)flags;
    /* unwindowed reference push */
    memset(&LB, 0, sizeof LB); bus.pres = &LB; fill_log_poison(&LB);
    bus_pres_push_row(&bus, &line);
    ref_hdr = LB.rows[0];
    /* the push under test */
    memset(&LB2, 0, sizeof LB2); bus.pres = &LB2; fill_log_poison(&LB2);
    if (have_range) { LB2.win_line0 = (uint16_t)l0; LB2.win_lines = (uint16_t)nl; LB2.win_per0 = (uint16_t)p0; LB2.win_pers = (uint16_t)np; }
    bus_pres_push_row(&bus, &line);
    slot = &LB2.rows[0];
    n = units > 912u ? 912u : units;
    first = 0; end = n;
    if (have_range) {
        if (vpos < l0 || vpos >= l0 + nl) end = 0;
        else { first = p0; if (end > first + np) end = first + np; if (first > end) first = end; }
    }
    CHECK(LB2.row_w == 1u && LB.row_w == 1u, "the row is appended in every case");
    CHECK(slot->serial == ref_hdr.serial && slot->frame == ref_hdr.frame && slot->vpos == ref_hdr.vpos && slot->units == ref_hdr.units &&
          slot->flags == ref_hdr.flags && slot->lace == ref_hdr.lace && slot->lof == ref_hdr.lof, "header, flags, marker parity as an unwindowed push");
    CHECK(slot->units == n, "units = min(units, 912)");
    if (marker) CHECK((slot->flags & AM_PRES_F_END_OF_FIELD) && slot->lace == 1u && slot->lof == 1u, "the marker and its parity are present although the row may carry no colour");
    if (flags & 1u) CHECK(slot->flags & AM_PRES_F_RESET_LINE, "the RESET stamp is present");
    for (p = 0; p < 912u; p++) {
        uint16_t want = (p >= first && p < end) ? src[p] : (uint16_t)POISON;
        if (slot->colour[p] != want) bad++;
    }
    CHECK(bad == 0u, "the slot's colour is the source over [first, end) and the poison elsewhere");
    if (bad) printf("       units=%u range=%d (%u,%u,%u,%u) off=%u vpos=%u: %u words wrong\n", units, have_range, l0, nl, p0, np, off, vpos, bad);
}
static void test_push(void)
{
    static const unsigned units_l[] = {0, 1, 7, 8, 9, 15, 16, 17, 257, 258, 259, 897, 898, 899, 908, 912, 913};
    static const unsigned rng[][4] = { {0,0,0,0}, {44,256,258,640}, {0,1,0,1}, {0,65535,0,912}, {44,256,897,1} };
    static const unsigned vp[] = {0, 43, 44, 100, 299, 300, 312};
    unsigned u, r, o, v, f;
    printf("T-WIN (b): bus_pres_push_row on a hand-built bus\n");
    for (u = 0; u < sizeof units_l / sizeof units_l[0]; u++)
        for (r = 0; r < 5; r++)
            for (o = 0; o < 4; o++)
                for (v = 0; v < sizeof vp / sizeof vp[0]; v++)
                    for (f = 0; f < 4; f++)
                        push_case(units_l[u], r != 0, rng[r][0], rng[r][1], rng[r][2], rng[r][3], o, vp[v], f & 1, (f >> 1) & 1u);
    /* a row at vpos 0 with hpos 0 and on_frame set still carries END_OF_FIELD with no colour at all (inside the loops: vpos 0 is outside (44,256)) */
    {   unsigned p, nonpoison = 0;
        push_case(908, 1, 44, 256, 258, 640, 0, 0, 1, 0);
        for (p = 0; p < 912u; p++) if (LB2.rows[0].colour[p] != POISON) nonpoison++;
        CHECK(nonpoison == 0u, "a row outside the declared lines changes no colour word");
        CHECK((LB2.rows[0].flags & AM_PRES_F_END_OF_FIELD) != 0u && LB2.row_w == 1u, "the marker row outside the lines is still appended with END_OF_FIELD");
    }
}

/* ---------------- (c) real machine, real rows ---------------- */
#define MAXROWS 500   /* < AM_PRES_ROWS (512): every row has a fresh slot, so "the slot's earlier content" is the poison */
static struct cap { unsigned vpos, units; uint16_t colour[912]; } CA[MAXROWS], CB[MAXROWS];
typedef struct { struct cap *c; unsigned n; } capctx_t;
static capctx_t ctxA, ctxB;
static void cap_line(void *ctx, const am_display_line_t *line)
{
    capctx_t *k = (capctx_t *)ctx;
    if (k->n < MAXROWS) { k->c[k->n].vpos = line->vpos; k->c[k->n].units = line->units; memcpy(k->c[k->n].colour, line->colour, 912u * 2u); k->n++; }
}
static void rom_colour(unsigned char *rom)
{
    asm_t a;
    rom_init(&a, rom);
    w16(&a, 0x3D7C); w16(&a, 0x0F0Fu); w16(&a, 0x0180);        /* move.w #$0F0F,COLOR00 ($DFF180; a6 = $DFF000) */
    rom_park(&a);
}
static int setup(am_machine_t *m, am_present_log_t *log, am_display_sink_t *ds, capctx_t *k, int windowed)
{
    unsigned r, p;
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_memory_load_rom(&m->memory, ROM, (uint32_t)sizeof ROM) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    ds->on_line = cap_line; ds->on_frame = nop_frame; ds->ctx = k;
    if (am_machine_attach_display_sink(m, ds) != AM_OK || am_machine_present_start(m, log) != AM_OK) return 0;
    if (windowed) {
        if (am_machine_present_window(m, 44u, 256u, 258u, 640u) != AM_OK) return 0;
        for (r = 0; r < AM_PRES_ROWS; r++) for (p = 0; p < 912u; p++) log->rows[r].colour[p] = POISON;
    }
    return 1;
}
static void test_real(void)
{
    unsigned i, p, bad_in = 0, bad_out = 0, bad_seq = 0, nonzero = 0, inrows = 0;
    static am_present_log_t LC;
    static am_machine_t MC;
    static am_display_sink_t DSC;
    static capctx_t ctxC;
    printf("T-WIN (c), (d): a real machine, real rows\n");
    memset(ROM, 0, sizeof ROM); rom_colour(ROM);
    ctxA.c = CA; ctxA.n = 0; ctxB.c = CB; ctxB.n = 0; ctxC.c = CA; ctxC.n = 0;
    CHECK(setup(&MA, &LA, &DS_A, &ctxA, 0), "machine A (no range) set up");
    CHECK(setup(&MB, &LB, &DS_B, &ctxB, 1), "machine B (the board's range, slots poisoned) set up");
    for (i = 0; i < 4000000 && (ctxA.n < MAXROWS || ctxB.n < MAXROWS); i++) {
        if (ctxA.n < MAXROWS && am_machine_step(&MA) != AM_OK) break;
        if (ctxB.n < MAXROWS && am_machine_step(&MB) != AM_OK) break;
    }
    CHECK(ctxA.n == MAXROWS && ctxB.n == MAXROWS, "both machines delivered the rows");
    for (i = 0; i < MAXROWS; i++) {
        int inl = CB[i].vpos >= 44u && CB[i].vpos < 300u;
        if (CA[i].vpos != CB[i].vpos || CA[i].units != CB[i].units) bad_seq++;
        for (p = 0; p < 912u; p++) {
            int inwin = inl && p >= 258u && p < 898u && p < CB[i].units;
            if (inwin) { if (CB[i].colour[p] != CA[i].colour[p]) bad_in++; if (CA[i].colour[p] != 0u) nonzero++; }
            else if (CB[i].colour[p] != POISON) { if (bad_out++ < 3) printf("       row %u vpos %u units %u p %u = %04x\n", i, CB[i].vpos, CB[i].units, p, CB[i].colour[p]); }
        }
        if (inl) inrows++;
    }
    CHECK(bad_seq == 0u, "the same vpos and units sequence");
    CHECK(bad_in == 0u, "the window's periods of the declared lines equal the unwindowed machine's");
    CHECK(bad_out == 0u, "every period outside the window, and every period of a row outside the lines, is the poison");
    CHECK(nonzero > 0u && inrows > 0u, "the ROM's COLOR00 reaches the window (the comparison is not vacuous)");
    /* (d) defaults: a second unwindowed machine delivers whole rows identical to A */
    CHECK(setup(&MC, &LC, &DSC, &ctxC, 0), "machine C set up");
    {   static struct cap CC[MAXROWS]; unsigned bad = 0;
        ctxC.c = CC; ctxC.n = 0;
        for (i = 0; i < 4000000 && ctxC.n < MAXROWS; i++) if (am_machine_step(&MC) != AM_OK) break;
        for (i = 0; i < MAXROWS; i++) if (CC[i].vpos != CA[i].vpos || CC[i].units != CA[i].units || memcmp(CC[i].colour, CA[i].colour, CA[i].units * 2u) != 0) bad++;
        CHECK(ctxC.n == MAXROWS && bad == 0u, "(d) with no range declared the whole row is delivered, as on a machine that never calls the setter");
    }
}

int main(void)
{
    (void)rom_run_b; (void)rom_delay; (void)rom_nasty_blit;
    test_setter();
    test_push();
    test_real();
    printf("T-WIN: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
