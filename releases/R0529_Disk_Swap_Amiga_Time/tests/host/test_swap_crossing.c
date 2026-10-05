/*
 * test_swap_crossing.c - R0529 T-X (ADR-0071 D1, D2 (b), D8; specs/swap_interval.md Sec 6): THE MODEL, BY HASHES.
 * The drive left empty for N field boundaries does not let a write cross onto the next diskette, and today's
 * zero-time swap does - the instrument keeps reproducing the defect, or the "after" rows prove nothing.
 *
 * The cases are Gate 0's X1 (docs/gate0_scratch/x1_crossing.c, its generator and cases carried here with attribution)
 * as ABSOLUTE-EXPECTATION tests against the REAL drive and machine layer, over SYNTHETIC media (R0462's seed
 * pattern; salt 0x00 for the outgoing diskette A, 0x3C for the incoming B). The expectation is COMPUTED FROM THE
 * MEDIA, never read back from the code under test: per-sector class strings (a = A's own, b = B's own, G = the
 * guest's write) and the whole-image FNV-1a 32 of the image that class string implies, built here from the
 * pristine media; Gate 0's pinned values (logs/r0529_x1_crossing.log) are asserted equal to the computed ones, so
 * the generator and the log cannot drift apart. No ROM and no ADF is read; nothing is written outside memory.
 *
 *   T-X1  today's zero-time sequence crosses (S1a, S1b, S1c, S2, S3, and the control S0)
 *   T-X2  the empty interval: the same writes, B untouched, A "lost, never torn"; every N from 26 to 120 at phase 0;
 *         the eject at every word of one sector period (+16) at N = 26 and N = 100; the sense nibbles 7 E E 6 7;
 *         the buffered write played during the interval (lost) and after the insert (it lands on B, as on hardware)
 *   T-X3  /KBRST in the interval through the real am_machine_reset
 *   T-X4  the second floor: the longest DMA write (16,383 words) with the eject one word in, DSKBLK before the
 *         insert at N = 26, 27 and 100; and 25 fields are NOT enough (the transfer bound is real)
 *   T-X5  the write that runs across the insert (R-SW-INSERT-WRITE, D8): characterised, with and without the
 *         guest sampling first
 *
 * The sweeps run in four forked shards (each case builds its own machine, so they are independent).
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include "aminds/am_disk_swap.h"

/* R0462's harness prints "[PASS] seed_rotation ..." on every call (thousands here): swallow that one pass line, count it,
 * and let every other line (and every FAIL) through */
static unsigned long g_swallowed;   /* per process: only ever read in the process that swallowed */
static int r0529_hprintf(const char *fmt, ...)
{
    va_list ap;
    int n;
    if (strcmp(fmt, "  [PASS] %s\n") == 0) { g_swallowed++; return 0; }
    va_start(ap, fmt);
    n = vprintf(fmt, ap);
    va_end(ap);
    return n;
}
#define printf r0529_hprintf
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"
#undef printf

#define TRK_CYL 54u
#define SIDE    0u
#define S_FIRST 7u
#define NG      3u                         /* the guest's sectors 7, 8 and 9: the 3rd serves the write across the insert */
#define FIELD   ((uint32_t)AM_TIMING_CCK_PER_FRAME_PAL)
#define WORDS2  (2u * AM_DRIVE_SECTOR_WORDS)   /* 1,088: sectors 7 and 8, X1's write */
#define WORDS3  (NG * AM_DRIVE_SECTOR_WORDS)   /* 1,632 */
#define PRINT   (void)printf

static am_disk_medium_t med_a, med_b, med_g, ref_a, ref_b, ref_g;
static am_machine_t mh;                    /* helper machine for synthesising the guest's words */
static am_machine_t mx;                    /* the machine under test */
static uint16_t guest_words[WORDS3];

static uint32_t fnv32(const uint8_t *p, unsigned n)
{
    uint32_t h = 2166136261u;
    unsigned i;
    for (i = 0u; i < n; i++) { h = (h ^ p[i]) * 16777619u; }
    return h;
}
static uint8_t *sec(am_disk_medium_t *m, unsigned s)
{
    return &m->bytes[((2u * TRK_CYL + SIDE) * AM_DRIVE_SECTORS + s) * AM_DRIVE_SECTOR_BYTES];
}
static uint32_t image_hash(const am_disk_medium_t *m) { return fnv32(m->bytes, AM_DISK_MEDIUM_BYTES); }
static void salt_medium(am_disk_medium_t *m, uint8_t salt)
{
    unsigned i;
    seed_medium(m);
    for (i = 0u; i < AM_DISK_MEDIUM_BYTES; i++) { m->bytes[i] = (uint8_t)(m->bytes[i] ^ salt); }
}
static int is_g_sector(unsigned s) { return s >= S_FIRST && s < S_FIRST + NG; }

