/*
 * test_swap_diff.c - R0529's T-DIFF-Z (ADR-0071 D12; specs/swap_interval.md Sec 6): R0525's FROZEN swap against the NEW swap,
 * for schedules in which the guest is quiet during the interval and no gesture arrives in it. The Gate 3 ACCEPTANCE OBLIGATION
 * of ADR-0071: the same device writes, loads, counters, outcomes and prints as R0525's code, with only the INTENDED differences.
 * A divergence found here that is not one of them is NOT repaired in code: it returns the release to Gate 1 and Gate 2.
 *
 * Derived from R0525's test_disk_io_diff.c (the schedule, the traces, the fault injection and the card are its; attribution
 * kept). WHAT IS COMPARED. The BASELINE is R0525's `ks_disk_swap`, a verbatim copy pinned by hash in R0525's own
 * tests/host/ref/ks_disk_swap_r0525.inc (the 73 lines :2288-2360 of main.c at 1a040dfa, sha256 15737fa1...; CMake recomputes
 * the hash at configure time and the harness refuses to start on a mismatch), run beside the board's own ks_card_write,
 * ks_card_load and ks_persist. The NEW side is the board's own driver text extracted at BUILD time from the tree's main.c
 * (extract_swap_driver.sh: ks_card_write, ks_card_load, ks_persist, ks_disk_swap, ks_swap_boundary; the build fails if a name
 * is missing) with the real am_disk_swap.c. Both sides run over the same real am_disk_io.c, the REAL storage unit (FatFs,
 * SHA-256) and R0525's real FAT images (contiguous and fragmented), one side after the other on separate copies of the card,
 * from the SAME schedule (a fixed LCG, 3,000 operations per seed).
 *
 * THE GUEST IS QUIET DURING AN INTERVAL: on BOTH sides no guest operation is played between a swap request whose load
 * succeeded and the boundary at which the new side's insert falls due; no gesture is generated in that window. The baseline
 * completes its swap at once and then runs the same N quiet boundaries (so that both sides' machine frames, and with them
 * the retry cadence, stay in phase); the new side runs the N boundaries with the drive empty and the insert at the N-th.
 * Inside the interval a /KBRST (the machine's frame rewound to 0) is played at a position taken from the schedule, identically
 * on both sides. The interval boundaries are not schedule boundaries: the boundary index in the traces does not advance.
 *
 * NORMALISATION, the whole of it, and nothing else: (1) the new side's [R0529] lines are removed (the line is the intended
 * difference (4)); (2) the records the new side makes at the insert (the selected name, "[R0479] inserted:" or "insert
 * refused") are moved to the position they have in the baseline's trace, just before the swap's governor re-anchor; (3) in the
 * slow-insert run the one extra governor re-anchor an insert of one field or more makes is removed and COUNTED, and the count
 * must equal the number of inserts (the harness's insert takes less than a field in the main run, so the counts are equal there);
 * (4) THE FIFTH INTENDED DIFFERENCE (Erratum E1 to ADR-0071, approved by Francesco 2026-10-05): after a load that succeeded the
 * new side has re-anchored the governor (D3 (6)) also when the later insert is refused, where R0525's frozen text returned at
 * "insert refused" before its own re-anchor; exactly that one re-anchor per refused-after-load insert is removed and COUNTED, and
 * the count is ASSERTED equal to the injections consumed and to the refusals the baseline printed.
 * Everything else is compared: every device write (boundary, LBA, count, FNV, ok or FAIL), every load (name, status, FNV),
 * every printed [R0479] and storage: line (the digits after stop= masked), every governor re-anchor, and, at every boundary at
 * which any of them changes, whether a diskette is inserted, the selected name, the seven counters and the card's digest over
 * the three files' LBAs; at the end the whole card image.
 *
 * COVERAGE COUNTERS (completed swaps, refused swaps, failed loads, refused inserts, refused ejects, swaps with a /KBRST inside
 * the interval, swaps that cleared a pending retry) must all be non-zero or the run is not a pass; they are printed.
 *
 *   test_swap_diff                 seeds 1..400 (DIO_SHARDS processes, default 4), then the slow-insert run (seeds 1..20) and
 *                                  the no-swap run (seeds 1..100)
 *   test_swap_diff LO HI           seeds LO..HI
 *   test_swap_diff --dump SEED     both traces of one seed on stdout
 *   test_swap_diff --slow LO HI    the slow-insert run only          test_swap_diff --noswap LO HI   the no-swap run only
 */
#include "../../../R0463_SD_Storage_Path/tests/host/storage_host_harness.h"
#include "aminds/am_machine.h"
#include <stdarg.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include "aminds/am_disk_swap.h"

#ifndef R0525_SWAP_PIN_SHA256
#error "R0525_SWAP_PIN_SHA256 must be the sha256 CMake computed over R0525's ref/ks_disk_swap_r0525.inc"
#endif
#define R0525_PINNED_SWAP_SHA256 "15737fa1e1e685102e4c64b3db6cf20f56e980030f9d4257d9b9d889e53f9a4d"
#ifndef DIO_UNIT_C
#define DIO_UNIT_C "hal/am_disk_io.c"
#endif
#ifndef DSW_UNIT_C
#define DSW_UNIT_C "hal/am_disk_swap.c"
#endif
#ifndef SWAP_BASE_INC
#error "SWAP_BASE_INC must name R0525's pinned ks_disk_swap text"
#endif
#ifndef SWAP_DRIVER_INC
#error "SWAP_DRIVER_INC must name the driver text extract_swap_driver.sh wrote"
#endif

/* ================================================================== the prelude: what main.c supplies */
#define AM_KS_FIELD_US   19967u
#define AM_KS_DISK_IMAGE "SYNTH1.ADF"
#define AM_SD_OK         0
static struct { struct { int code; } last_error; } g_sd;
static int      g_d8_window_open;
static uint32_t g_d8_window_swaps;
static am_machine_t g_machine;
static am_disk_medium_t g_disk_medium;
static am_storage_blockdev_t g_ks_bd;
static am_storage_env_t g_ks_env;

#define NFILE  3
#define NSEC_F 1760u
static const char *k_names[NFILE] = { "SYNTH1.ADF", "DISKB.ADF", "DISKC.ADF" };
static const char *k_sfn[NFILE]   = { "SYNTH1  ADF", "DISKB   ADF", "DISKC   ADF" };
static uint32_t g_lba[2][NFILE][NSEC_F];      /* the files' LBAs, per image kind, from this harness's own FAT parser */
static uint8_t  g_in_files[2][131072 / 8];
static int      g_kind;                       /* 0 base.img, 1 frag.img */
static int      g_cur_file;                   /* the file the card side last loaded and the drive holds */
static const char *g_sel;                     /* the name last passed to am_disk_select_set_current */

/* ---- the trace ---- */
typedef struct { char **l; size_t n, cap; } trace_t;
static trace_t g_tr;
static uint32_t g_b;                          /* the boundary index (the current boundary's number) */
static void tr(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    size_t len;
    va_start(ap, fmt);
    (void)vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    len = strlen(buf);
    if (g_tr.n == g_tr.cap) {
        g_tr.cap = g_tr.cap ? g_tr.cap * 2u : 4096u;
        g_tr.l = (char **)realloc(g_tr.l, g_tr.cap * sizeof(char *));
        if (g_tr.l == NULL) { fatal("out of memory"); }
    }
    g_tr.l[g_tr.n] = (char *)malloc(len + 1u);
    if (g_tr.l[g_tr.n] == NULL) { fatal("out of memory"); }
    memcpy(g_tr.l[g_tr.n], buf, len + 1u);
    g_tr.n++;
}
static void trace_free(trace_t *t) { size_t i; for (i = 0; i < t->n; i++) { free(t->l[i]); } free(t->l); t->l = NULL; t->n = t->cap = 0; }

