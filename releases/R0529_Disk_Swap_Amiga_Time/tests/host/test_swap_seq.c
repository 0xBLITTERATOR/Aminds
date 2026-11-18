/*
 * test_swap_seq.c - R0529 T-SEQ (ADR-0071 D1, D3-D7, D9; specs/swap_interval.md Sec 6): THE BOARD'S OWN DRIVER TEXT, THE
 * REAL MACHINE AND A FAKE CARD. The swap's sequence, by absolute expectations: the eject at boundary F and the insert at
 * exactly F + N; the four outcomes; the refusal in the interval; /KBRST in the interval; nothing written while the drive
 * is empty; persistence resuming after the insert.
 *
 * WHAT RUNS. ks_card_write, ks_card_load, g_ks_card, ks_persist, ks_disk_swap and ks_swap_boundary are EXTRACTED AT BUILD
 * TIME from the tree's own src/hal/rpi4/main.c (extract_swap_driver.sh; the build fails if a name is missing), so what
 * runs is the board's own sequencing text. The harness supplies what main.c supplies: recorders for uart0_puts and put_dec,
 * a counting gov_prime, a deterministic clock that can be told how long the insert takes, g_sd, ks_sd_error, the real
 * am_disk_select (the gesture is the three real key events) and the board's catalogue, g_d8_window_*; the REAL am_disk_io.c,
 * am_disk_swap.c and machine layer; and a FAKE CARD (am_storage_load and am_storage_write_sectors, in memory, with fault
 * injection) under the extracted adapters. Faults are injected at the machine-facing calls too (a refused eject, a
 * refused insert).
 *
 * WHAT IS TRANSCRIBED, NOT EXTRACTED: the harness's per-boundary function repeats ks_field's statements - the countdown,
 * the gesture, publish and persist. Their order is pinned in main.c by check_component_observation.sh row (13) R10 (f),
 * not shown by this test; a boundary here is a harness boundary, not a machine field (T-ROM runs real fields).
 *
 * The unit and the two driver units are #included (DSW_UNIT_C, DIO_UNIT_C, DSEL_UNIT_C name them) so that
 * mutate_swap_driver.sh can substitute edited copies. No ROM, no ADF: every image here is synthetic.
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#include "aminds/am_disk_io.h"
#include "aminds/am_disk_swap.h"
#include "am_storage_rpi4.h"
#include "am_disk_select.h"
#include "aminds/am_memory.h"
#include <stdarg.h>

#ifndef DSW_UNIT_C
#define DSW_UNIT_C "hal/am_disk_swap.c"
#endif
#ifndef DIO_UNIT_C
#define DIO_UNIT_C "hal/am_disk_io.c"
#endif
#ifndef DSEL_UNIT_C
#define DSEL_UNIT_C "hal/rpi4/am_disk_select.c"
#endif
#ifndef SWAP_DRIVER_INC
#error "SWAP_DRIVER_INC must name the driver text extract_swap_driver.sh wrote"
#endif

#define AM_KS_FIELD_US   19967u
#define AM_SD_OK         0
#define SECT             512u
#define NFILES           3
#define PR               (void)printf

/* ================================================================== the checks */
static int g_group_fail;
static void ck(int cond, const char *msg)
{
    g_checks++;
    if (!cond) { g_failures++; g_group_fail++; PR("  [FAIL] %s\n", msg); }
}
#define CK(c, m) ck((c) ? 1 : 0, m)
static void group_begin(void) { g_group_fail = 0; }
static void group_end(const char *name)
{
    if (g_group_fail == 0) { PR("  [PASS] %s\n", name); }
    else                   { PR("  [FAIL] %s: %d check(s) failed\n", name, g_group_fail); }
}

/* ================================================================== what main.c supplies */
static struct { struct { int code; } last_error; } g_sd;
static int      g_d8_window_open;
static uint32_t g_d8_window_swaps;
static uint64_t g_now;                       /* the deterministic clock, in us */
static uint32_t g_gov;                       /* governor re-anchors */
static uint32_t g_insert_cost;               /* how long the machine's insert takes on the host clock, in us */
static uint32_t g_n_eject_calls, g_n_insert_calls;
static int      g_inj_ins_refuse, g_inj_eject_refuse;
static uint32_t g_b;                         /* the boundary index: this harness's own count, independent of the unit's */
static char     g_out[1u << 16];
static size_t   g_outn;
static unsigned g_sd_errors;