/* the class string of track 54 side 0: a, b, G or ? per sector */
static void classify(const am_disk_medium_t *m, char out[AM_DRIVE_SECTORS + 1u])
{
    unsigned s;
    am_disk_medium_t *mm = (am_disk_medium_t *)m;
    for (s = 0u; s < AM_DRIVE_SECTORS; s++) {
        uint32_t h = fnv32(sec(mm, s), AM_DRIVE_SECTOR_BYTES);
        char c = '?';
        if (is_g_sector(s) && h == fnv32(sec(&ref_g, s), AM_DRIVE_SECTOR_BYTES)) { c = 'G'; }
        else if (h == fnv32(sec(&ref_a, s), AM_DRIVE_SECTOR_BYTES)) { c = 'a'; }
        else if (h == fnv32(sec(&ref_b, s), AM_DRIVE_SECTOR_BYTES)) { c = 'b'; }
        out[s] = c;
    }
    out[AM_DRIVE_SECTORS] = '\0';
}
/* THE EXPECTED IMAGE implied by a class string over a base medium: the base with the 'G' sectors from the guest's data.
 * Everything but track 54 is the base's own (the outgoing's 'a' or the incoming's 'b' is the base itself). */
static uint32_t expected_hash(const am_disk_medium_t *base, const char *cls)
{
    static am_disk_medium_t tmp;
    unsigned s;
    memcpy(&tmp, base, sizeof tmp);
    for (s = 0u; s < AM_DRIVE_SECTORS; s++) {
        if (cls[s] == 'G') { memcpy(sec(&tmp, s), sec(&ref_g, s), AM_DRIVE_SECTOR_BYTES); }
    }
    return image_hash(&tmp);
}

/* the guest's three sectors' MFM, synthesised by the drive's own encoder from a medium whose sectors 7..9 carry the guest's data */
static void make_guest_words(void)
{
    unsigned i, k;
    unsigned gap = AM_DRIVE_TRACK_WORDS_PAL - AM_DRIVE_SECTORS * AM_DRIVE_SECTOR_WORDS;
    memcpy(&med_g, &ref_a, sizeof(med_g));
    for (k = 0u; k < NG; k++) {
        for (i = 0u; i < AM_DRIVE_SECTOR_BYTES; i++) {
            sec(&med_g, S_FIRST + k)[i] = (uint8_t)((k == 0u ? 0x5Au : k == 1u ? 0xA5u : 0x3Cu) ^ (uint8_t)(i * (k == 0u ? 3u : k == 1u ? 7u : 11u)));
        }
    }
    memcpy(&ref_g, &med_g, sizeof(ref_g));
    (void)compose(&mh, &am_machine_profile_a500_pal);
    (void)am_machine_disk_insert(&mh, &med_g);
    seek(&mh, TRK_CYL, SIDE);
    for (i = 0u; i < WORDS3; i++) { guest_words[i] = mh.drive.trk[gap + S_FIRST * AM_DRIVE_SECTOR_WORDS + i]; }
}

static void fresh(void)
{
    unsigned i;
    memcpy(&med_a, &ref_a, sizeof(med_a));
    memcpy(&med_b, &ref_b, sizeof(med_b));
    (void)compose(&mx, &am_machine_profile_a500_pal);
    (void)am_machine_disk_insert(&mx, &med_a);
    seek(&mx, TRK_CYL, SIDE);
    for (i = 0u; i < WORDS3; i++) { (void)am_memory_storage_write16(&mx.memory, READ_BUFFER + i * 2u, guest_words[i]); }
}
static void arm_write_n(unsigned words)
{
    unsigned gap = AM_DRIVE_TRACK_WORDS_PAL - AM_DRIVE_SECTORS * AM_DRIVE_SECTOR_WORDS;
    arm_dma(&mx, READ_BUFFER, (uint16_t)words, 1);
    seed_rotation(&mx, (uint16_t)(gap + S_FIRST * AM_DRIVE_SECTOR_WORDS));
}
static void arm_write(void) { arm_write_n(WORDS2); }

/* runs until DSKBLK, counting colour clocks in *since; returns 1 if it was raised within the budget */
static int run_to_dskblk(uint64_t *since, uint64_t budget)
{
    uint64_t spent = 0u;
    while (spent < budget) {
        if ((mx.chipset.intreq & INT_DSKBLK) != 0u) { *since += spent; return 1; }
        (void)elapse(&mx, 1u);
        spent++;
    }
    *since += spent;
    return (mx.chipset.intreq & INT_DSKBLK) != 0u;
}
/* elapse up to a total of `total` colour clocks since the eject (a no-op if already past) */
static void elapse_until(uint64_t *since, uint64_t total)
{
    while (*since < total) {
        uint64_t d = total - *since;
        if (d > 1000000u) { d = 1000000u; }
        (void)elapse(&mx, (uint32_t)d);
        *since += d;
    }
}