/* ---- coverage (counted on the BASELINE side, whose swap outcomes are the new side's, by the comparison) ---- */
static struct {
    uint64_t card_fail_writes, retry_wrote, refused_swap, load_failed, insert_refused, eject_refused, swap_unpub_edits,
             edit_restore, revert, revert_after_fail, gen_nonet_pending, partial, frag_split, stop_pending,
             swaps_done, dev_ok_writes, boundaries, commits, kbrst, interval_kbrst, swap_cleared_retry, interval_boundaries;
} g_cov;
static int g_count_cov;                        /* only the BASELINE side counts */
static int g_load_ok_in_block;                 /* the last swap block's load succeeded: an interval follows on both sides */
static int g_inserted_in_block;                /* the baseline's swap block inserted (set_current was called) */
static uint32_t g_slow_extra_g, g_inserts_ok;   /* the slow-insert run's accounting */
static int g_slow_run;                         /* 1: the insert takes one field on the host clock */
/* the fifth intended difference (Erratum E1 to ADR-0071): per run of one side, counted so that it can be asserted */
static uint32_t g_inj_consumed;                /* injected insert refusals consumed by the machine insert that follows a load that succeeded (the swap's insert) */
static uint32_t g_inj_consumed_other;          /* ... consumed by the re-insert of a refused swap (nothing is printed, no load ran: not the fifth difference) */
static uint32_t g_refused_g_removed;           /* the new side's re-anchors discounted after a load that succeeded and an insert that was refused */
static uint32_t g_refused_lines;               /* "[R0479] insert refused" lines printed */
static uint32_t g_refusal_lines;               /* a "disk change NOT taken" line must never occur here */

/* ---- the clock, the device, the digest ---- */
static uint64_t g_now;
static uint32_t g_devw;                        /* device write ordinal (every 11th is slow: a long stop) */
static uint64_t g_digest;
static int      g_fail_all, g_fail_grace;      /* a failing card: every write, or after k more */
static int      g_call_ok, g_call_fail, g_call_devw;   /* per am_storage_write_sectors call */
static uint32_t g_boundary_ok_writes;
static uint32_t g_gov;
static uint32_t g_inj_ins_refuse, g_inj_eject_refuse;

static uint64_t ks_now_us(void *ctx) { (void)ctx; return g_now; }
static uint64_t sec_h(uint32_t lba, const uint8_t *p)
{
    uint64_t h = 0xcbf29ce484222325ull ^ ((uint64_t)lba * 0x9E3779B97F4A7C15ull);
    uint32_t i;
    for (i = 0; i < SECTOR; i++) { h = (h ^ p[i]) * 0x100000001b3ull; }
    return h;
}
static uint64_t fnv_b(const uint8_t *p, size_t n)
{
    uint64_t h = 0xcbf29ce484222325ull;
    size_t i;
    for (i = 0; i < n; i++) { h = (h ^ p[i]) * 0x100000001b3ull; }
    return h;
}
static int in_files(uint32_t lba) { return lba < 131072u && ((g_in_files[g_kind][lba >> 3] >> (lba & 7u)) & 1u); }

static int t_bd_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count)
{
    g_now += 5u * count;
    return bd_read(dev, lba, buf, count);
}
static int t_bd_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count)
{
    int rc = 0;
    uint32_t k;
    uint8_t old[SECTOR];
    g_devw++;
    if (g_fail_all) {
        if (g_fail_grace > 0) { g_fail_grace--; } else { rc = 5; }
    }
    if (rc == 0) {
        for (k = 0; k < count; k++) {          /* the digest's old halves, before the write */
            if (in_files(lba + k)) {
                if (fseeko(g_bd.f, (off_t)(lba + k) * (off_t)SECTOR, SEEK_SET) != 0 || fread(old, 1u, SECTOR, g_bd.f) != SECTOR) { fatal("digest read"); }
                g_digest ^= sec_h(lba + k, old);
            }
        }
        rc = bd_write(dev, lba, buf, count);
        if (rc == 0) {
            for (k = 0; k < count; k++) { if (in_files(lba + k)) { g_digest ^= sec_h(lba + k, buf + (size_t)k * SECTOR); } }
        } else {
            for (k = 0; k < count; k++) { if (in_files(lba + k)) { g_digest ^= sec_h(lba + k, old); } }   /* nothing was written: restore the digest */
        }
    }
    g_now += rc ? 9000u : (300u + 40u * count + ((g_devw % 11u) == 0u ? 25000u : 0u));
    tr("W b=%u lba=%u n=%u h=%016llx %s", g_b, lba, count, (unsigned long long)fnv_b(buf, (size_t)count * SECTOR), rc ? "FAIL" : "ok");
    g_call_devw++;
    if (rc) { g_call_fail++; if (g_count_cov) { g_cov.card_fail_writes++; } } else { g_call_ok++; g_boundary_ok_writes++; if (g_count_cov) { g_cov.dev_ok_writes++; } }
    return rc;
}
static int t_write_sectors(const am_storage_blockdev_t *bd, const am_storage_medium_view_t *v, uint32_t first, uint32_t count)
{
    int rc;
    g_call_ok = g_call_fail = g_call_devw = 0;
    rc = am_storage_write_sectors(bd, v, first, count);
    if (g_count_cov) {
        if (g_call_ok > 0 && g_call_fail > 0) { g_cov.partial++; }
        if (g_call_devw > 1 && g_kind == 1) { g_cov.frag_split++; }
    }
    return rc;
}
static int t_load(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name,
                  const am_storage_medium_view_t *v, uint64_t t)
{
    int rc = am_storage_load(bd, env, name, v, t);
    tr("L b=%u %s rc=%d h=%016llx", g_b, name, rc, (unsigned long long)fnv_b(v->bytes, AM_DISK_MEDIUM_BYTES));
    if (rc == AM_STORAGE_OK) { g_load_ok_in_block = 1; }
    return rc;
}
static am_status_t t_machine_insert(am_machine_t *m, am_disk_medium_t *md)
{
    if (g_inj_ins_refuse) { g_inj_ins_refuse = 0; if (g_load_ok_in_block) { g_inj_consumed++; } else { g_inj_consumed_other++; } return AM_ERROR_INVALID_ARGUMENT; }
    g_now += g_slow_run ? 25000u : 0u;       /* the slow-insert run: the insert takes more than one field (19,967 us) of host time */
    return am_machine_disk_insert(m, md);
}
static am_status_t t_machine_eject(am_machine_t *m)
{
    if (g_inj_eject_refuse) { g_inj_eject_refuse = 0; return AM_ERROR_INVALID_ARGUMENT; }
    return am_machine_disk_eject(m);
}
#define am_storage_load          t_load
#define am_storage_write_sectors t_write_sectors
#define am_machine_disk_insert   t_machine_insert
#define am_machine_disk_eject    t_machine_eject

static void gov_prime(void) { g_gov++; tr("G b=%u", g_b); }
static void ks_sd_error(const char *w) { tr("E b=%u %s", g_b, w); }
/* uart0_puts accumulates a line and records it whole when it ends: the baseline and the new text split their prints into
 * different fragments, and the [R0529] lines (the new side's own, intended difference (4)) are dropped here, counted */
static char g_line[600];
static size_t g_linen;
static void flush_line(void)
{
    g_line[g_linen] = '\0';
    if (strncmp(g_line, "[R0529] disk change NOT taken", 29) == 0) { g_refusal_lines++; }
    if (strncmp(g_line, "[R0529]", 7) != 0) {
        if (strstr(g_line, "[R0479] insert refused") != NULL) { g_refused_lines++; }
        tr("P b=%u %s", g_b, g_line);
        if (g_count_cov) {
            if (strstr(g_line, "REFUSED so they are not lost")) { g_cov.refused_swap++; }
            if (strstr(g_line, "insert refused")) { g_cov.insert_refused++; }
            if (strstr(g_line, "load failed")) { g_cov.load_failed++; }
            if (strstr(g_line, "eject refused")) { g_cov.eject_refused++; }
        }
    }
    g_linen = 0u;
}
static void uart0_puts(const char *s)
{
    for (; *s != '\0'; s++) {
        if (*s == '\n') { flush_line(); }
        else if (g_linen < sizeof g_line - 1u) { g_line[g_linen++] = *s; }
    }
}
static void put_dec(uint64_t v) { char b[24]; (void)snprintf(b, sizeof b, "%llu", (unsigned long long)v); uart0_puts(b); }
static void *kbd_input_disk_select(void) { return NULL; }
static int cur_file_of(const char *n) { return n[0] == 'S' ? 0 : (n[4] == 'B' ? 1 : 2); }
static int am_disk_select_set_current(void *p, const char *n)
{
    (void)p;
    g_sel = n;
    g_cur_file = cur_file_of(n);
    g_inserted_in_block = 1;
    tr("S b=%u %s", g_b, n);
    return 0;
}
static void storage_print(void *ctx, const char *line)
{
    char masked[600];
    size_t i = 0, o = 0;
    const char *p;
    (void)ctx;
    p = strstr(line, "stop=");
    if (p == NULL) { tr("N b=%u %s", g_b, line); return; }
    for (; line + i < p + 5 && o < sizeof masked - 1u; i++) { masked[o++] = line[i]; }
    while (line[i] >= '0' && line[i] <= '9') { i++; }                  /* the digits after stop= are masked */
    masked[o++] = '#';
    while (line[i] != '\0' && o < sizeof masked - 1u) { masked[o++] = line[i++]; }
    masked[o] = '\0';
    tr("N b=%u %s", g_b, masked);
}