static void out_clear(void) { g_out[0] = '\0'; g_outn = 0u; }
static void uart0_puts(const char *s)
{
    size_t n = strlen(s);
    if (g_outn + n >= sizeof g_out) { n = sizeof g_out - 1u - g_outn; }
    memcpy(g_out + g_outn, s, n);
    g_outn += n;
    g_out[g_outn] = '\0';
}
static void put_dec(uint64_t v) { char b[24]; (void)snprintf(b, sizeof b, "%llu", (unsigned long long)v); uart0_puts(b); }
static void gov_prime(void) { g_gov++; }
static void ks_sd_error(const char *w) { (void)w; g_sd_errors++; uart0_puts("[sd-error]\n"); }
static uint64_t ks_now_us(void *ctx) { (void)ctx; return g_now; }

static am_disk_select_t g_sel;
static am_disk_select_t *kbd_input_disk_select(void) { return &g_sel; }

/* the machine-facing calls, wrapped: counted, with one-shot refusals, and the insert takes g_insert_cost us on the host clock */
static am_status_t t_machine_insert(am_machine_t *m, am_disk_medium_t *md)
{
    g_n_insert_calls++;
    if (g_inj_ins_refuse) { g_inj_ins_refuse = 0; return AM_ERROR_INVALID_ARGUMENT; }
    g_now += g_insert_cost;
    return am_machine_disk_insert(m, md);
}
static am_status_t t_machine_eject(am_machine_t *m)
{
    g_n_eject_calls++;
    if (g_inj_eject_refuse) { g_inj_eject_refuse = 0; return AM_ERROR_INVALID_ARGUMENT; }
    return am_machine_disk_eject(m);
}
#define am_machine_disk_insert t_machine_insert
#define am_machine_disk_eject  t_machine_eject

/* ================================================================== the fake card (under the storage unit's two calls) */
static struct {
    uint8_t  file[NFILES][AM_DISK_MEDIUM_BYTES];
    uint8_t  pristine[NFILES][AM_DISK_MEDIUM_BYTES];
    int      cur;                              /* the file loaded (the whitelist's file); -1 none */
    uint32_t nwrites, nloads;
    int      fail_all;                         /* every write fails */
    int      load_fail;                        /* the next load fails (once) */
} card;
static am_storage_blockdev_t g_ks_bd;
static am_storage_env_t g_ks_env;
static int t_write_sectors(const am_storage_blockdev_t *bd, const am_storage_medium_view_t *v, uint32_t first, uint32_t count)
{
    (void)bd;
    card.nwrites++;
    g_now += 300u + 40u * count;
    if (card.fail_all || card.cur < 0) { g_now += 9000u; return 5; }
    memcpy(&card.file[card.cur][(size_t)first * SECT], v->bytes + (size_t)first * SECT, (size_t)count * SECT);
    return AM_STORAGE_OK;
}
static int t_load(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name,
                  const am_storage_medium_view_t *v, uint64_t t)
{
    (void)bd; (void)env; (void)t;
    card.nloads++;
    g_now += 700000u;                            /* the load's stop, 0.7 s */
    if (card.load_fail) {
        card.load_fail = 0;
        memset(v->bytes, 0, AM_DISK_MEDIUM_BYTES);   /* I-SD11: a refused load leaves the bytes zeroed */
        card.cur = -1;
        g_sd.last_error.code = 3;
        return 7;
    }
    card.cur = name[0] - 'A';
    memcpy(v->bytes, card.file[card.cur], AM_DISK_MEDIUM_BYTES);
    return AM_STORAGE_OK;
}
#define am_storage_write_sectors t_write_sectors
#define am_storage_load          t_load

static void card_reset(void)
{
    int f;
    uint32_t i;
    memset(&card, 0, sizeof card);
    card.cur = -1;
    for (f = 0; f < NFILES; f++) {
        for (i = 0; i < AM_DISK_MEDIUM_BYTES; i++) { card.file[f][i] = (uint8_t)(i * 7u + (uint32_t)f * 131u + (i >> 9) * 13u + (i >> 17)); }
        memcpy(card.pristine[f], card.file[f], AM_DISK_MEDIUM_BYTES);
    }
}

/* ================================================================== the units and the board's own driver text */
#include DSW_UNIT_C
#include DIO_UNIT_C
#include DSEL_UNIT_C
static am_disk_io_t g_disk_io;
static am_disk_medium_t g_disk_medium;
static am_disk_swap_t g_swap;
#include "am_disk_outcome.h"   /* R0564 (ADR-0086 D7.2; spec 10.3, C-7): ks_disk_swap returns an am_dm_outcome_t */
#include SWAP_DRIVER_INC