/* ---------------------------------------------------------------- the result of one case */
typedef struct { char a[AM_DRIVE_SECTORS + 1u], b[AM_DRIVE_SECTORS + 1u]; uint32_t ha, hb; int dskblk; uint64_t dskblk_since; } res_t;
static void collect(res_t *r)
{
    classify(&med_a, r->a); classify(&med_b, r->b);
    r->ha = image_hash(&med_a); r->hb = image_hash(&med_b);
}

/* ---------------------------------------------------------------- the pinned values of Gate 0's log (logs/r0529_x1_crossing.log) */
#define PIN_A_UNTOUCHED  0xe5679ac5u
#define PIN_B_UNTOUCHED  0x67554845u
#define PIN_A_CONTROL    0x8d4ec945u
#define PIN_S1A_B        0x0328cf45u
#define PIN_S1B_A        0x910024c5u
#define PIN_S1C_B        0xdcf4e145u

static int g_bad;                          /* failures in this process's current shard */
static void bad(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    PRINT("  [FAIL] ");
    (void)vprintf(fmt, ap);
    PRINT("\n");
    va_end(ap);
    g_bad++;
}
static void expect(const char *what, const res_t *r, const char *ea, const char *eb)
{
    /* the class strings, and the whole-image hashes computed from the media for those class strings */
    if (strcmp(r->a, ea) != 0) { bad("%s: A is %s, expected %s", what, r->a, ea); }
    if (strcmp(r->b, eb) != 0) { bad("%s: B is %s, expected %s", what, r->b, eb); }
    if (r->ha != expected_hash(&ref_a, ea)) { bad("%s: A's image hash %08x differs from the one its class string implies (%08x)", what, (unsigned)r->ha, (unsigned)expected_hash(&ref_a, ea)); }
    if (r->hb != expected_hash(&ref_b, eb)) { bad("%s: B's image hash %08x differs from the one its class string implies (%08x)", what, (unsigned)r->hb, (unsigned)expected_hash(&ref_b, eb)); }
}

/* ================================================================ T-X1: today's zero-time sequence */
static void zero_time_swap(void)
{
    (void)am_machine_disk_eject(&mx);          /* eject, [write-back, load: no machine time], insert */
    (void)am_machine_disk_insert(&mx, &med_b);
}
static void finish(uint64_t words)
{
    (void)run_until_dskblk(&mx, (words + 8u) * AM_DRIVE_WORD_CCK);
    (void)elapse(&mx, 4u * AM_DRIVE_WORD_CCK);
}
static int t_x1(void)
{
    static const unsigned nwords[3] = { 1u, 700u, 100u };
    static const char *const label[3] = { "S1a eject 1 word in", "S1b eject 700 words in", "S1c eject 100 words in" };
    static const char *const ea[3] = { "aaaaaaaaaaa", "aaaaaaaGaaa", "aaaaaaaaaaa" };
    static const char *const eb[3] = { "bbbbbbbGGbb", "bbbbbbbbbbb", "bbbbbbbbGbb" };
    res_t r;
    unsigned k;
    g_bad = 0;
    /* the pinned values are the computed ones */
    if (expected_hash(&ref_a, "aaaaaaaaaaa") != PIN_A_UNTOUCHED) { bad("the generator's untouched A is not Gate 0's e5679ac5"); }
    if (expected_hash(&ref_b, "bbbbbbbbbbb") != PIN_B_UNTOUCHED) { bad("the generator's untouched B is not Gate 0's 67554845"); }
    if (expected_hash(&ref_a, "aaaaaaaGGaa") != PIN_A_CONTROL)   { bad("the generator's control write on A is not Gate 0's 8d4ec945"); }
    if (expected_hash(&ref_b, "bbbbbbbGGbb") != PIN_S1A_B)       { bad("the generator's S1a B is not Gate 0's 0328cf45"); }
    if (expected_hash(&ref_a, "aaaaaaaGaaa") != PIN_S1B_A)       { bad("the generator's S1b A is not Gate 0's 910024c5"); }
    if (expected_hash(&ref_b, "bbbbbbbbGbb") != PIN_S1C_B)       { bad("the generator's S1c B is not Gate 0's dcf4e145"); }
    fresh(); arm_write(); finish(WORDS2); collect(&r);
    expect("S0 control (no swap)", &r, "aaaaaaaGGaa", "bbbbbbbbbbb");
    for (k = 0u; k < 3u; k++) {
        fresh(); arm_write(); (void)elapse(&mx, nwords[k] * AM_DRIVE_WORD_CCK);
        zero_time_swap(); finish(WORDS2); collect(&r);
        expect(label[k], &r, ea[k], eb[k]);
    }
    fresh(); zero_time_swap(); arm_write(); finish(WORDS2); collect(&r);   /* S2: the swap at idle, the buffered track written after it */
    expect("S2 swap at idle then the buffered track", &r, "aaaaaaaaaaa", "bbbbbbbGGbb");
    fresh(); zero_time_swap(); (void)elapse(&mx, 5000u); collect(&r);      /* S3 */
    expect("S3 swap at idle, no write", &r, "aaaaaaaaaaa", "bbbbbbbbbbb");
    return g_bad;
}

