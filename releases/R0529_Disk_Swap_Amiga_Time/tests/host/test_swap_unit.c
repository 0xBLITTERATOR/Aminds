/*
 * test_swap_unit.c - R0529 T-U (ADR-0071 D2, D11; specs/swap_interval.md Sec 2 and 6): the countdown unit
 * am_disk_swap against ABSOLUTE expectations. Invariants U1-U6 of Sec 2.5, and the floor as the LARGER of its
 * two bounds, tied to the machine's own constants (the tie the unit's header cannot make, Sec 2.2).
 *
 * The unit under test is src/hal/am_disk_swap.c, linked as its own object. No machine, no card, no ROM: the
 * unit calls nothing, so nothing is faked.
 *
 * Checks print only on failure; each group prints one line.
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "aminds/am_disk_swap.h"
#include "aminds/am_drive.h"     /* AM_DRIVE_WORD_CCK: the drive's word time, for the transfer bound */
#include "aminds/am_timing.h"    /* AM_TIMING_CCK_PER_FRAME_PAL: the machine's field */

static int g_checks, g_failures, g_group_fail;
static void ck(int cond, const char *msg)
{
    g_checks++;
    if (!cond) { g_failures++; g_group_fail++; printf("  [FAIL] %s\n", msg); }
}
#define CK(c, m) ck((c) ? 1 : 0, m)
static void group_begin(void) { g_group_fail = 0; }
static void group_end(const char *name)
{
    if (g_group_fail == 0) { printf("  [PASS] %s\n", name); }
    else                   { printf("  [FAIL] %s: %d check(s) failed\n", name, g_group_fail); }
}

static const char *const NAME_A = "A.ADF";
static const char *const NAME_B = "B.ADF";