/* ================================================================== the units and the two sides' text */
#include DIO_UNIT_C
#include DSW_UNIT_C
static am_disk_io_t g_disk_io;
static am_disk_swap_t g_swap;

/* the NEW side: the board's own driver text (ks_card_write, ks_card_load, g_ks_card, ks_persist, ks_disk_swap, ks_swap_boundary),
 * extracted at build time; both sides share its ks_card_write, ks_card_load and ks_persist (the text is the board's) */
#define ks_disk_swap new_ks_disk_swap
#include "am_disk_outcome.h"   /* R0564 (ADR-0086 D7.2; spec 10.3, C-7): ks_disk_swap returns an am_dm_outcome_t */
#include SWAP_DRIVER_INC
#undef ks_disk_swap
/* the BASELINE: R0525's frozen ks_disk_swap, pinned by hash */
#define ks_disk_swap base_ks_disk_swap
#include SWAP_BASE_INC
#undef ks_disk_swap

/* ================================================================== the sides' accessors */
static int  side_retry(void) { return am_disk_io_retry_pending(&g_disk_io); }
static void side_counters(uint32_t c[4], uint64_t t[3])
{
    am_disk_io_stats_t s;
    am_disk_io_stats(&g_disk_io, &s);
    c[0] = s.commits; c[1] = s.sectors; c[2] = s.failures; c[3] = s.long_stops;
    t[0] = s.max_stop_us; t[1] = s.first_stop_us; t[2] = s.last_stop_us;
}

/* ================================================================== the schedule */
typedef struct { uint8_t kind; uint32_t a, b, c; } sop_t;
enum { OP_BOUNDARY, OP_COMMIT, OP_REWRITE, OP_EDITRESTORE, OP_REVERT, OP_SWAP, OP_CARDFAIL, OP_HEAL, OP_KBRST, OP_QUIET, OP_INSREFUSE, OP_EJREFUSE };
static uint64_t g_rs;
static uint32_t rnd(void) { g_rs = g_rs * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(g_rs >> 33); }
#define NOPS 3000u
static int g_no_swap;                          /* the no-swap run: swap operations become plain boundaries */
static void gen_schedule(uint32_t seed, sop_t *ops)
{
    uint32_t i;
    g_rs = 0xD10FFULL * 7919ULL + (uint64_t)seed * 104729ULL;
    for (i = 0; i < NOPS; i++) {
        uint32_t r = rnd() % 1000u;
        sop_t *o = &ops[i];
        o->a = rnd(); o->b = rnd(); o->c = rnd();
        if      (r < 330u) { o->kind = OP_BOUNDARY; }
        else if (r < 520u) { o->kind = OP_COMMIT; }
        else if (r < 550u) { o->kind = OP_REWRITE; }
        else if (r < 600u) { o->kind = OP_EDITRESTORE; }
        else if (r < 650u) { o->kind = OP_REVERT; }
        else if (r < 705u) { o->kind = g_no_swap ? OP_BOUNDARY : OP_SWAP; o->b = (rnd() % 5u == 0u); }
        else if (r < 740u) { o->kind = OP_CARDFAIL; }
        else if (r < 790u) { o->kind = OP_HEAL; }
        else if (r < 800u) { o->kind = OP_KBRST; }
        else if (r < 830u) { o->kind = OP_QUIET; o->a = 1u + o->a % 90u; }
        else if (r < 845u) { o->kind = OP_INSREFUSE; }
        else if (r < 850u) { o->kind = OP_EJREFUSE; }
        else               { o->kind = OP_BOUNDARY; }
    }
    /* the power cut at a chosen moment, so that "stops with sectors pending" occur regularly: a quarter of the seeds end with a
     * commit no boundary has seen; another quarter end with the whole card failing, a commit and one boundary (a failed run pending) */
    if (seed % 4u == 0u) { ops[NOPS - 1].kind = OP_COMMIT; }
    if (seed % 4u == 2u) { ops[NOPS - 3].kind = OP_CARDFAIL; ops[NOPS - 3].a = 1u; ops[NOPS - 2].kind = OP_COMMIT; ops[NOPS - 1].kind = OP_BOUNDARY; }
}

/* ================================================================== one side's run */
typedef struct {
    uint32_t fail_at[1024];            /* the failures counter after each of the first boundaries */
    uint32_t nb;
    uint64_t final_card_hash;
    int      abs_fail;                 /* an absolute check failed on this side */
    int      stop_card_equal_checked;
    uint32_t n_boundaries;
    char     last_swap_outcome[16];
} run_t;

static uint32_t g_recent[16]; static uint32_t g_nrecent;
static int      g_dirty_since_boundary;
static const char *g_pending_name; static int g_pending_lf;

static int inserted(void) { return g_machine.drive.medium != NULL; }
static void bump_gen_edit(uint32_t s, uint8_t tag)
{
    uint32_t k;
    for (k = 0; k < 8; k++) { g_disk_medium.bytes[s * SECTOR + k] = (uint8_t)(g_disk_medium.bytes[s * SECTOR + k] ^ (uint8_t)(tag | 1u)); }
    g_disk_medium.generation++;
}
static void note_recent(uint32_t s) { g_recent[g_nrecent % 16u] = s; g_nrecent++; }
static uint32_t read_card_sector(int file, uint32_t s, uint8_t *dst)
{
    uint32_t lba = g_lba[g_kind][file][s];
    if (fseeko(g_bd.f, (off_t)lba * (off_t)SECTOR, SEEK_SET) != 0 || fread(dst, 1u, SECTOR, g_bd.f) != SECTOR) { fatal("card sector read"); }
    return lba;
}
static int card_equals_medium(void)
{
    uint32_t s;
    uint8_t buf[SECTOR];
    for (s = 0; s < NSEC_F; s++) {
        read_card_sector(g_cur_file, s, buf);
        if (memcmp(buf, &g_disk_medium.bytes[s * SECTOR], SECTOR) != 0) { return 0; }
    }
    return 1;
}
static char g_last_key[400];
static void record_state(int force)
{
    uint32_t c[4]; uint64_t t[3]; char key[400];
    side_counters(c, t);
    snprintf(key, sizeof key, "ins=%d sel=%s c=%u,%u,%u,%u m=%llu,%llu,%llu gov=%u dg=%016llx", inserted(), g_sel ? g_sel : "-", c[0], c[1], c[2], c[3],
             (unsigned long long)t[0], (unsigned long long)t[1], (unsigned long long)t[2], g_gov, (unsigned long long)g_digest);
    if (force || strcmp(key, g_last_key) != 0) {          /* recorded when anything but the boundary index changed; the line carries the index */
        tr("T b=%u %s", g_b, key);
        snprintf(g_last_key, sizeof g_last_key, "%s", key);
    }
}

/* the interval's frame handling, the same on both sides: a /KBRST at iteration kb_at rewinds the machine's frame (as exec_op's OP_KBRST
 * does between boundaries), every boundary then advances it by one */
static uint32_t g_interval_n;                 /* N, the unit's interval for this seed */