/* ================================================================ T-X2: the empty interval */
enum { E_1W = 0, E_700, E_100, E_BUF, NE };
static const unsigned k_eject_words[3] = { 1u, 700u, 100u };
static const char *const k_ea[NE] = { "aaaaaaaaaaa", "aaaaaaaGaaa", "aaaaaaaaaaa", "aaaaaaaaaaa" };
static const char *const k_ename[NE] = { "eject 1 word in", "eject 700 words in", "eject 100 words in", "buffered write during the interval" };

/* one case: the write in flight at the eject (kinds 0..2, eject `words` into it; words overrides the kind's), or armed in the
 * interval (E_BUF), the drive empty for exactly N fields, B inserted, then the media classified */
static void run_empty(int kind, unsigned words, unsigned nfields, res_t *r)
{
    uint64_t since = 0u;
    int flag;
    fresh();
    if (kind == E_BUF) {
        (void)am_machine_disk_eject(&mx);
        elapse_until(&since, (uint64_t)(nfields / 2u) * FIELD);
        arm_write();
        flag = run_to_dskblk(&since, (uint64_t)(WORDS2 + 64u) * AM_DRIVE_WORD_CCK);
    } else {
        arm_write();
        (void)elapse(&mx, words * AM_DRIVE_WORD_CCK);
        (void)am_machine_disk_eject(&mx);
        flag = run_to_dskblk(&since, (uint64_t)(WORDS2 + 64u) * AM_DRIVE_WORD_CCK);
    }
    r->dskblk = flag;
    r->dskblk_since = since;
    elapse_until(&since, (uint64_t)nfields * FIELD);
    (void)am_machine_disk_insert(&mx, &med_b);          /* the insert, exactly N fields after the eject */
    (void)elapse(&mx, 4000u);
    collect(r);
}
static void check_empty(int kind, unsigned words, unsigned nfields)
{
    res_t r;
    char what[160];
    const char *ea;
    run_empty(kind, words, nfields, &r);
    (void)snprintf(what, sizeof what, "empty interval N=%u, %s (%u words)", nfields, k_ename[kind], words);
    ea = k_ea[kind];     /* A keeps the sectors wholly inside the run when the eject fell: 700 words in, sector 7; 1 and 100, none; the buffered write, none */
    expect(what, &r, ea, "bbbbbbbbbbb");
    if (!r.dskblk) { bad("%s: DSKBLK was not raised with the drive empty", what); }
    if (r.hb != PIN_B_UNTOUCHED) { bad("%s: B's hash %08x is not the untouched 67554845", what, (unsigned)r.hb); }
    if (strchr(r.a, '?') != NULL || strchr(r.b, '?') != NULL) { bad("%s: a sector is neither the guest's, A's nor B's: TORN (%s / %s)", what, r.a, r.b); }
}

/* sweep (i): job j -> (N, kind) over every N from 26 to 120 and the four kinds, at phase 0 */
#define NJ_I (95u * NE)
static void job_i(unsigned j)
{
    unsigned n = 26u + j / NE;
    int kind = (int)(j % NE);
    check_empty(kind, kind == E_BUF ? 0u : k_eject_words[kind], n);
}
/* sweep (ii): the eject at every word of one sector period and 16 more (1..560 words into the write), at N = 26 and N = 100.
 * The write is 1,088 words (sectors 7 and 8). Sector 7 ends 544 words in: A must hold sector 7 iff the eject fell after
 * its last word was stored; the transition is single and sharp; no sector is ever torn; B is never touched. */