/* ---- the floor: two bounds, the larger ---- */
static void t_floor(void)
{
    am_disk_swap_t sw;
    const uint32_t cck_max = 16383u * (uint32_t)AM_DRIVE_WORD_CCK;   /* DSKLEN's 14-bit length field: AHRM node0192, Table 8-6 */
    uint32_t write_bound = (cck_max + (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL - 1u) / (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL;
    uint32_t poll_bound = (uint32_t)AM_DISK_SWAP_POLL_FIELDS + 1u;

    group_begin();
    CK(AM_DISK_SWAP_POLL_FIELDS == 25u, "T-U floor: the idle poll of DF0 measured on the model is 25 fields");
    CK(AM_DISK_SWAP_FLOOR_FIELDS == 26u, "T-U floor: the floor is 26");
    CK(AM_DISK_SWAP_INTERVAL_FIELDS == 100u, "T-U floor: the interval is Francesco's 100 (C-SW1)");
    /* C4: the transfer bound is computed here from the machine's own headers, not typed */
    CK(cck_max == 1834896u, "T-U floor: the longest DMA write is 16,383 words x 112 cck = 1,834,896 colour clocks");
    CK(AM_TIMING_CCK_PER_FRAME_PAL == 70824u, "T-U floor: the machine's PAL field is 70,824 colour clocks");
    CK(write_bound == 26u, "T-U floor: ceil(1,834,896 / 70,824) = ceil(25.91) = 26 fields");
    CK((uint32_t)AM_DISK_SWAP_WRITE_FIELDS == write_bound, "T-U floor C4: AM_DISK_SWAP_WRITE_FIELDS equals the bound computed from AM_DRIVE_WORD_CCK and AM_TIMING_CCK_PER_FRAME_PAL");
    CK((uint32_t)AM_DISK_SWAP_FLOOR_FIELDS == (poll_bound > write_bound ? poll_bound : write_bound),
       "T-U floor C4: the floor is the MAXIMUM of the poll bound (poll + 1) and the transfer bound");
    /* the margin that D2(b)(ii) states: 26 fields cover the transfer with 6,528 colour clocks to spare */
    CK((uint32_t)AM_DISK_SWAP_WRITE_FIELDS * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL - cck_max == 6528u,
       "T-U floor: 26 fields cover the longest transfer with 6,528 colour clocks to spare");
    CK(am_disk_swap_init(&sw, AM_DISK_SWAP_FLOOR_FIELDS - 1u) == AM_DISK_SWAP_ERR_FLOOR, "T-U floor: 25 is refused");
    CK(am_disk_swap_interval(&sw) == 0u, "T-U floor: after a refused init the interval reads 0");
    CK(am_disk_swap_begin(&sw, NAME_A) == AM_DISK_SWAP_ERR_FLOOR, "T-U floor: after a refused init the unit refuses to arm");
    CK(am_disk_swap_init(&sw, 0u) == AM_DISK_SWAP_ERR_FLOOR, "T-U floor: 0 is refused");
    CK(am_disk_swap_init(&sw, 26u) == AM_DISK_SWAP_OK && am_disk_swap_interval(&sw) == 26u, "T-U floor: 26 is accepted and read back");
    CK(am_disk_swap_init(&sw, 100u) == AM_DISK_SWAP_OK && am_disk_swap_interval(&sw) == 100u, "T-U floor: 100 is accepted and read back");
    CK(am_disk_swap_init(&sw, 120u) == AM_DISK_SWAP_OK && am_disk_swap_interval(&sw) == 120u, "T-U floor: 120 is accepted and read back");
    CK(am_disk_swap_init(NULL, 100u) == AM_DISK_SWAP_ERR_ARG, "T-U floor: init(NULL) is ARG");
    CK(am_disk_swap_interval(NULL) == 0u, "T-U floor: interval(NULL) reads 0");
    group_end("T-U1 the floor is 26, the larger of the poll bound and the transfer bound, tied to the machine's own constants (U4, C4)");
}

/* ---- U1-U3: the countdown is exact, for every N from 26 to 120 ---- */
static void t_countdown(void)
{
    uint32_t n, pre, k;
    int all = 1;

    group_begin();
    for (n = 26u; n <= 120u; n++) {
        for (pre = 0u; pre < 4u; pre++) {                 /* the gesture's boundary F = pre, pre + 1 idle boundaries first */
            am_disk_swap_t sw;
            const char *out = NULL;
            uint32_t F;
            int ok = 1;
            ok &= (am_disk_swap_init(&sw, n) == AM_DISK_SWAP_OK);
            for (k = 0u; k < pre * 7u; k++) { ok &= (am_disk_swap_boundary(&sw, &out) == AM_DISK_SWAP_IDLE); }
            F = am_disk_swap_fields(&sw);
            ok &= (F == pre * 7u);                          /* U2: one boundary, one count */
            ok &= (am_disk_swap_busy(&sw) == 0) && (am_disk_swap_name(&sw) == NULL);
            ok &= (am_disk_swap_begin(&sw, NAME_B) == AM_DISK_SWAP_OK);
            ok &= (am_disk_swap_busy(&sw) == 1) && (am_disk_swap_name(&sw) == NAME_B);   /* U1: pending <=> name != NULL */
            ok &= (am_disk_swap_due_field(&sw) == F + n);
            ok &= (am_disk_swap_fields(&sw) == F);          /* begin counts nothing */
            for (k = 1u; k < n; k++) {                      /* U3: exactly n - 1 WAITs */
                out = NULL;
                ok &= (am_disk_swap_boundary(&sw, &out) == AM_DISK_SWAP_WAIT);
                ok &= (out == NULL);
                ok &= (am_disk_swap_busy(&sw) == 1);
                ok &= (am_disk_swap_fields(&sw) == F + k);
            }
            out = NULL;
            ok &= (am_disk_swap_boundary(&sw, &out) == AM_DISK_SWAP_DUE);   /* the n-th call */
            ok &= (out == NAME_B);
            ok &= (am_disk_swap_fields(&sw) == F + n);
            ok &= (am_disk_swap_fields(&sw) == am_disk_swap_due_field(&sw));
            ok &= (am_disk_swap_busy(&sw) == 0) && (am_disk_swap_name(&sw) == NULL);
            out = NULL;
            ok &= (am_disk_swap_boundary(&sw, &out) == AM_DISK_SWAP_IDLE);  /* the call after that */
            ok &= (out == NULL) && (am_disk_swap_fields(&sw) == F + n + 1u);
            if (!ok) { all = 0; printf("  [FAIL] T-U countdown: N = %u, gesture after %u idle boundaries\n", (unsigned)n, (unsigned)(pre * 7u)); }
        }
    }
    CK(all, "T-U countdown: begin at F, then N - 1 WAIT, DUE on the N-th call with fields == F + N == due_field, IDLE after (N = 26..120, four phases)");
    group_end("T-U2 the countdown is exact for every N from 26 to 120 (U1, U2, U3)");
}

/* ---- begin, busy, name_out, NULLs ---- */
static void t_edges(void)
{
    am_disk_swap_t sw;
    const char *out = NULL;

    group_begin();
    CK(am_disk_swap_init(&sw, 26u) == AM_DISK_SWAP_OK, "T-U edges: wired at 26");
    CK(am_disk_swap_begin(&sw, NAME_A) == AM_DISK_SWAP_OK, "T-U edges: armed");
    {   /* a second begin while pending: BUSY, the unit unchanged */
        am_disk_swap_t before = sw;
        CK(am_disk_swap_begin(&sw, NAME_B) == AM_DISK_SWAP_ERR_BUSY, "T-U edges: begin while pending is BUSY");
        CK(memcmp(&before, &sw, sizeof sw) == 0, "T-U edges: a refused begin leaves the unit unchanged");
        CK(am_disk_swap_begin(&sw, NULL) == AM_DISK_SWAP_ERR_ARG, "T-U edges: begin(name NULL) is ARG, even while pending");
        CK(memcmp(&before, &sw, sizeof sw) == 0, "T-U edges: ... and leaves the unit unchanged");
    }
    CK(am_disk_swap_begin(NULL, NAME_A) == AM_DISK_SWAP_ERR_ARG, "T-U edges: begin(NULL unit) is ARG");
    {   /* name_out == NULL: the countdown still ends and the unit clears */
        uint32_t k;
        for (k = 1u; k < 26u; k++) { CK(am_disk_swap_boundary(&sw, NULL) == AM_DISK_SWAP_WAIT, "T-U edges: WAIT with name_out NULL"); }
        CK(am_disk_swap_boundary(&sw, NULL) == AM_DISK_SWAP_DUE, "T-U edges: DUE with name_out NULL");
        CK(am_disk_swap_busy(&sw) == 0 && am_disk_swap_name(&sw) == NULL, "T-U edges: not pending after DUE with name_out NULL");
    }
    CK(am_disk_swap_boundary(NULL, &out) == AM_DISK_SWAP_IDLE && out == NULL, "T-U edges: boundary(NULL unit) is IDLE and writes nothing");
    CK(am_disk_swap_busy(NULL) == 0 && am_disk_swap_fields(NULL) == 0u && am_disk_swap_due_field(NULL) == 0u && am_disk_swap_name(NULL) == NULL,
       "T-U edges: the readers of a NULL unit return 0 or NULL");
    /* the unit can be armed again after a DUE (a second swap) */
    CK(am_disk_swap_begin(&sw, NAME_B) == AM_DISK_SWAP_OK && am_disk_swap_due_field(&sw) == am_disk_swap_fields(&sw) + 26u, "T-U edges: a second swap arms after the first ended");
    group_end("T-U3 busy, begin and the NULL cases leave the unit as the specification says");
}

/* ---- U5: a zeroed unit is safe ---- */
static void t_zeroed(void)
{
    am_disk_swap_t z;
    const char *out = NULL;
    uint32_t k;

    group_begin();
    memset(&z, 0, sizeof z);
    CK(am_disk_swap_busy(&z) == 0, "T-U5: busy 0 on a zeroed unit");
    CK(am_disk_swap_interval(&z) == 0u, "T-U5: interval 0");
    CK(am_disk_swap_begin(&z, NAME_A) == AM_DISK_SWAP_ERR_FLOOR, "T-U5: begin on a zeroed unit is the floor's refusal (an unwired unit never arms)");
    CK(am_disk_swap_busy(&z) == 0 && am_disk_swap_name(&z) == NULL, "T-U5: ... and nothing is pending");
    for (k = 1u; k <= 5u; k++) {
        CK(am_disk_swap_boundary(&z, &out) == AM_DISK_SWAP_IDLE && out == NULL, "T-U5: boundary on a zeroed unit is IDLE");
        CK(am_disk_swap_fields(&z) == k, "T-U5: ... and fields moves by one");
    }
    group_end("T-U4 a zeroed unit is safe in every function (U5)");
}

/* ---- U6: wrap ---- */
static void t_wrap(void)
{
    uint32_t n, d;
    int all = 1;

    group_begin();
    for (n = 26u; n <= 120u; n += 17u) {
        for (d = 0u; d <= n + 2u; d += 1u) {
            am_disk_swap_t sw;
            const char *out = NULL;
            uint32_t k, F;
            int ok = 1;
            ok &= (am_disk_swap_init(&sw, n) == AM_DISK_SWAP_OK);
            sw.fields = 0xFFFFFFFFu - d;                    /* within n + 2 of 2^32: the white-box setup of the count */
            F = sw.fields;
            ok &= (am_disk_swap_begin(&sw, NAME_A) == AM_DISK_SWAP_OK);
            ok &= (am_disk_swap_due_field(&sw) == (uint32_t)(F + n));     /* due_field wraps with fields */
            for (k = 1u; k < n; k++) { ok &= (am_disk_swap_boundary(&sw, &out) == AM_DISK_SWAP_WAIT); }
            ok &= (am_disk_swap_boundary(&sw, &out) == AM_DISK_SWAP_DUE);  /* exact even across the wrap: it counts `elapsed`, not an absolute field */
            ok &= (am_disk_swap_fields(&sw) == (uint32_t)(F + n)) && (am_disk_swap_fields(&sw) == am_disk_swap_due_field(&sw));
            ok &= (am_disk_swap_boundary(&sw, &out) == AM_DISK_SWAP_IDLE);
            if (!ok) { all = 0; printf("  [FAIL] T-U6 wrap: N = %u, fields %u from 2^32\n", (unsigned)n, (unsigned)d); }
        }
    }
    CK(all, "T-U6: with fields within N of 2^32 the countdown is exact and due_field wraps with fields");
    group_end("T-U5 the count wraps and the countdown does not care (U6)");
}

/* ---- U4: the header's compile-time assertions exist: restated here against the macros, at run time too ---- */
static void t_asserts(void)
{
    group_begin();
    CK(AM_DISK_SWAP_INTERVAL_FIELDS >= AM_DISK_SWAP_FLOOR_FIELDS, "T-U4: INTERVAL >= FLOOR");
    CK(AM_DISK_SWAP_FLOOR_FIELDS >= AM_DISK_SWAP_POLL_FIELDS + 1u, "T-U4: FLOOR >= POLL + 1");
    CK(AM_DISK_SWAP_FLOOR_FIELDS >= AM_DISK_SWAP_WRITE_FIELDS, "T-U4: FLOOR >= WRITE");
    group_end("T-U6 the floor's three relations hold (U4; the header asserts them at compile time)");
}

int main(void)
{
    printf("=== R0529 T-U: the swap's countdown unit (ADR-0071 D2, D11) ===\n");
    t_floor();
    t_countdown();
    t_edges();
    t_zeroed();
    t_wrap();
    t_asserts();
    printf("%s: %d checks, %d failed\n", g_failures == 0 ? "[PASS] R0529 T-U" : "[FAIL] R0529 T-U", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