/* the records the new side makes between `from` and the end of the trace, at the insert: moved to just before the swap's governor
 * re-anchor (index `gidx`), where the baseline has them; an extra governor re-anchor (a slow insert) is removed and counted */
static void splice_insert_records(size_t from, size_t gidx, run_t *r)
{
    size_t n = g_tr.n - from, i, kept = 0;
    char **mv;
    (void)r;
    if (n == 0u) { return; }
    mv = (char **)malloc(n * sizeof(char *));
    if (mv == NULL) { fatal("out of memory"); }
    for (i = 0; i < n; i++) {
        char *l = g_tr.l[from + i];
        if (l[0] == 'G' && l[1] == ' ') { free(l); g_slow_extra_g++; g_gov--; continue; }   /* the one extra re-anchor of a slow insert: removed from the trace and from the count the state record carries, and COUNTED */
        if (l[0] == 'W' || l[0] == 'L') { printf("  [FAIL] a device write or a load in the interval's insert step: %s\n", l); fatal("T-DIFF-Z: unexpected record at the insert"); }
        mv[kept++] = l;
    }
    g_tr.n = from;
    /* shift [gidx, from) up by `kept` and put the moved records at gidx */
    {
        size_t span = from - gidx;
        if (g_tr.n + kept > g_tr.cap) {
            g_tr.cap = (g_tr.n + kept) * 2u;
            g_tr.l = (char **)realloc(g_tr.l, g_tr.cap * sizeof(char *));
            if (g_tr.l == NULL) { fatal("out of memory"); }
        }
        memmove(&g_tr.l[gidx + kept], &g_tr.l[gidx], span * sizeof(char *));
        for (i = 0; i < kept; i++) { g_tr.l[gidx + i] = mv[i]; }
        g_tr.n = from + kept;
    }
    free(mv);
}

/* one boundary of the swap's quiet interval, on either side: the machine's frame, the countdown (the new side), the publication and the persistence */
static void interval_boundary(int new_side, uint32_t i, uint32_t kb_at)
{
    if (kb_at != 0u && i == kb_at) { g_machine.timing.frame = 0u; if (g_count_cov) { g_cov.interval_kbrst++; } }
    g_machine.timing.frame++;
    if (new_side) { ks_swap_boundary(&g_machine); }
    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
    if (g_count_cov) { g_cov.interval_boundaries++; }
}

static void do_boundary(int new_side, run_t *r, const sop_t *swap_op)
{
    const char *want = g_pending_name;
    uint32_t okw0;
    int retry_before = 0, gen_unmoved = 0, cadence = 0, retry_at_swap = 0, interval = 0;
    g_b++;
    g_machine.timing.frame++;
    g_boundary_ok_writes = 0;
    retry_before = side_retry();
    cadence = (g_machine.timing.frame % 50u) == 0u;
    gen_unmoved = (g_disk_medium.generation == g_disk_io.pub_mark);
    if (new_side) { ks_swap_boundary(&g_machine); }                     /* ADR-0071 D4: the count (IDLE here: no interval is ever pending at a schedule boundary) */
    if (want != NULL) {
        size_t gidx = 0u;
        g_pending_name = NULL;
        if (g_count_cov && g_dirty_since_boundary) { g_cov.swap_unpub_edits++; }
        if (g_pending_lf) { g_bd.fail_read_lba = (int)g_lba[g_kind][cur_file_of(want)][0]; g_sd.last_error.code = 3; }
        g_load_ok_in_block = 0; g_inserted_in_block = 0;
        retry_at_swap = retry_before;
        if (new_side) { new_ks_disk_swap(&g_machine, want); } else { base_ks_disk_swap(&g_machine, want); }
        g_bd.fail_read_lba = -1; g_sd.last_error.code = AM_SD_OK; g_pending_lf = 0;
        g_inj_eject_refuse = 0;
        interval = g_load_ok_in_block;                                   /* both sides: an interval follows a swap whose load succeeded */
        if (new_side && interval) {
            if (!am_disk_swap_busy(&g_swap)) { fatal("T-DIFF-Z: the load succeeded and the countdown is not armed"); }
            gidx = g_tr.n - 1u;                                          /* the swap's governor re-anchor, the last record of the swap block */
            if (g_tr.n == 0u || g_tr.l[gidx][0] != 'G') { fatal("T-DIFF-Z: the new swap block does not end with its governor re-anchor"); }
        }
        if (interval) {
            uint32_t i, kb_at = (swap_op != NULL && (swap_op->c % 3u) == 0u) ? 1u + (swap_op->a % g_interval_n) : 0u;
            size_t from = 0u;
            /* the swap boundary's own publication and persistence, then the interval's N boundaries (not schedule boundaries: g_b stays) */
            okw0 = g_boundary_ok_writes;
            am_disk_io_publish(&g_disk_io, &g_machine);
            ks_persist();
            (void)okw0;
            for (i = 1u; i <= g_interval_n; i++) {
                uint32_t nw = (uint32_t)g_devw;
                if (new_side && i == g_interval_n) { from = g_tr.n; }
                interval_boundary(new_side, i, kb_at);
                if ((uint32_t)g_devw != nw) { r->abs_fail = 1; tr("ABS interval: a device write in boundary %u of the interval", i); }
                if (new_side && i < g_interval_n && inserted()) { r->abs_fail = 1; tr("ABS interval: a diskette is inserted before the insert is due"); }
            }
            if (new_side) {
                if (am_disk_swap_busy(&g_swap)) { fatal("T-DIFF-Z: the countdown did not end at the N-th boundary"); }
                splice_insert_records(from, gidx, r);
                if (!inserted()) {   /* THE FIFTH INTENDED DIFFERENCE (Erratum E1 to ADR-0071, D3 (6)): after a load that succeeded the new side has re-anchored the governor at the gesture,
                                      * also now that the insert is refused; R0525's frozen text returned at "insert refused" before its own re-anchor. Exactly that one re-anchor is
                                      * discounted here - from the trace and from the count the state record carries - and COUNTED, to be asserted against the injections. */
                    size_t gi;
                    int found = 0;
                    for (gi = gidx; gi < g_tr.n; gi++) {
                        if (g_tr.l[gi][0] == 'G' && g_tr.l[gi][1] == ' ') { free(g_tr.l[gi]); memmove(&g_tr.l[gi], &g_tr.l[gi + 1], (g_tr.n - gi - 1u) * sizeof(char *)); g_tr.n--; g_gov--; g_refused_g_removed++; found = 1; break; }
                    }
                    if (!found) { fatal("T-DIFF-Z: a refused insert and no swap re-anchor to discount"); }
                }
                if (inserted()) { g_inserts_ok++; }
            } else if (inserted()) { g_inserts_ok++; }
            g_inj_ins_refuse = 0;
            if (g_count_cov) {
                if (retry_at_swap) { g_cov.swap_cleared_retry++; }
            }
            if (g_count_cov && inserted()) { g_cov.swaps_done++; }
            g_dirty_since_boundary = 0;
            if (g_count_cov) { g_cov.boundaries++; }
            r->n_boundaries++;
            if (r->nb < 1024u) { uint32_t c[4]; uint64_t t[3]; side_counters(c, t); r->fail_at[r->nb++] = c[2]; }
            record_state(0);
            return;
        }
        g_inj_ins_refuse = 0;
        if (g_count_cov && inserted()) { g_cov.swaps_done++; }
    }
    okw0 = g_boundary_ok_writes;
    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
    if (want == NULL && retry_before && gen_unmoved && cadence && g_boundary_ok_writes > okw0 && g_count_cov) { g_cov.retry_wrote++; }
    g_dirty_since_boundary = 0;
    if (g_count_cov) { g_cov.boundaries++; }
    r->n_boundaries++;
    if (r->nb < 1024u) {
        uint32_t c[4]; uint64_t t[3];
        side_counters(c, t);
        r->fail_at[r->nb++] = c[2];
    }
    record_state(0);
}