#define NJ_II_K 560u
static volatile unsigned char *g_trans;     /* shared with the shards: [n_index * (NJ_II_K + 1) + k] = 1 if A held sector 7 (the guest's) */
static void job_ii(unsigned j)
{
    unsigned nf = (j & 1u) ? 100u : 26u;
    unsigned k = 1u + j / 2u;
    res_t r;
    char what[100];
    run_empty(E_1W, k, nf, &r);
    (void)snprintf(what, sizeof what, "eject %u words into the write, N=%u", k, nf);
    if (strchr(r.a, '?') != NULL) { bad("%s: A has a torn sector (%s)", what, r.a); }
    if (r.hb != PIN_B_UNTOUCHED) { bad("%s: B's hash %08x is not untouched", what, (unsigned)r.hb); }
    if (!r.dskblk) { bad("%s: DSKBLK not raised", what); }
    if (strcmp(r.a, "aaaaaaaaaaa") != 0 && strcmp(r.a, "aaaaaaaGaaa") != 0) { bad("%s: A is %s (only the sector wholly inside the run may differ)", what, r.a); }
    g_trans[((j & 1u) ? 1u : 0u) * (NJ_II_K + 1u) + k] = (unsigned char)(r.a[7] == 'G' ? 1 : 0);   /* the threshold is checked by the parent, below */
}
/* the sharp, single transition of sector 7: for each N, a (non-empty) run of "not committed" followed by "committed" and nothing else */
static int check_transition(void)
{
    unsigned nidx, k, first = 0u;
    int badn = 0;
    for (nidx = 0u; nidx < 2u; nidx++) {
        unsigned flips = 0u;
        first = 0u;
        for (k = 2u; k <= NJ_II_K; k++) {
            unsigned char p = g_trans[nidx * (NJ_II_K + 1u) + k - 1u], c = g_trans[nidx * (NJ_II_K + 1u) + k];
            if (p != c) { flips++; if (c == 1u && first == 0u) { first = k; } }
        }
        if (g_trans[nidx * (NJ_II_K + 1u) + 1u] != 0u || g_trans[nidx * (NJ_II_K + 1u) + NJ_II_K] != 1u || flips != 1u) {
            PRINT("  [FAIL] T-X2 (ii) N=%u: sector 7 is not committed exactly from one word on (flips %u, first %u)\n", nidx ? 100u : 26u, flips, first);
            badn++;
        } else if (first < 540u || first > 548u) {
            PRINT("  [FAIL] T-X2 (ii) N=%u: the threshold is %u words, outside 540..548 (sector 7 is 544 words)\n", nidx ? 100u : 26u, first);
            badn++;
        } else {
            PRINT("    T-X2 (ii) N=%u: sector 7 is committed from the eject at %u words into the write on (one sector is 544 words)\n", nidx ? 100u : 26u, first);
        }
    }
    return badn;
}

/* the sense nibbles: 7 in, E ejected (also after a step pulse), 6 inserted before a step, 7 after one step pulse */
static void job_sense(unsigned nf)
{
    unsigned n0, n1, n2, n3, n4;
    uint64_t since = 0u;
    fresh(); (void)elapse(&mx, 1000u); n0 = sense(&mx);
    (void)am_machine_disk_eject(&mx); (void)elapse(&mx, 1000u); since = 1000u; n1 = sense(&mx);
    elapse_until(&since, (uint64_t)(nf / 2u) * FIELD);
    df0_step(&mx, PRB_ON_SIDE0, 1); (void)elapse(&mx, 1000u); since += 1000u + 18u; n2 = sense(&mx);   /* a step with no diskette does not clear the latch */
    elapse_until(&since, (uint64_t)nf * FIELD - 2000u);
    n3 = sense(&mx);
    elapse_until(&since, (uint64_t)nf * FIELD);
    (void)am_machine_disk_insert(&mx, &med_b); (void)elapse(&mx, 1000u); n4 = sense(&mx);
    df0_step(&mx, PRB_ON_SIDE0, 1); (void)elapse(&mx, 1000u);
    if (n0 != 0x7u) { bad("sense N=%u: diskette in is %X, want 7", nf, n0); }
    if (n1 != 0xEu) { bad("sense N=%u: ejected is %X, want E", nf, n1); }
    if (n2 != 0xEu) { bad("sense N=%u: ejected, after a step pulse, is %X, want E (a step with no diskette does not clear CHNG)", nf, n2); }
    if (n3 != 0xEu) { bad("sense N=%u: ejected, late in the interval, is %X, want E", nf, n3); }
    if (n4 != 0x6u) { bad("sense N=%u: inserted before a step is %X, want 6", nf, n4); }
    if (sense(&mx) != 0x7u) { bad("sense N=%u: after one step pulse is %X, want 7", nf, sense(&mx)); }
}
/* the buffered write after the insert lands on B, as on hardware (characterisation: the model cannot prevent a guest that writes
 * stale buffers without sampling the change; X3 and T-ROM show the real guest sampling) */