/* ================================================================== the harness's per-boundary function (ks_field's statements) */
static void gesture(void)
{
    am_kbd_event_t e;
    e.kind = AM_KBD_EV_BREAK; e.code = AM_DISK_SELECT_CTRL;   (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LALT;                              (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LAMIGA;                            (void)am_disk_select_event(&g_sel, e);
    e.kind = AM_KBD_EV_MAKE; e.code = AM_DISK_SELECT_CTRL;     (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LALT;                              (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LAMIGA;                            (void)am_disk_select_event(&g_sel, e);
}
static void do_boundary(void)
{
    const char *want = NULL;
    g_b++;
    g_machine.timing.frame++;
    ks_swap_boundary(&g_machine);                                       /* ADR-0071 D4 */
    if (am_disk_select_take(kbd_input_disk_select(), &want) != 0) { ks_disk_swap(&g_machine, want); }
    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
}

static const char *k_names[NFILES] = { "A.ADF", "B.ADF", "C.ADF" };
static void setup(uint32_t interval)
{
    int f;
    CK(compose(&g_machine, &am_machine_profile_a500_pal), "a PAL machine is composed");
    memset(&g_disk_medium, 0, sizeof g_disk_medium);
    card_reset();
    memset(&g_disk_io, 0, sizeof g_disk_io);
    memset(&g_swap, 0, sizeof g_swap);
    memset(&g_sd, 0, sizeof g_sd);
    g_now = 0; g_gov = 0; g_insert_cost = 4809u; g_n_eject_calls = g_n_insert_calls = 0u;
    g_inj_ins_refuse = g_inj_eject_refuse = 0; g_b = 0u; g_sd_errors = 0u;
    g_d8_window_open = 1; g_d8_window_swaps = 0u;
    am_disk_select_init(&g_sel);
    for (f = 0; f < NFILES; f++) { (void)am_disk_select_add(&g_sel, k_names[f]); }
    am_disk_io_init(&g_disk_io, &g_disk_medium, &g_ks_card, (uint64_t)AM_KS_FIELD_US);
    if (interval != 0u) { CK(am_disk_swap_init(&g_swap, interval) == AM_DISK_SWAP_OK, "the unit is wired"); }
    CK(am_disk_io_load(&g_disk_io, "A.ADF", 0u) == 0, "the boot load");
    CK(am_disk_io_insert(&g_disk_io, &g_machine) == AM_OK, "the boot insert");
    (void)am_disk_select_set_current(&g_sel, "A.ADF");
    g_machine.timing.frame = 0u;
    g_gov = 0u;
    out_clear();
}
static int drive_empty(void) { return g_machine.drive.medium == NULL && am_machine_medium_id(&g_machine) == 0u; }
static int drive_in(void) { return g_machine.drive.medium != NULL && am_machine_medium_id(&g_machine) != 0u; }
static void commit(uint32_t s, uint8_t tag)    /* the decoder's effect: the sector's bytes change, generation++ */
{
    uint32_t k;
    for (k = 0; k < 8; k++) { g_disk_medium.bytes[s * SECT + k] = (uint8_t)(g_disk_medium.bytes[s * SECT + k] ^ (uint8_t)(tag | 1u)); }
    g_disk_medium.generation++;
}
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 0xcbf29ce484222325ull; size_t i; for (i = 0; i < n; i++) { h = (h ^ p[i]) * 0x100000001b3ull; } return h; }
static int out_is(const char *s) { return strcmp(g_out, s) == 0; }
static int out_has(const char *s) { return strstr(g_out, s) != NULL; }

static void expect_swap_lines(char *dst, size_t cap, const char *name, uint32_t F, uint32_t N)
{
    (void)snprintf(dst, cap, "\n[R0479] disk change requested: %s\n[R0529] eject at field %u\n[R0529] the drive stays empty for %u fields: %s is inserted at field %u\n",
                   name, (unsigned)F, (unsigned)N, name, (unsigned)(F + N));
}

/* ================================================================== (1) timing */
static void t_timing(void)
{
    static const uint32_t ks[] = { 0u, 1u, 7u, 49u, 50u, 51u, 103u };
    uint32_t n, ki;
    int all = 1;
    group_begin();
    for (n = 26u; n <= 120u; n++) {
        for (ki = 0u; ki < sizeof ks / sizeof ks[0]; ki++) {
            uint32_t k = ks[ki], F, j;
            char want[400], line[400];
            int ok = 1;
            setup(n);
            for (j = 0u; j < k; j++) { do_boundary(); }
            out_clear();
            gesture();
            do_boundary();
            F = g_b;
            expect_swap_lines(want, sizeof want, "B.ADF", F, n);
            ok &= out_is(want);
            ok &= (am_disk_swap_fields(&g_swap) == F);                   /* the unit counted every boundary: its count is this harness's */
            ok &= (g_n_eject_calls == 1u) && drive_empty() && (g_machine.drive.chng == 1u) && am_disk_swap_busy(&g_swap);
            ok &= (g_gov == 1u);                                         /* one re-anchor at the gesture: the load's stop */
            ok &= (am_disk_swap_due_field(&g_swap) == F + n);
            for (j = 1u; j < n; j++) {                                   /* the drive is empty at every boundary F .. F+N-1 */
                out_clear();
                do_boundary();
                ok &= (g_outn == 0u) && drive_empty() && (g_machine.drive.chng == 1u) && am_disk_swap_busy(&g_swap) && (g_n_insert_calls == 1u);
                ok &= (am_disk_swap_fields(&g_swap) == g_b);
            }
            out_clear();
            do_boundary();                                               /* the boundary F + N: the insert */
            (void)snprintf(line, sizeof line, "[R0529] insert at field %u: B.ADF (%u fields empty) insert_us=%u\n[R0479] inserted: B.ADF - DSKCHANGE stays low until the guest steps the heads (Table 8-5)\n",
                           (unsigned)(F + n), (unsigned)n, (unsigned)g_insert_cost);
            ok &= out_is(line);
            ok &= (g_b == F + n) && drive_in() && !am_disk_swap_busy(&g_swap) && (g_n_insert_calls == 2u);   /* boot insert + this one: at EXACTLY F + N */
            ok &= (g_gov == 1u);                                         /* no re-anchor: the insert took < one field */
            ok &= (g_sel.current == 1u);                                 /* set_current moved to the inserted diskette */
            ok &= (g_disk_io.lent == NULL);
            if (!ok) { all = 0; PR("  [FAIL] T-SEQ (1): N = %u, gesture at boundary %u\n", (unsigned)n, (unsigned)k); }
        }
    }
    CK(all, "T-SEQ (1): for every N from 26 to 120 and seven gesture boundaries the eject is at F, the drive is empty at every boundary F..F+N-1, the insert is at exactly F+N, with the lines (a printed N equal to the unit's interval, not the macro's 100)");
    {   /* the slow insert: one more governor re-anchor (ADR-0059 A3.2 (4)) */
        char line[400];
        setup(26u); g_insert_cost = 19966u; gesture(); do_boundary();
        { uint32_t j; for (j = 1u; j <= 26u; j++) { do_boundary(); } }
        CK(g_gov == 1u, "T-SEQ (1): an insert of 19,966 us (below one field) does not re-anchor");
        setup(26u); g_insert_cost = 19967u; gesture(); do_boundary();
        { uint32_t j; for (j = 1u; j <= 26u; j++) { do_boundary(); } }
        CK(g_gov == 2u, "T-SEQ (1): an insert of 19,967 us (one field) re-anchors once more");
        (void)snprintf(line, sizeof line, "insert_us=%u\n", 19967u);
        CK(out_has(line), "T-SEQ (1): the printed insert_us is the harness clock's");
    }
    group_end("T-SEQ (1) timing: eject at F, insert at exactly F+N, the lines carry the unit's N, one re-anchor at the gesture and one more only for a slow insert");
}

/* ================================================================== (2) the four outcomes */
static void t_outcomes(void)
{
    char want[600];
    group_begin();
    /* a. the eject is refused: the diskette stays in, today's print, not armed */
    setup(100u);
    g_inj_eject_refuse = 1; gesture(); do_boundary();
    CK(out_is("\n[R0479] disk change requested: B.ADF\n[R0479] eject refused - the diskette stays in\n"), "T-SEQ (2a): the eject refused prints today's line and no [R0529] line");
    CK(drive_in() && !am_disk_swap_busy(&g_swap) && g_gov == 0u, "T-SEQ (2a): the diskette stays in, the countdown is not armed, no re-anchor");
    CK(g_d8_window_swaps == 1u, "T-SEQ (2a): the window counted the taken gesture (today's order: the count precedes the eject)");
    /* a second gesture later recovers */
    out_clear(); gesture(); do_boundary();
    CK(out_has("[R0529] the drive stays empty for 100 fields: ") && am_disk_swap_busy(&g_swap), "T-SEQ (2a): a later gesture proceeds");

    /* b. sectors outstanding after persist: the swap is refused, the same diskette goes back in */
    setup(100u);
    do_boundary(); card.fail_all = 1; commit(40u, 1u); commit(41u, 2u); do_boundary();
    CK(am_disk_io_retry_pending(&g_disk_io), "T-SEQ (2b) setup: a failed run is pending");
    out_clear(); gesture(); do_boundary();
    (void)snprintf(want, sizeof want, "\n[R0479] disk change requested: B.ADF\n[R0529] eject at field %u\n[R0479] WARNING: the outgoing diskette has sectors that did NOT reach the card - the swap is REFUSED so they are not lost; the diskette goes back in\n", (unsigned)g_b);
    CK(out_is(want), "T-SEQ (2b): the eject line, then today's WARNING, nothing else");
    CK(drive_in() && !am_disk_swap_busy(&g_swap) && card.nloads == 1u, "T-SEQ (2b): the same diskette is back in, not armed, the load never ran");
    CK(am_disk_io_retry_pending(&g_disk_io), "T-SEQ (2b): the sectors stay pending (a refused swap re-seeds nothing)");

    /* c. the load fails: the drive is left empty, not armed; a second gesture recovers */
    setup(100u);
    card.load_fail = 1; gesture(); do_boundary();
    CK(out_is("\n[R0479] disk change requested: B.ADF\n[R0529] eject at field 1\n[R0479] load failed - the drive is left EMPTY rather than holding a zeroed image\n[sd-error]\n"), "T-SEQ (2c): the load failed: today's line and the storage error, no [R0529] 'stays empty' line");
    CK(drive_empty() && !am_disk_swap_busy(&g_swap), "T-SEQ (2c): the drive is left EMPTY and the countdown is NOT armed (there is nothing to insert)");
    { uint32_t j; int quiet = 1; for (j = 0u; j < 130u; j++) { out_clear(); do_boundary(); quiet &= (g_outn == 0u) && drive_empty(); }
      CK(quiet, "T-SEQ (2c): the drive stays empty and nothing is inserted at any later boundary"); }
    out_clear(); gesture(); do_boundary();
    CK(out_has("[R0529] the drive stays empty for 100 fields: ") && am_disk_swap_busy(&g_swap) && g_n_eject_calls == 2u && drive_empty(), "T-SEQ (2c): a second gesture recovers (an eject of an empty drive is AM_OK) and arms the countdown");
    { uint32_t j; for (j = 0u; j < 100u; j++) { do_boundary(); } }
    CK(drive_in() && !am_disk_swap_busy(&g_swap), "T-SEQ (2c): ... and the insert follows at +N");

    /* d. a zeroed unit refuses to arm: printed, the drive left empty, not armed */
    setup(0u);   /* unit left zeroed: the boot returned before wiring */
    gesture(); do_boundary();
    CK(out_is("\n[R0479] disk change requested: B.ADF\n[R0529] eject at field 1\n[R0529] swap interval refused - the drive is left EMPTY\n"), "T-SEQ (2d): an unwired unit refuses to arm: the line, no 'stays empty' line");
    CK(drive_empty() && !am_disk_swap_busy(&g_swap) && g_gov == 0u, "T-SEQ (2d): the drive is left empty, not armed, no re-anchor (the failure returns before it)");

    /* e. the insert at +N is refused: today's print, the drive stays empty, the countdown spent */
    setup(26u);
    gesture(); do_boundary();
    { uint32_t j; for (j = 1u; j < 26u; j++) { do_boundary(); } }
    g_inj_ins_refuse = 1; out_clear(); do_boundary();
    CK(out_is("[R0479] insert refused\n[R0529] the drive stays EMPTY\n"), "T-SEQ (2e): the insert refused at +N prints today's line and the 'stays EMPTY' line");
    CK(drive_empty() && !am_disk_swap_busy(&g_swap) && g_gov == 1u, "T-SEQ (2e): the drive stays empty, the countdown is spent, no further re-anchor");
    { uint32_t j; int quiet = 1; for (j = 0u; j < 60u; j++) { out_clear(); do_boundary(); quiet &= (g_outn == 0u) && drive_empty(); }
      CK(quiet, "T-SEQ (2e): nothing more happens at later boundaries"); }
    out_clear(); gesture(); do_boundary();
    CK(am_disk_swap_busy(&g_swap) && out_has("[R0529] the drive stays empty for 26 fields: "), "T-SEQ (2e): the next gesture recovers");
    group_end("T-SEQ (2) the five outcomes of D5: eject refused, sectors outstanding, failed load, arm refused, insert refused");
}

/* ================================================================== (3) the gesture in the interval */
static void t_refusal(void)
{
    static const uint32_t ns[] = { 26u, 27u, 60u, 100u, 120u };
    uint32_t ni;
    int all = 1;
    group_begin();
    for (ni = 0u; ni < sizeof ns / sizeof ns[0]; ni++) {
        uint32_t n = ns[ni], js[3], jj;
        js[0] = 1u; js[1] = n / 2u; js[2] = n - 1u;
        for (jj = 0u; jj < 3u; jj++) {
            uint32_t j = js[jj], F, i, cur_before, swaps_before, ejects_before, due;
            char want[400];
            int ok = 1;
            setup(n);
            gesture(); do_boundary();
            F = g_b; due = F + n;
            for (i = 1u; i < j; i++) { do_boundary(); }
            cur_before = g_sel.current; swaps_before = g_d8_window_swaps; ejects_before = g_n_eject_calls;
            out_clear(); gesture(); do_boundary();                       /* the gesture at boundary F + j */
            (void)snprintf(want, sizeof want, "\n[R0529] disk change NOT taken at field %u: the drive is empty until field %u; requested C.ADF\n", (unsigned)(F + j), (unsigned)due);
            ok &= out_is(want);
            ok &= (g_n_eject_calls == ejects_before);                    /* no am_disk_io_eject call */
            ok &= (g_sel.current == cur_before) && (cur_before == 1u);   /* the catalogue index restored to the incoming diskette */
            ok &= (g_d8_window_swaps == swaps_before);                   /* not counted as a swap */
            ok &= drive_empty() && am_disk_swap_busy(&g_swap) && (am_disk_swap_due_field(&g_swap) == due) && (g_gov == 1u);
            for (i = j + 1u; i < n; i++) { do_boundary(); ok &= drive_empty() && am_disk_swap_busy(&g_swap); }
            out_clear(); do_boundary();                                  /* the insert is still at exactly F + N */
            ok &= (g_b == due) && drive_in() && !am_disk_swap_busy(&g_swap) && out_has("[R0529] insert at field ");
            ok &= (g_sel.current == 1u);
            out_clear();
            for (i = 0u; i < 150u; i++) { do_boundary(); }               /* no swap follows from the consumed gesture */
            ok &= (g_outn == 0u) && drive_in() && (g_n_eject_calls == ejects_before);
            /* ... and the next gesture swaps from the incoming diskette, to C: the index was not skipped */
            gesture(); do_boundary();
            ok &= out_has("disk change requested: C.ADF");
            if (!ok) { all = 0; PR("  [FAIL] T-SEQ (3): N = %u, gesture at j = %u\n", (unsigned)n, (unsigned)j); }
        }
        {   /* at j = N the insert comes first and the gesture is taken as a new swap */
            uint32_t F, i;
            char want[500];
            int ok = 1;
            setup(n);
            gesture(); do_boundary();
            F = g_b;
            for (i = 1u; i < n; i++) { do_boundary(); }
            out_clear(); gesture(); do_boundary();                       /* the boundary F + N: the countdown first, then the gesture */
            ok &= (g_b == F + n);
            (void)snprintf(want, sizeof want,
                           "[R0529] insert at field %u: B.ADF (%u fields empty) insert_us=%u\n[R0479] inserted: B.ADF - DSKCHANGE stays low until the guest steps the heads (Table 8-5)\n"
                           "\n[R0479] disk change requested: C.ADF\n[R0529] eject at field %u\n[R0529] the drive stays empty for %u fields: C.ADF is inserted at field %u\n",
                           (unsigned)(F + n), (unsigned)n, (unsigned)g_insert_cost, (unsigned)(F + n), (unsigned)n, (unsigned)(F + 2u * n));
            ok &= out_is(want);
            ok &= drive_empty() && am_disk_swap_busy(&g_swap) && (g_n_eject_calls == 2u) && (g_d8_window_swaps == 2u);
            if (!ok) { all = 0; PR("  [FAIL] T-SEQ (3) j = N: N = %u\n", (unsigned)n); }
        }
    }
    CK(all, "T-SEQ (3): a gesture at j = 1, N/2 and N-1 of the interval is refused with the line, no eject call, the index restored, no window count, the insert still at exactly F+N, no swap from the consumed gesture; at j = N the insert comes first and the gesture is a new swap");
    group_end("T-SEQ (3) the gesture in the interval is refused, not queued (D6), and at the due boundary is a new swap (D4)");
}

/* ================================================================== (4) /KBRST in the interval */
static void t_kbrst(void)
{
    static const uint32_t ns[] = { 26u, 27u, 60u, 100u, 120u };
    uint32_t ni, jj;
    int all = 1;
    group_begin();
    for (ni = 0u; ni < sizeof ns / sizeof ns[0]; ni++) {
        uint32_t n = ns[ni], js[3];
        js[0] = 1u; js[1] = n / 2u; js[2] = n - 1u;
        for (jj = 0u; jj < 3u; jj++) {
            uint32_t j = js[jj], F, i, fields_before;
            int ok = 1;
            setup(n);
            gesture(); do_boundary();
            F = g_b;
            for (i = 1u; i < j; i++) { do_boundary(); }
            fields_before = am_disk_swap_fields(&g_swap);
            ok &= (g_machine.timing.frame == F + j - 1u);
            ok &= (am_machine_reset(&g_machine) == AM_OK);               /* the real /KBRST path's machine reset */
            ok &= (g_machine.timing.frame == 0u);                        /* the machine's frame rewinds ... */
            ok &= (am_disk_swap_fields(&g_swap) == fields_before);       /* ... the unit's count does not */
            ok &= drive_empty() && (g_machine.drive.chng == 1u) && am_disk_swap_busy(&g_swap);   /* a reset ejects nothing and inserts nothing */
            for (i = j; i <= n; i++) { do_boundary(); if (i < n) { ok &= drive_empty(); } }   /* the boundaries F+j .. F+N: the last one inserts */
            ok &= (g_b == F + n) && drive_in() && !am_disk_swap_busy(&g_swap);   /* the insert is still at exactly F + N */
            ok &= (g_disk_io.lent == NULL);
            if (!ok) { all = 0; PR("  [FAIL] T-SEQ (4): N = %u, /KBRST at j = %u\n", (unsigned)n, (unsigned)j); }
        }
    }
    CK(all, "T-SEQ (4): a /KBRST (real am_machine_reset) at j = 1, N/2 and N-1: the machine's frame rewinds, the unit's count does not, the drive stays empty with CHNG latched, the insert is still at exactly F+N");
    group_end("T-SEQ (4) /KBRST in the interval: the countdown continues (D7)");
}

/* ================================================================== (5) nothing is written while empty; the lend across fields */
static void t_empty_writes(void)
{
    static const uint32_t ns[] = { 26u, 100u, 120u };
    uint32_t ni;
    int all = 1;
    group_begin();
    for (ni = 0u; ni < sizeof ns / sizeof ns[0]; ni++) {
        uint32_t n = ns[ni], i, w0, seq0, F;
        uint64_t mirror0;
        static uint8_t a_committed[AM_DISK_MEDIUM_BYTES];
        int ok = 1;
        setup(n);
        commit(100u, 3u); commit(101u, 5u); do_boundary(); do_boundary();         /* the guest's commits reach A's file before the gesture */
        memcpy(a_committed, g_disk_medium.bytes, AM_DISK_MEDIUM_BYTES);
        ok &= (memcmp(card.file[0], a_committed, AM_DISK_MEDIUM_BYTES) == 0);
        gesture(); do_boundary();
        F = g_b;
        w0 = card.nwrites; seq0 = g_disk_io.pub_seq; mirror0 = fnv(g_disk_io.mirror, AM_DISK_MEDIUM_BYTES);
        /* the load left card_seq == pub_seq and retry == 0 (I3), and the buffer is lent */
        ok &= (g_disk_io.card_seq == g_disk_io.pub_seq) && (g_disk_io.retry == 0u) && (g_disk_io.lent == g_disk_medium.bytes);
        for (i = 1u; i < n; i++) {                                                 /* the power cut at ANY boundary of the interval */
            do_boundary();
            ok &= (card.nwrites == w0);                                            /* G9: nothing is written to any file */
            ok &= (memcmp(card.file[1], card.pristine[1], AM_DISK_MEDIUM_BYTES) == 0);   /* the incoming file equals its source */
            ok &= (memcmp(card.file[0], a_committed, AM_DISK_MEDIUM_BYTES) == 0);        /* the outgoing file holds every committed sector */
            ok &= (g_disk_io.lent == g_disk_medium.bytes);                         /* I1: lent <=> no diskette in */
            ok &= (g_disk_io.pub_seq == seq0) && (fnv(g_disk_io.mirror, AM_DISK_MEDIUM_BYTES) == mirror0);   /* I2: while lent only the frame is published */
            ok &= (g_disk_io.retry == 0u) && (g_disk_io.pub_frame == g_machine.timing.frame);
        }
        do_boundary();                                                             /* the insert */
        ok &= (g_b == F + n) && drive_in() && (g_disk_io.lent == NULL) && (g_disk_io.retry == 0u) && (card.nwrites == w0);
        ok &= (memcmp(card.file[1], card.pristine[1], AM_DISK_MEDIUM_BYTES) == 0);
        if (!ok) { all = 0; PR("  [FAIL] T-SEQ (5): N = %u\n", (unsigned)n); }
    }
    CK(all, "T-SEQ (5): at every boundary of the interval the card's write log is empty since the eject's persist, the incoming file equals its source, the outgoing file holds every committed sector, the buffer is lent, pub_seq and the mirror do not move, and at the insert the lend ends");
    group_end("T-SEQ (5) nothing is written while the drive is empty (G9), and the lend spans the fields (I1, I2, I3, I6)");
}

/* ================================================================== (6) persistence resumes */
static void t_resume(void)
{
    uint32_t n = 100u, F, i, c1, nb;
    int ok = 1;
    static const uint32_t s1 = 12u, s2 = 13u, s3 = 700u;
    group_begin();
    setup(n);
    gesture(); do_boundary();
    F = g_b;
    for (i = 1u; i < n / 3u; i++) { do_boundary(); }
    CK(am_machine_reset(&g_machine) == AM_OK, "T-SEQ (6): /KBRST in the interval");     /* the machine's frame rewinds: the cadence must follow the published frame */
    for (i = n / 3u; i <= n; i++) { do_boundary(); }
    CK(g_b == F + n && drive_in() && g_disk_io.lent == NULL, "T-SEQ (6): the insert is at F+N after the reset");
    /* a commit after the insert reaches the INCOMING file's LBAs: G2, G5-G7 by the A2 rules */
    commit(s1, 7u); commit(s2, 9u);
    do_boundary();
    ok = (memcmp(&card.file[1][s1 * SECT], &g_disk_medium.bytes[s1 * SECT], 2u * SECT) == 0) && (card.cur == 1);
    CK(ok, "T-SEQ (6): a commit played after the insert is written to the incoming file in the same field");
    /* the retry cadence keys on the published frame, not on the swap's count: fail the card, commit, heal, count the boundaries
     * until the sector is written - it must be the one at which the machine's frame is a multiple of 50 */
    card.fail_all = 1; commit(s3, 11u); do_boundary();
    CK(am_disk_io_retry_pending(&g_disk_io), "T-SEQ (6): a failed run after the insert is pending");
    card.fail_all = 0;
    nb = 0u; c1 = 0u;
    for (i = 0u; i < 120u; i++) {
        uint32_t frame_next = g_machine.timing.frame + 1u;
        do_boundary(); nb++;
        if (memcmp(&card.file[1][s3 * SECT], &g_disk_medium.bytes[s3 * SECT], SECT) == 0) { c1 = (frame_next % 50u == 0u) ? 1u : 0u; break; }
    }
    CK(c1 == 1u, "T-SEQ (6): the retry is written at the boundary whose published frame is a multiple of 50 (the cadence is the machine's frame, rewound by /KBRST in the interval, not the swap's count)");
    CK(am_disk_swap_fields(&g_swap) != g_machine.timing.frame, "T-SEQ (6): the unit's count and the machine's frame differ after the /KBRST, so the cadence's input is told apart");
    group_end("T-SEQ (6) persistence resumes after the insert by the A2 rules, and the retry cadence keys on the published frame across a /KBRST in the interval");
}

int main(void)
{
    (void)g_medium;   /* the harness header's own fixture, unused here */
    PR("=== R0529 T-SEQ: the board's own swap driver text, the real machine and a fake card (ADR-0071 D1, D3-D7, D9) ===\n");
    t_timing();
    t_outcomes();
    t_refusal();
    t_kbrst();
    t_empty_writes();
    t_resume();
    PR("%s: %d checks, %d failed\n", g_failures == 0 ? "[PASS] R0529 T-SEQ" : "[FAIL] R0529 T-SEQ", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