static const sop_t *g_cur_swap_op;            /* the swap operation whose request is pending (the interval's /KBRST position comes from it) */
static void exec_op(int new_side, run_t *r, const sop_t *o)
{
    uint32_t i, s, n;
    switch (o->kind) {
    case OP_BOUNDARY: do_boundary(new_side, r, g_cur_swap_op); break;
    case OP_QUIET: for (i = 0; i < o->a; i++) { do_boundary(new_side, r, g_cur_swap_op); } break;
    case OP_COMMIT:
        if (!inserted()) { break; }
        if (g_count_cov) { g_cov.commits++; }
        if (o->a % 3u == 0u)      { s = o->b % NSEC_F; bump_gen_edit(s, (uint8_t)o->c); note_recent(s); }
        else if (o->a % 3u == 1u) { s = (o->b % 160u) * 11u; for (i = 0; i < 11u; i++) { bump_gen_edit(s + i, (uint8_t)(o->c + i)); note_recent(s + i); } }
        else { uint32_t x = o->b; n = 2u + o->c % 21u; for (i = 0; i < n; i++) { x = x * 1664525u + 1013904223u; s = (x >> 8) % NSEC_F; bump_gen_edit(s, (uint8_t)(x >> 3)); note_recent(s); } }
        g_dirty_since_boundary = 1;
        break;
    case OP_REWRITE:
        if (!inserted()) { break; }
        { uint8_t same[SECTOR]; s = o->b % NSEC_F; memcpy(same, &g_disk_medium.bytes[s * SECTOR], SECTOR); memcpy(&g_disk_medium.bytes[s * SECTOR], same, SECTOR); }   /* identical content: no generation move */
        break;
    case OP_EDITRESTORE:
        if (!inserted()) { break; }
        { uint8_t keep[8]; s = o->b % NSEC_F; memcpy(keep, &g_disk_medium.bytes[s * SECTOR], 8);
          bump_gen_edit(s, (uint8_t)o->c); memcpy(&g_disk_medium.bytes[s * SECTOR], keep, 8); g_disk_medium.generation++; }
        if (g_count_cov) { g_cov.edit_restore++; if (side_retry()) { g_cov.gen_nonet_pending++; } }
        g_dirty_since_boundary = 1;
        break;
    case OP_REVERT:
        if (!inserted()) { break; }
        { uint8_t cardbuf[SECTOR];
          s = g_nrecent ? g_recent[(o->b % (g_nrecent < 16u ? g_nrecent : 16u))] : (o->b % NSEC_F);
          read_card_sector(g_cur_file, s, cardbuf);
          if (memcmp(cardbuf, &g_disk_medium.bytes[s * SECTOR], SECTOR) != 0) {
              memcpy(&g_disk_medium.bytes[s * SECTOR], cardbuf, SECTOR); g_disk_medium.generation++;
              if (g_count_cov) { g_cov.revert++; if (side_retry()) { g_cov.revert_after_fail++; } }
              g_dirty_since_boundary = 1;
          } }
        break;
    case OP_SWAP: g_pending_name = k_names[(g_cur_file + 1 + (int)(o->a % 2u)) % NFILE]; g_pending_lf = (int)o->b; g_cur_swap_op = o; break;
    case OP_CARDFAIL:
        g_fail_all = 0; g_bd.fail_write_lba = -1;
        if (o->a % 4u == 0u)      { g_bd.fail_write_lba = (int)g_lba[g_kind][g_cur_file][o->b % NSEC_F]; }
        else if (o->a % 4u == 1u) { g_fail_all = 1; g_fail_grace = 0; }
        else if (o->a % 4u == 2u) { g_fail_all = 1; g_fail_grace = (int)(1u + o->b % 3u); }
        else                      { g_bd.fail_write_lba = (int)g_lba[g_kind][g_cur_file][g_nrecent ? g_recent[(g_nrecent - 1u) % 16u] : 0u]; }   /* a sector the guest just wrote */
        break;
    case OP_HEAL: g_fail_all = 0; g_fail_grace = 0; g_bd.fail_write_lba = -1; break;
    case OP_KBRST: g_machine.timing.frame = 0u; if (g_count_cov) { g_cov.kbrst++; } break;
    case OP_INSREFUSE: g_inj_ins_refuse = 1; break;
    case OP_EJREFUSE: g_inj_eject_refuse = 1; break;
    default: break;
    }
}

/* the machine layer: compose as R0462's harness does (a minimal ROM, then a reset) */
static const unsigned char k_rom[8] = { 0, 0, 3, 0, 0, 0, 1, 0 };
static void compose_machine(void)
{
    memset(&g_machine, 0, sizeof g_machine);
    if (am_machine_init_with_profile(&g_machine, &am_machine_profile_a500_pal) != AM_OK
            || am_memory_load_rom(&g_machine.memory, k_rom, (uint32_t)sizeof k_rom) != AM_OK
            || am_machine_reset(&g_machine) != AM_OK) { fatal("cannot compose the machine"); }
}

static void side_setup(int new_side, int kind, uint32_t interval, run_t *r)
{
    char path[1024];
    uint32_t f, s;
    uint8_t buf[SECTOR];
    memset(r, 0, sizeof *r);
    g_kind = kind;
    copy_image(kind ? "dio_frag.img" : "dio_base.img", "work.img");
    path_of(path, sizeof path, "work.img");
    bd_open(path);
    g_ks_bd.read = t_bd_read; g_ks_bd.write = t_bd_write; g_ks_bd.failed_lba = NULL; g_ks_bd.dev = &g_bd;
    g_ks_env.print = storage_print; g_ks_env.now_us = ks_now_us; g_ks_env.ctx = NULL;
    g_now = 0; g_devw = 0; g_b = 0; g_gov = 0; g_fail_all = g_fail_grace = 0; g_inj_ins_refuse = g_inj_eject_refuse = 0;
    g_nrecent = 0; g_dirty_since_boundary = 0; g_pending_name = NULL; g_pending_lf = 0; g_last_key[0] = '\0'; g_sel = NULL; g_cur_file = 0;
    g_sd.last_error.code = AM_SD_OK; g_d8_window_open = 1; g_d8_window_swaps = 0; g_linen = 0u; g_cur_swap_op = NULL;
    g_load_ok_in_block = 0; g_inserted_in_block = 0;
    trace_free(&g_tr);
    g_digest = 0;
    for (f = 0; f < NFILE; f++) { for (s = 0; s < NSEC_F; s++) { read_card_sector((int)f, s, buf); g_digest ^= sec_h(g_lba[kind][f][s], buf); } }
    compose_machine();
    memset(&g_disk_medium, 0, sizeof g_disk_medium);
    g_machine.timing.frame = 0u;
    memset(&g_disk_io, 0, sizeof g_disk_io);
    am_disk_io_init(&g_disk_io, &g_disk_medium, &g_ks_card, (uint64_t)AM_KS_FIELD_US);
    memset(&g_swap, 0, sizeof g_swap);
    g_interval_n = interval;
    if (am_disk_swap_init(&g_swap, interval) != AM_DISK_SWAP_OK) { fatal("the swap unit refused its interval"); }
    if (am_disk_io_load(&g_disk_io, AM_KS_DISK_IMAGE, 0u) != 0) { fatal("boot load"); }
    if (am_disk_io_insert(&g_disk_io, &g_machine) != AM_OK) { fatal("boot insert"); }
    g_sel = AM_KS_DISK_IMAGE; g_cur_file = 0;
    (void)new_side;
    record_state(1);
}