static void job_after(unsigned nf)
{
    res_t r;
    uint64_t since = 0u;
    fresh();
    (void)am_machine_disk_eject(&mx);
    elapse_until(&since, (uint64_t)nf * FIELD);
    (void)am_machine_disk_insert(&mx, &med_b);
    arm_write(); finish(WORDS2); collect(&r);
    expect("the buffered write after the insert", &r, "aaaaaaaaaaa", "bbbbbbbGGbb");
}

/* ================================================================ T-X3: /KBRST in the interval */
static void job_kbrst(unsigned nf)
{
    res_t r;
    uint64_t since = 0u;
    fresh(); arm_write(); (void)elapse(&mx, 700u * AM_DRIVE_WORD_CCK);
    (void)am_machine_disk_eject(&mx);
    (void)run_to_dskblk(&since, (uint64_t)(WORDS2 + 64u) * AM_DRIVE_WORD_CCK);
    elapse_until(&since, (uint64_t)(nf / 2u) * FIELD);
    if (am_machine_reset(&mx) != AM_OK) { bad("/KBRST N=%u: am_machine_reset failed", nf); }
    if (mx.drive.medium != NULL || am_machine_medium_id(&mx) != 0u) { bad("/KBRST N=%u: the reset left a diskette in the drive (a reset ejects nothing and inserts nothing)", nf); }
    if (mx.drive.chng == 0u) { bad("/KBRST N=%u: CHNG is not latched after the reset", nf); }
    elapse_until(&since, (uint64_t)nf * FIELD);
    if (mx.drive.medium != NULL) { bad("/KBRST N=%u: a diskette appeared without an insert", nf); }
    (void)am_machine_disk_insert(&mx, &med_b);
    (void)elapse(&mx, 4000u);
    if (am_machine_medium_id(&mx) == 0u) { bad("/KBRST N=%u: the insert after the reset was not taken", nf); }
    collect(&r);
    expect("/KBRST in the interval", &r, "aaaaaaaGaaa", "bbbbbbbbbbb");
    if (r.hb != PIN_B_UNTOUCHED) { bad("/KBRST N=%u: B's hash %08x is not untouched", nf, (unsigned)r.hb); }
}

/* ================================================================ T-X4: the second floor, the longest transfer */
#define MAXW 16383u
static void job_longest(unsigned nf)
{
    res_t r;
    uint64_t since = 0u;
    int flag;
    fresh();
    arm_write_n(MAXW);
    (void)elapse(&mx, 1u * AM_DRIVE_WORD_CCK);
    (void)am_machine_disk_eject(&mx);
    flag = run_to_dskblk(&since, (uint64_t)(MAXW + 64u) * AM_DRIVE_WORD_CCK);
    if (!flag) { bad("longest N=%u: DSKBLK not raised within the transfer's own time", nf); return; }
    if (since >= (uint64_t)nf * FIELD) { bad("longest N=%u: DSKBLK was raised %llu cck after the eject, not before the insert at %llu cck", nf, (unsigned long long)since, (unsigned long long)nf * FIELD); }
    if (nf == 26u) {
        PRINT("  T-X4 margin: DSKBLK %llu cck after the eject; the insert at 26 fields = %llu cck; margin %llu cck (ADR-0071 D2(b)(ii) computes 6,528 before the one period at which DSKBLK fires)\n",
              (unsigned long long)since, (unsigned long long)(26u * FIELD), (unsigned long long)(26u * FIELD - since));
    }
    elapse_until(&since, (uint64_t)nf * FIELD);
    (void)am_machine_disk_insert(&mx, &med_b);
    (void)elapse(&mx, 4000u);
    collect(&r);
    expect("the longest write", &r, "aaaaaaaaaaa", "bbbbbbbbbbb");
    if (r.hb != PIN_B_UNTOUCHED) { bad("longest N=%u: B's hash %08x is not untouched", nf, (unsigned)r.hb); }
}
/* below the floor the bound is real: after 25 fields the longest transfer is still running */
static void job_longest_25(void)
{
    uint64_t since = 0u;
    int flag;
    fresh();
    arm_write_n(MAXW);
    (void)elapse(&mx, 1u * AM_DRIVE_WORD_CCK);
    (void)am_machine_disk_eject(&mx);
    elapse_until(&since, 25u * FIELD);
    flag = (mx.chipset.intreq & INT_DSKBLK) != 0u;
    if (flag) { bad("longest, 25 fields: DSKBLK is already raised - the transfer bound would not need 26 fields"); }
    (void)am_machine_disk_insert(&mx, &med_b);                 /* the insert at 25 fields: the write is still running */
    flag = run_to_dskblk(&since, (uint64_t)(MAXW + 64u) * AM_DRIVE_WORD_CCK);
    if (!flag) { bad("longest, 25 fields: DSKBLK never raised"); }
    if (since <= 25u * FIELD) { bad("longest, 25 fields: DSKBLK at %llu cck is not after 25 fields (%llu cck)", (unsigned long long)since, (unsigned long long)(25u * FIELD)); }
}

/* ================================================================ T-X5: the write that runs across the insert */
/* the sectors of the 1,632-word run that lie wholly inside the words stored from word index w0 on */
static void inside_set(unsigned w0, char out[AM_DRIVE_SECTORS + 1u])
{
    unsigned s;
    for (s = 0u; s < AM_DRIVE_SECTORS; s++) { out[s] = 'b'; }
    out[AM_DRIVE_SECTORS] = '\0';
    for (s = 0u; s < NG; s++) {
        unsigned start = s * AM_DRIVE_SECTOR_WORDS, end = start + AM_DRIVE_SECTOR_WORDS;
        if (start >= w0 && end <= WORDS3) { out[S_FIRST + s] = 'G'; }
    }
}
static void job_cross(unsigned nf, int sample_first)
{
    res_t r;
    uint64_t since = 0u;
    char lo[AM_DRIVE_SECTORS + 1u], hi[AM_DRIVE_SECTORS + 1u], want[AM_DRIVE_SECTORS + 1u];
    unsigned w0 = (FIELD + AM_DRIVE_WORD_CCK - 1u) / AM_DRIVE_WORD_CCK;     /* the first word stored after the insert, one field into the write */
    fresh();
    (void)am_machine_disk_eject(&mx);
    elapse_until(&since, (uint64_t)(nf - 1u) * FIELD);
    if (sample_first) {
        if (sense(&mx) != 0xEu) { bad("cross N=%u: the guest sampling first reads %X, want E", nf, sense(&mx)); }
    } else {
        arm_write_n(WORDS3);                            /* armed during the interval, at B0+N-1, on the empty drive */
    }
    elapse_until(&since, (uint64_t)nf * FIELD);         /* the insert falls one field after the arm (the arm itself takes no machine time) */
    (void)am_machine_disk_insert(&mx, &med_b);
    if (!sample_first) { (void)run_to_dskblk(&since, (uint64_t)(WORDS3 + 64u) * AM_DRIVE_WORD_CCK); }
    (void)elapse(&mx, 4u * AM_DRIVE_WORD_CCK + 4000u);
    collect(&r);
    if (sample_first) {
        expect("the guest samples first and arms nothing", &r, "aaaaaaaaaaa", "bbbbbbbbbbb");
        return;
    }
    /* the expectation, computed from the geometry: robust to the first stored word's exact index (w0 +- 2) */
    inside_set(w0 - 2u, lo); inside_set(w0 + 2u, hi);
    if (strcmp(lo, hi) != 0) { bad("cross N=%u: the geometry is not robust: the sectors wholly inside depend on the first stored word (%s vs %s)", nf, lo, hi); }
    inside_set(w0, want);
    expect("the write armed in the interval and running across the insert", &r, "aaaaaaaaaaa", want);
    if (strcmp(want, "bbbbbbbbbGb") != 0) { bad("cross N=%u: the geometry yields %s, the specification's schedule yields sector 9 only", nf, want); }
}

/* ================================================================ the shards */
#define NSHARD 4
typedef void (*job_fn)(unsigned);
static int run_group(const char *name, unsigned njobs, job_fn fn)
{
    pid_t pid[NSHARD];
    int failed = 0, sh, st;
    (void)fflush(stdout);
    for (sh = 0; sh < NSHARD; sh++) {
        pid[sh] = fork();
        if (pid[sh] == 0) {
            unsigned j;
            g_bad = 0;
            for (j = (unsigned)sh; j < njobs; j += NSHARD) { fn(j); }
            (void)fflush(stdout);
            _exit(g_bad > 100 ? 100 : g_bad);
        }
    }
    for (sh = 0; sh < NSHARD; sh++) {
        if (waitpid(pid[sh], &st, 0) < 0 || !WIFEXITED(st)) { failed += 1000; } else { failed += WEXITSTATUS(st); }
    }
    if (failed == 0) { PRINT("  [PASS] %s\n", name); g_checks++; }
    else { PRINT("  [FAIL] %s: %d failure(s)\n", name, failed); g_checks++; g_failures++; }
    return failed;
}
static unsigned g_arg;
static void job_arg_sense(unsigned j) { static const unsigned v[] = { 26u, 27u, 50u, 75u, 100u, 120u }; if (j < 6u) { job_sense(v[j]); } }
static void job_arg_after(unsigned j) { static const unsigned v[] = { 26u, 100u }; if (j < 2u) { job_after(v[j]); } }
static void job_arg_kbrst(unsigned j) { static const unsigned v[] = { 26u, 27u, 100u, 120u }; if (j < 4u) { job_kbrst(v[j]); } }
static void job_arg_longest(unsigned j) { static const unsigned v[] = { 26u, 27u, 100u }; if (j < 3u) { job_longest(v[j]); } }
static void job_arg_longest25(unsigned j) { if (j == 0u) { job_longest_25(); } }
static void job_arg_cross(unsigned j)
{
    static const unsigned v[] = { 26u, 27u, 50u, 100u, 120u };
    if (j < 5u) { job_cross(v[j], 0); }
    else if (j < 10u) { job_cross(v[j - 5u], 1); }
}
static void job_x1(unsigned j) { if (j == 0u) { (void)t_x1(); } }