static uint64_t hash_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    uint64_t h = 0xcbf29ce484222325ull;
    static uint8_t chunk[1u << 20];
    size_t n;
    if (f == NULL) { fatal("cannot hash the card image"); }
    while ((n = fread(chunk, 1u, sizeof chunk, f)) > 0u) {
        const uint64_t *w = (const uint64_t *)chunk;
        size_t k, nw = n / 8u;
        for (k = 0; k < nw; k++) { h = (h ^ w[k]) * 0x100000001b3ull; h ^= h >> 29; }
        for (k = nw * 8u; k < n; k++) { h = (h ^ chunk[k]) * 0x100000001b3ull; }
    }
    (void)fclose(f);
    return h;
}
/* G6: every sector outside the three files' LBAs is byte-identical to the pristine image */
static int outside_files_identical(void)
{
    char wp[1024], pp[1024];
    FILE *a, *b;
    static uint8_t x[1u << 16], y[1u << 16];
    uint32_t lba = 0u;
    int ok = 1;
    path_of(wp, sizeof wp, "work.img"); path_of(pp, sizeof pp, g_kind ? "dio_frag.img" : "dio_base.img");
    a = fopen(wp, "rb"); b = fopen(pp, "rb");
    if (a == NULL || b == NULL) { fatal("cannot open the images for the G6 comparison"); }
    for (;;) {
        size_t na = fread(x, 1u, sizeof x, a), nb = fread(y, 1u, sizeof y, b), k;
        if (na != nb) { ok = 0; break; }
        for (k = 0; k + SECTOR <= na; k += SECTOR) {
            if (!in_files(lba + (uint32_t)(k / SECTOR)) && memcmp(x + k, y + k, SECTOR) != 0) { ok = 0; }
        }
        lba += (uint32_t)(na / SECTOR);
        if (na < sizeof x) { break; }
    }
    (void)fclose(a); (void)fclose(b);
    return ok;
}

static void run_side(int new_side, int kind, uint32_t interval, const sop_t *ops, size_t nops, run_t *r)
{
    size_t i;
    uint32_t k;
    char path[1024];
    side_setup(new_side, kind, interval, r);
    g_count_cov = !new_side;
    for (i = 0; i < nops; i++) { exec_op(new_side, r, &ops[i]); }
    /* the power cut: the end of the schedule */
    {
        uint32_t c[4]; uint64_t t[3];
        side_counters(c, t);
        tr("STOP b=%u ins=%d retry=%d dirty=%d dg=%016llx", g_b, inserted(), side_retry(), g_dirty_since_boundary, (unsigned long long)g_digest);
        if (!new_side && (g_dirty_since_boundary || side_retry())) { g_cov.stop_pending++; }
        if (inserted() && !g_dirty_since_boundary && !side_retry()) {
            r->stop_card_equal_checked = 1;
            if (!card_equals_medium()) { r->abs_fail = 1; tr("ABS stop: the card differs from the medium with nothing pending"); }
        }
    }
    /* the epilogue: heal the card, 160 boundaries, the card equals the medium */
    g_fail_all = 0; g_fail_grace = 0; g_bd.fail_write_lba = -1;
    for (k = 0; k < 160u; k++) { do_boundary(new_side, r, NULL); }
    if (inserted() && !card_equals_medium()) { r->abs_fail = 1; tr("ABS epilogue: the card differs from the medium after 160 healed boundaries"); }
    if (!outside_files_identical()) { r->abs_fail = 1; tr("ABS G6: a sector outside the loaded files' LBAs changed"); }
    bd_close();
    path_of(path, sizeof path, "work.img");
    r->final_card_hash = hash_file(path);
    tr("FINAL card=%016llx", (unsigned long long)r->final_card_hash);
    g_count_cov = 0;
}

/* ================================================================== comparing two traces */
static int compare(const trace_t *a, const trace_t *b, uint32_t seed, const char *what)
{
    size_t i, n = a->n < b->n ? a->n : b->n;
    for (i = 0; i < n; i++) {
        if (strcmp(a->l[i], b->l[i]) != 0) {
            size_t k;
            printf("  [FAIL] %s seed %u: the traces diverge at record %zu of %zu/%zu\n", what, seed, i, a->n, b->n);
            for (k = (i > 3u ? i - 3u : 0u); k < i; k++) { printf("           = %s\n", a->l[k]); }
            printf("           BASE: %s\n           NEW : %s\n", a->l[i], b->l[i]);
            return 1;
        }
    }
    if (a->n != b->n) {
        printf("  [FAIL] %s seed %u: one trace is a prefix of the other (%zu vs %zu records); next: %s\n", what, seed, a->n, b->n, a->n > b->n ? a->l[n] : b->l[n]);
        return 1;
    }
    return 0;
}

/* the interval for a seed: swept over the whole range 26..120 across the seeds */
static uint32_t interval_of(uint32_t seed) { return 26u + (seed * 7u) % 95u; }

/* a seed: both sides, compared; returns 1 on a divergence or a failed absolute check */
static uint64_t g_tot_boundaries_cmp, g_tot_refused_g;
static int run_seed(uint32_t seed, int dump)
{
    static sop_t ops[NOPS];
    static run_t rb, rn;
    trace_t tb, tn;
    int bad = 0;
    int kind = (int)(seed & 1u);
    uint32_t n = interval_of(seed);
    gen_schedule(seed, ops);
    g_slow_extra_g = 0u; g_inserts_ok = 0u; g_refusal_lines = 0u;
    g_inj_consumed = g_refused_g_removed = g_refused_lines = 0u;
    run_side(0, kind, n, ops, NOPS, &rb);
    tb = g_tr; memset(&g_tr, 0, sizeof g_tr);
    {   uint32_t base_inserts = g_inserts_ok, base_inj = g_inj_consumed, base_refused = g_refused_lines;
        g_inserts_ok = 0u;
        g_inj_consumed = g_refused_g_removed = g_refused_lines = 0u;
        run_side(1, kind, n, ops, NOPS, &rn);
        tn = g_tr; memset(&g_tr, 0, sizeof g_tr);
        /* the fifth intended difference, ASSERTED: one discounted re-anchor per refused-after-load insert, against the injections consumed and the refusals printed */
        if (g_refused_g_removed != g_inj_consumed || g_inj_consumed != base_inj || g_refused_lines != base_refused || base_refused != base_inj) {
            printf("  [FAIL] T-DIFF-Z seed %u: the fifth intended difference does not balance: injections consumed BASE %u NEW %u, refusals printed BASE %u NEW %u, re-anchors discounted %u\n",
                   seed, base_inj, g_inj_consumed, base_refused, g_refused_lines, g_refused_g_removed);
            bad = 1;
        }
        g_tot_refused_g += g_refused_g_removed;
        if (g_inserts_ok != base_inserts) { printf("  [FAIL] T-DIFF-Z seed %u: the sides completed %u and %u inserts\n", seed, base_inserts, g_inserts_ok); bad = 1; }
        if (g_slow_run && g_slow_extra_g != g_inserts_ok) { printf("  [FAIL] T-DIFF-Z seed %u: the slow-insert run removed %u extra re-anchors for %u inserts (want exactly one each)\n", seed, g_slow_extra_g, g_inserts_ok); bad = 1; }
        if (!g_slow_run && g_slow_extra_g != 0u) { printf("  [FAIL] T-DIFF-Z seed %u: an insert took one field in the main run (%u extra re-anchors)\n", seed, g_slow_extra_g); bad = 1; }
    }
    if (g_refusal_lines != 0u) { printf("  [FAIL] T-DIFF-Z seed %u: a gesture was refused in an interval (%u) though none is generated\n", seed, g_refusal_lines); bad = 1; }
    if (dump) { size_t i; for (i = 0; i < tb.n; i++) { printf("B %s\n", tb.l[i]); } for (i = 0; i < tn.n; i++) { printf("N %s\n", tn.l[i]); } }
    bad |= compare(&tb, &tn, seed, "T-DIFF-Z");
    if (rb.abs_fail || rn.abs_fail) { printf("  [FAIL] T-DIFF-Z seed %u: an absolute check failed (BASE %d, NEW %d)\n", seed, rb.abs_fail, rn.abs_fail); bad = 1; }
    if (rb.final_card_hash != rn.final_card_hash) { printf("  [FAIL] T-DIFF-Z seed %u: the final card images differ\n", seed); bad = 1; }
    g_tot_boundaries_cmp += rb.n_boundaries;
    trace_free(&tb); trace_free(&tn);
    return bad;
}

/* ================================================================== T-DIFF-Z-C: a swap that clears a pending retry, constructed */
static int t_diff_c(void)
{
    sop_t c1[16];
    static run_t rb, rn;
    trace_t tb, tn;
    int bad = 0;
    size_t i;
    int wrote = 0;
    /* a failed run is pending (the card fails the write of sector 55); the card heals; the quiet stretch reaches the boundary before the retry
     * field (frame 49); the swap request is taken at frame 50, where the eject's own persistence retries the run, writes it and lets the swap
     * proceed; then an interval with a /KBRST inside; both sides must write sector 55 at the same boundary and complete the swap */
    memset(c1, 0, sizeof c1);
    c1[0].kind = OP_COMMIT;   c1[0].a = 0u; c1[0].b = 55u; c1[0].c = 0x33u;
    c1[1].kind = OP_CARDFAIL; c1[1].a = 0u; c1[1].b = 55u;          /* the single LBA of sector 55 */
    c1[2].kind = OP_BOUNDARY;                                       /* frame 1: the write fails, failures == 1, retry pending */
    c1[3].kind = OP_HEAL;
    c1[4].kind = OP_QUIET;    c1[4].a = 48u;                        /* frames 2..49: below the cadence, nothing is written */
    c1[5].kind = OP_SWAP;     c1[5].a = 0u; c1[5].b = 0u; c1[5].c = 0u;   /* c = 0: a /KBRST inside the interval at its first boundary */
    c1[6].kind = OP_BOUNDARY;                                       /* frame 50: the swap's persistence retries and writes; the swap proceeds */
    c1[7].kind = OP_QUIET;    c1[7].a = 120u;
    g_slow_extra_g = 0u; g_inserts_ok = 0u; g_refusal_lines = 0u;
    g_kind = 0;
    run_side(0, 0, 26u, c1, 8, &rb); tb = g_tr; memset(&g_tr, 0, sizeof g_tr);
    run_side(1, 0, 26u, c1, 8, &rn); tn = g_tr; memset(&g_tr, 0, sizeof g_tr);
    bad |= compare(&tb, &tn, 0u, "T-DIFF-Z-C the swap that clears a pending retry");
    if (rb.abs_fail || rn.abs_fail) { printf("  [FAIL] T-DIFF-Z-C: an absolute check failed\n"); bad = 1; }
    if (rb.final_card_hash != rn.final_card_hash) { printf("  [FAIL] T-DIFF-Z-C: the final card images differ\n"); bad = 1; }
    for (i = 0; i < tb.n; i++) {
        if (strstr(tb.l[i], "REFUSED so they are not lost") != NULL) { printf("  [FAIL] T-DIFF-Z-C: the baseline refused the swap\n"); bad = 1; }
        if (strncmp(tb.l[i], "W b=", 4) == 0 && strstr(tb.l[i], " ok") != NULL) { wrote = 1; }
    }
    if (!wrote) { printf("  [FAIL] T-DIFF-Z-C: the baseline wrote nothing (the construction did not reach its retry)\n"); bad = 1; }
    trace_free(&tb); trace_free(&tn);
    if (bad == 0) { printf("  [PASS] T-DIFF-Z-C: a swap whose own persistence clears a pending retry, with a /KBRST in its interval: the two sides equal\n"); }
    return bad;
}

/* ================================================================== the layout, the images, the driver */
static void build_layouts(void)
{
    static const char *imgs[2] = { "dio_base.img", "dio_frag.img" };
    int k, f;
    uint32_t i, chain[AM_STORAGE_MAX_CLUSTERS + 4];
    memset(g_in_files, 0, sizeof g_in_files);
    for (k = 0; k < 2; k++) {
        fatinfo_t fi; dirent_t am, dk, e;
        fat_parse(imgs[k], &fi);
        if (!fat_find(imgs[k], &fi, fi.root_clus, "AMINDS     ", &am)) { fatal("no /aminds"); }
        if (!fat_find(imgs[k], &fi, am.clus, "DISKS      ", &dk)) { fatal("no /aminds/disks"); }
        for (f = 0; f < NFILE; f++) {
            uint32_t n;
            if (!fat_find(imgs[k], &fi, dk.clus, k_sfn[f], &e)) { fatal("a diskette is missing from the image"); }
            n = fat_chain(imgs[k], &fi, e.clus, chain, AM_STORAGE_MAX_CLUSTERS + 4u);
            if (n != NSEC_F || fi.spc != 1u) { fatal("a diskette's chain is not 1,760 one-sector clusters"); }
            for (i = 0; i < NSEC_F; i++) {
                uint32_t lba = clus_sect(&fi, chain[i]);
                g_lba[k][f][i] = lba;
                if (lba >= 131072u) { fatal("a diskette sector is beyond the bitmap"); }
                g_in_files[k][lba >> 3] = (uint8_t)(g_in_files[k][lba >> 3] | (1u << (lba & 7u)));
            }
        }
    }
}
static void sha_check(void)
{
    if (strcmp(R0525_SWAP_PIN_SHA256, R0525_PINNED_SWAP_SHA256) != 0) {
        printf("  [FAIL] R0525's ref/ks_disk_swap_r0525.inc has sha256 %s, the pinned reference is %s\n", R0525_SWAP_PIN_SHA256, R0525_PINNED_SWAP_SHA256);
        exit(1);
    }
}
static void print_cov(const char *prefix)
{
    printf("%scoverage: boundaries=%llu interval_boundaries=%llu commits=%llu card_fail_writes=%llu dev_ok_writes=%llu retry_wrote=%llu refused_swap=%llu load_failed=%llu insert_refused=%llu "
           "eject_refused=%llu swap_unpub_edits=%llu swaps_done=%llu edit_restore=%llu revert=%llu revert_after_fail=%llu gen_nonet_pending=%llu partial=%llu "
           "frag_split=%llu stop_pending=%llu kbrst=%llu interval_kbrst=%llu swap_cleared_retry=%llu\n", prefix,
           (unsigned long long)g_cov.boundaries, (unsigned long long)g_cov.interval_boundaries, (unsigned long long)g_cov.commits, (unsigned long long)g_cov.card_fail_writes,
           (unsigned long long)g_cov.dev_ok_writes, (unsigned long long)g_cov.retry_wrote, (unsigned long long)g_cov.refused_swap, (unsigned long long)g_cov.load_failed,
           (unsigned long long)g_cov.insert_refused, (unsigned long long)g_cov.eject_refused, (unsigned long long)g_cov.swap_unpub_edits, (unsigned long long)g_cov.swaps_done,
           (unsigned long long)g_cov.edit_restore, (unsigned long long)g_cov.revert, (unsigned long long)g_cov.revert_after_fail, (unsigned long long)g_cov.gen_nonet_pending,
           (unsigned long long)g_cov.partial, (unsigned long long)g_cov.frag_split, (unsigned long long)g_cov.stop_pending, (unsigned long long)g_cov.kbrst,
           (unsigned long long)g_cov.interval_kbrst, (unsigned long long)g_cov.swap_cleared_retry);
}
#define COV_FIELDS 22
static void cov_ptrs(uint64_t *out[COV_FIELDS])
{
    uint64_t *p[COV_FIELDS] = { &g_cov.boundaries, &g_cov.interval_boundaries, &g_cov.commits, &g_cov.card_fail_writes, &g_cov.dev_ok_writes, &g_cov.retry_wrote, &g_cov.refused_swap,
        &g_cov.load_failed, &g_cov.insert_refused, &g_cov.eject_refused, &g_cov.swap_unpub_edits, &g_cov.swaps_done, &g_cov.edit_restore, &g_cov.revert, &g_cov.revert_after_fail,
        &g_cov.gen_nonet_pending, &g_cov.partial, &g_cov.frag_split, &g_cov.stop_pending, &g_cov.kbrst, &g_cov.interval_kbrst, &g_cov.swap_cleared_retry };
    memcpy(out, p, sizeof p);
}