int main(void)
{
    struct timespec t0, t1;
    unsigned k;
    int rc = 0;
    (void)g_arg; (void)g_swallowed; (void)g_machine; (void)g_medium;   /* the harness header's own fixtures, unused here */
    clock_gettime(CLOCK_MONOTONIC, &t0);
    salt_medium(&ref_a, 0x00u);
    salt_medium(&ref_b, 0x3Cu);
    memcpy(&med_a, &ref_a, sizeof(med_a));
    make_guest_words();
    g_trans = (volatile unsigned char *)mmap(NULL, 2u * (NJ_II_K + 1u), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (g_trans == (volatile unsigned char *)MAP_FAILED) { PRINT("  [FAIL] cannot map the shared result table\n"); return 1; }
    PRINT("=== R0529 T-X: the model, by hashes - today's zero-time swap crosses, the empty interval does not (ADR-0071 D1, D2, D8) ===\n");
    PRINT("    synthetic media, hashes only; track %u side %u; the guest writes sectors %u and %u (%u MFM words), a third sector for the write across the insert\n",
          TRK_CYL, SIDE, S_FIRST, S_FIRST + 1u, WORDS2);
    rc |= run_group("T-X1 today's zero-time sequence crosses (S0 control, S1a-c, S2, S3): the instrument keeps reproducing the defect, and Gate 0's six pinned hashes equal the computed ones", 1u, job_x1);
    rc |= run_group("T-X2 (i) the empty interval, every N from 26 to 120 at phase 0, four writes: B untouched (67554845), A lost, never torn, DSKBLK raised with the drive empty", NJ_I, job_i);
    rc |= run_group("T-X2 (ii) the eject at every word of one sector period and 16 more (1..560) at N = 26 and N = 100: A holds a sector only if it was wholly inside the run, never torn; B untouched", 2u * NJ_II_K, job_ii);
    if (check_transition() != 0) { g_failures++; rc = 1; }
    rc |= run_group("T-X2 the sense nibbles 7, E, E (after a step), E, 6, 7 across the interval (N = 26, 27, 50, 75, 100, 120)", 6u, job_arg_sense);
    rc |= run_group("T-X2 the buffered write after the insert lands on B, as on hardware (N = 26 and 100)", 2u, job_arg_after);
    rc |= run_group("T-X3 /KBRST in the interval (real am_machine_reset): the drive stays empty, CHNG latched, the insert later is taken, B untouched", 4u, job_arg_kbrst);
    rc |= run_group("T-X4 the longest DMA write (16,383 words), the eject one word in: DSKBLK before the insert at N = 26, 27 and 100; B untouched; A as S4a", 3u, job_arg_longest);
    rc |= run_group("T-X4 25 fields are not enough: the longest transfer is still in flight at 25 fields (the transfer bound of the floor is real)", 1u, job_arg_longest25);
    rc |= run_group("T-X5 the write armed in the interval and running across the insert (N = 26, 27, 50, 100, 120): B gains exactly the sector wholly inside the words stored after the insert; the guest sampling first and arming nothing leaves B untouched", 10u, job_arg_cross);
    (void)k;
    clock_gettime(CLOCK_MONOTONIC, &t1);
    PRINT("    (R0462's harness prints a \"[PASS] seed_rotation\" line on every call: thousands here, swallowed in each shard; every other line and every FAIL passes through); %.1f s\n", (double)(t1.tv_sec - t0.tv_sec) + (double)(t1.tv_nsec - t0.tv_nsec) / 1e9);
    PRINT("%s: %d groups, %d failed\n", g_failures == 0 ? "[PASS] R0529 T-X" : "[FAIL] R0529 T-X", g_checks, g_failures);
    return (rc == 0 && g_failures == 0) ? 0 : 1;
}