/* seeds lo..hi, sharded (each shard its own work directory and copies of the pristine images); returns 1 on a divergence */
static int run_range(uint32_t lo, uint32_t hi, int dump, int shards, const char *base_dir)
{
    char cmd[6000];
    uint32_t seed;
    int bad = 0;
    if (dump || shards == 1 || hi - lo < 4u) {
        for (seed = lo; seed <= hi; seed++) { bad |= run_seed(seed, dump); }
        printf("  T-DIFF-Z: seeds %u..%u, %llu boundaries compared\n", lo, hi, (unsigned long long)g_tot_boundaries_cmp);
    } else {
        int k;
        pid_t pids[16];
        uint64_t *cp[COV_FIELDS];
        uint64_t tot_b = 0;
        if (shards > 16) { shards = 16; }
        fflush(stdout);
        for (k = 0; k < shards; k++) {
            pid_t p = fork();
            if (p < 0) { fatal("fork"); }
            if (p == 0) {
                char shard[1100], res[1200];
                uint64_t *cq[COV_FIELDS];
                int i, sbad = 0;
                FILE *rf;
                snprintf(shard, sizeof shard, "%s/shard%d", base_dir, k);
                snprintf(cmd, sizeof cmd, "mkdir -p '%s' && cp --sparse=always -f '%s/dio_base.img' '%s/dio_frag.img' '%s/'", shard, base_dir, base_dir, shard);
                run_shell(cmd, "cannot prepare a shard directory");
                if (strlen(shard) >= sizeof g_dir) { fatal("the shard directory name is too long"); }
                memcpy(g_dir, shard, strlen(shard) + 1u);
                cov_ptrs(cq);
                for (i = 0; i < COV_FIELDS; i++) { *cq[i] = 0u; }
                g_tot_boundaries_cmp = 0u;
                for (seed = lo + (uint32_t)k; seed <= hi; seed += (uint32_t)shards) { sbad |= run_seed(seed, 0); }
                fflush(stdout);
                snprintf(res, sizeof res, "%s/result", shard);
                rf = fopen(res, "w");
                if (rf == NULL) { _exit(3); }
                fprintf(rf, "%d %llu", sbad, (unsigned long long)g_tot_boundaries_cmp);
                for (i = 0; i < COV_FIELDS; i++) { fprintf(rf, " %llu", (unsigned long long)*cq[i]); }
                fprintf(rf, "\n");
                (void)fclose(rf);
                _exit(sbad ? 1 : 0);
            }
            pids[k] = p;
        }
        cov_ptrs(cp);
        for (k = 0; k < shards; k++) {
            int st = 0, i;
            char res[1200];
            FILE *rf;
            (void)waitpid(pids[k], &st, 0);
            snprintf(res, sizeof res, "%s/shard%d/result", base_dir, k);
            rf = fopen(res, "r");
            if (rf == NULL) { printf("  [FAIL] shard %d produced no result\n", k); bad = 1; continue; }
            {
                int sb; unsigned long long tb, v;
                if (fscanf(rf, "%d %llu", &sb, &tb) != 2) { printf("  [FAIL] shard %d result unreadable\n", k); bad = 1; }
                else { bad |= sb; tot_b += tb; }
                for (i = 0; i < COV_FIELDS; i++) { if (fscanf(rf, "%llu", &v) == 1) { *cp[i] += v; } }
            }
            (void)fclose(rf);
            if (!WIFEXITED(st) || WEXITSTATUS(st) > 1) { printf("  [FAIL] shard %d exited abnormally (%d)\n", k, st); bad = 1; }
        }
        printf("  T-DIFF-Z: seeds %u..%u in %d shards, %llu boundaries compared\n", lo, hi, shards, (unsigned long long)tot_b);
    }
    return bad;
}
static int coverage_nonzero(void)
{
    uint64_t *cp[COV_FIELDS];
    int i, z = 0;
    cov_ptrs(cp);
    for (i = 0; i < COV_FIELDS; i++) { if (*cp[i] == 0u) { z++; } }
    return z;
}

int main(int argc, char **argv)
{
    uint32_t lo = 1u, hi = 400u;
    int dump = 0, bad = 0, shards;
    enum { MODE_ALL, MODE_MAIN, MODE_SLOW, MODE_NOSWAP } mode = MODE_ALL;
    const char *sh_env = getenv("DIO_SHARDS");
    char cmd[6000], base_dir[1024];
    sha_check();
    if (argc >= 3 && strcmp(argv[1], "--dump") == 0) { lo = hi = (uint32_t)atoi(argv[2]); dump = 1; mode = MODE_MAIN; }
    else if (argc >= 4 && strcmp(argv[1], "--slow") == 0) { lo = (uint32_t)atoi(argv[2]); hi = (uint32_t)atoi(argv[3]); mode = MODE_SLOW; }
    else if (argc >= 4 && strcmp(argv[1], "--noswap") == 0) { lo = (uint32_t)atoi(argv[2]); hi = (uint32_t)atoi(argv[3]); mode = MODE_NOSWAP; }
    else if (argc >= 3) { lo = (uint32_t)atoi(argv[1]); hi = (uint32_t)atoi(argv[2]); mode = MODE_MAIN; }
    shards = sh_env ? atoi(sh_env) : 4;
    if (shards < 1) { shards = 1; }
    printf("=== R0529 T-DIFF-Z: R0525's frozen swap against the new one, the guest quiet in the interval, over the real storage unit and real FAT images ===\n");
    harness_begin();                                           /* R0463's payloads and images, through the pinned tools */
    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_DIO_IMAGE_GENERATOR, g_dir);
    run_shell(cmd, "make_disk_io_images.sh could not build the two further diskettes");
    snprintf(base_dir, sizeof base_dir, "%s", g_dir);
    build_layouts();
    if (mode == MODE_ALL || mode == MODE_MAIN) {
        g_slow_run = 0; g_no_swap = 0;
        bad |= t_diff_c();
        bad |= run_range(lo, hi, dump, shards, base_dir);
        print_cov("  ");
        if (!dump && (hi - lo + 1u) >= 100u) {
            int z = coverage_nonzero();
            if (z) { printf("  [FAIL] T-DIFF-Z: %d coverage counter(s) are zero - the run is not a pass\n", z); bad = 1; }
            else   { printf("  [PASS] T-DIFF-Z: every coverage counter is non-zero\n"); }
        }
        if (bad) { printf("  [FAIL] R0529 T-DIFF-Z: a divergence or a failed check - this is NOT repaired in code: it returns the release to Gate 1 and Gate 2 (ADR-0071 D12)\n"); return 1; }
        printf("  [PASS] R0529 T-DIFF-Z: no divergence outside the normalisation, nothing excluded, nothing fed\n");
    }
    if (mode == MODE_ALL || mode == MODE_SLOW) {
        uint32_t slo = (mode == MODE_ALL) ? 1u : lo, shi = (mode == MODE_ALL) ? 20u : hi;
        int sb;
        memset(&g_cov, 0, sizeof g_cov);
        g_slow_run = 1; g_no_swap = 0; g_tot_boundaries_cmp = 0u;
        sb = run_range(slo, shi, 0, shards, base_dir);
        if (sb) { printf("  [FAIL] R0529 T-DIFF-Z slow insert: a divergence (seeds %u..%u)\n", slo, shi); return 1; }
        printf("  [PASS] R0529 T-DIFF-Z slow insert: with an insert of 25,000 us (one field and more) the new side re-anchors the governor exactly once more per insert and nothing else differs (seeds %u..%u)\n", slo, shi);
        g_slow_run = 0;
    }
    if (mode == MODE_ALL || mode == MODE_NOSWAP) {
        uint32_t nlo = (mode == MODE_ALL) ? 1u : lo, nhi = (mode == MODE_ALL) ? 100u : hi;
        int nb;
        memset(&g_cov, 0, sizeof g_cov);
        g_slow_run = 0; g_no_swap = 1; g_tot_boundaries_cmp = 0u;
        nb = run_range(nlo, nhi, 0, shards, base_dir);
        if (nb) { printf("  [FAIL] R0529 T-DIFF-Z no swap: the two builds' persistence diverged (seeds %u..%u)\n", nlo, nhi); return 1; }
        if (g_cov.swaps_done != 0u || g_cov.dev_ok_writes == 0u) { printf("  [FAIL] R0529 T-DIFF-Z no swap: the run swapped (%llu) or wrote nothing\n", (unsigned long long)g_cov.swaps_done); return 1; }
        printf("  [PASS] R0529 T-DIFF-Z no swap: with the swap probability zero the two builds' persistence is identical (seeds %u..%u)\n", nlo, nhi);
        g_no_swap = 0;
    }
    return 0;
}
