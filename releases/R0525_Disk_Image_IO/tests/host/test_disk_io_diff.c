/*
 * test_disk_io_diff.c - R0525's T-DIFF and T-DIFF-C (ADR-0068 Amendment A2.D6, specs/disk_io.md Sec 6):
 * THE DIFFERENTIAL PERSISTENCE HARNESS against HEAD's code. The Gate 3 ACCEPTANCE OBLIGATION of A2:
 * "the same device writes (LBA, count, bytes) in the same order at the same boundaries, and the same swap
 * outcomes, prints and counters, as today's code" - everything compared, nothing carved out, nothing fed to
 * the reference. A divergence found here is NOT repaired in code: it returns the release to Gate 1 and Gate 2.
 *
 * WHAT IS COMPARED. HEAD's disk code - ks_write_through_arm, ks_sector_differs, ks_write_through and
 * ks_disk_swap, extracted VERBATIM from src/hal/rpi4/main.c at the pinned tree into ref/ks_disk_head.inc (its
 * sha256 is recomputed by CMake at configure time and pinned below: a copy whose hash differs fails the
 * start-up) - against the NEW code: src/hal/am_disk_io.c plus the driver functions the BOARD itself carries,
 * ks_card_write, ks_card_load, ks_persist and ks_disk_swap, extracted at BUILD time from the tree's own main.c
 * (extract_new_driver.sh; the build fails if a name is missing), so what runs is the board's own sequencing
 * text. Both sides are compiled against ONE prelude that supplies what main.c supplies (recorders for
 * uart0_puts and ks_sd_error, a counting gov_prime, a deterministic clock, g_ks_bd / g_ks_env over the REAL
 * STORAGE UNIT, the REAL machine layer for insert and eject). The two machine-facing calls and the storage
 * unit's load and write are wrapped to record and to inject one-shot faults at the machine API (a refused
 * insert, a refused eject); the wrappers forward to the real functions.
 *
 * THE CARD is the real storage unit (am_storage_rpi4.c, FatFs, SHA-256) over R0463's file-backed block device
 * and real FAT images built by the pinned independent tools: R0463's base.img (contiguous) and frag.img
 * (fragmented), each with two further synthetic diskettes added by make_disk_io_images.sh. The storage unit
 * holds one loaded-file record, so the two sides run one after the other on separate copies of the card image,
 * from the SAME schedule, and their TRACES are compared.
 *
 * THE SCHEDULE (seeds 1..400, 3,000 operations per seed, a fixed LCG; generated once, replayed on both sides):
 * commit (a single sector, an eleven-sector track, scattered sectors), rewrite_same, edit_and_restore,
 * revert_to_card (restore a recently written sector to the content the card holds - read by this harness
 * independently of the unit - while a failure is outstanding too), boundary (the disk part of one ks_field:
 * the swap block if a request is pending, then HEAD's ks_write_through() / the new publish + ks_persist),
 * swap (a request for one of the other two images, with a failed load, a refused insert or a refused eject
 * injected), card_fail / card_heal (a single LBA of the loaded file, the whole card, a card that dies after k
 * writes), /KBRST (the machine's frame count rewound to 0, as am_machine_reset does) and quiet stretches that
 * run the retry cadence. The power cut is the end of the schedule; a 160-boundary epilogue then heals the card
 * and requires the card to equal the medium. The decoder's effect is PLAYED between boundaries (bytes and
 * generation, one generation++ per changed sector, as decode_run does); the pending-track-at-eject case is
 * covered by edits applied before a swap's eject and by T-G4 (i) through the real drive.
 *
 * RECORDED PER RUN AND COMPARED, in order: every device write (boundary index, LBA, count, FNV of the bytes,
 * ok or FAIL), every load (name, status, FNV of the loaded buffer), every printed line (the swap's [R0479]
 * lines and the storage unit's storage: lines, the digits after stop= masked), every governor re-anchor, and,
 * at every boundary at which any of them changes, whether a diskette is inserted, the selected name, the seven
 * counters and the card's digest over the three files' LBAs; at the end the whole card image.
 * The prelude's frame count is advanced once per boundary and REWOUND TO 0 by /KBRST; both sides read it (HEAD
 * live, as today; the new side through publish) - the real phase, not an equalised one.
 *
 * COVERAGE COUNTERS must all be non-zero or the run is not a pass; they are printed.
 *
 * T-DIFF-C: the two corners the blind review found, constructed: (1) the revert corner, (2) the retry-trigger
 * corner - the two sides required equal, and HEAD's own results asserted as the expectations.
 *
 *   test_disk_io_diff                 seeds 1..400 (DIO_SHARDS processes, default 4)
 *   test_disk_io_diff LO HI           seeds LO..HI
 *   test_disk_io_diff --dump SEED     both traces of one seed on stdout
 */
#include "../../../R0463_SD_Storage_Path/tests/host/storage_host_harness.h"
#include "aminds/am_machine.h"
#include <stdarg.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>

#ifndef R0525_HEAD_DISK_SHA256
#error "R0525_HEAD_DISK_SHA256 must be the sha256 CMake computed over ref/ks_disk_head.inc"
#endif
#define R0525_PINNED_HEAD_SHA256 "6f5550e44cb6487127cebb0d891249fe708b24f4805de75a68e51b6b9223a6d3"
#ifndef DIO_UNIT_C
#define DIO_UNIT_C "hal/am_disk_io.c"
#endif
#ifndef DIO_HEAD_INC
#define DIO_HEAD_INC "ref/ks_disk_head.inc"
#endif
#ifndef DIO_NEW_INC
#error "DIO_NEW_INC must name the driver text extract_new_driver.sh wrote"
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
static am_storage_medium_view_t g_ks_view;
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

/* ---- coverage (counted on the HEAD side) ---- */
static struct {
    uint64_t card_fail_writes, retry_wrote, refused_swap, load_failed, insert_refused, eject_refused, swap_unpub_edits,
             edit_restore, revert, revert_after_fail, gen_nonet_pending, partial, frag_split, stop_pending,
             swaps_done, dev_ok_writes, boundaries, commits, kbrst, long_stop_gov;
} g_cov;
static int g_count_cov;                        /* only the HEAD side counts */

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
    return rc;
}
static am_status_t t_machine_insert(am_machine_t *m, am_disk_medium_t *md)
{
    if (g_inj_ins_refuse) { g_inj_ins_refuse = 0; return AM_ERROR_INVALID_ARGUMENT; }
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
static void uart0_puts(const char *s)
{
    tr("P b=%u %s", g_b, s);
    if (g_count_cov) {
        if (strstr(s, "REFUSED so they are not lost")) { g_cov.refused_swap++; }
        if (strstr(s, "insert refused")) { g_cov.insert_refused++; }
        if (strstr(s, "load failed")) { g_cov.load_failed++; }
        if (strstr(s, "eject refused")) { g_cov.eject_refused++; }
    }
}
static void *kbd_input_disk_select(void) { return NULL; }
static int cur_file_of(const char *n) { return n[0] == 'S' ? 0 : (n[4] == 'B' ? 1 : 2); }
static int am_disk_select_set_current(void *p, const char *n)
{
    (void)p;
    g_sel = n;
    g_cur_file = cur_file_of(n);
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

/* ================================================================== the unit and the two sides' text */
#include DIO_UNIT_C
static am_disk_io_t g_disk_io;

#define ks_disk_swap head_ks_disk_swap
#include DIO_HEAD_INC
#undef ks_disk_swap

#define ks_disk_swap new_ks_disk_swap
#include DIO_NEW_INC
#undef ks_disk_swap

/* ================================================================== the two sides' accessors */
static int  side_retry(int head) { return head ? g_wt_retry : am_disk_io_retry_pending(&g_disk_io); }
static void side_counters(int head, uint32_t c[4], uint64_t t[3])
{
    if (head) {
        c[0] = g_wt_commits; c[1] = g_wt_sectors; c[2] = g_wt_failures; c[3] = g_wt_long_stops;
        t[0] = g_wt_max_stop_us; t[1] = g_wt_first_stop_us; t[2] = g_wt_last_stop_us;
    } else {
        am_disk_io_stats_t s;
        am_disk_io_stats(&g_disk_io, &s);
        c[0] = s.commits; c[1] = s.sectors; c[2] = s.failures; c[3] = s.long_stops;
        t[0] = s.max_stop_us; t[1] = s.first_stop_us; t[2] = s.last_stop_us;
    }
}

/* ================================================================== the schedule */
typedef struct { uint8_t kind; uint32_t a, b, c; } sop_t;
enum { OP_BOUNDARY, OP_COMMIT, OP_REWRITE, OP_EDITRESTORE, OP_REVERT, OP_SWAP, OP_CARDFAIL, OP_HEAL, OP_KBRST, OP_QUIET, OP_INSREFUSE, OP_EJREFUSE };
static uint64_t g_rs;
static uint32_t rnd(void) { g_rs = g_rs * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(g_rs >> 33); }
#define NOPS 3000u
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
        else if (r < 705u) { o->kind = OP_SWAP; o->b = (rnd() % 5u == 0u); }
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
static void record_state(int head, int force)
{
    uint32_t c[4]; uint64_t t[3]; char key[400];
    side_counters(head, c, t);
    snprintf(key, sizeof key, "ins=%d sel=%s c=%u,%u,%u,%u m=%llu,%llu,%llu gov=%u dg=%016llx", inserted(), g_sel ? g_sel : "-", c[0], c[1], c[2], c[3],
             (unsigned long long)t[0], (unsigned long long)t[1], (unsigned long long)t[2], g_gov, (unsigned long long)g_digest);
    if (force || strcmp(key, g_last_key) != 0) {          /* recorded when anything but the boundary index changed; the line carries the index */
        tr("T b=%u %s", g_b, key);
        snprintf(g_last_key, sizeof g_last_key, "%s", key);
    }
}

static void do_boundary(int head, run_t *r)
{
    const char *want = g_pending_name;
    uint32_t okw0;
    int retry_before = 0, gen_unmoved = 0, cadence = 0;
    g_b++;
    g_machine.timing.frame++;
    g_boundary_ok_writes = 0;
    if (head) { retry_before = g_wt_retry; gen_unmoved = (g_disk_medium.generation == g_wt_generation); cadence = (g_machine.timing.frame % 50u) == 0u; }
    if (want != NULL) {
        g_pending_name = NULL;
        if (g_count_cov && g_dirty_since_boundary) { g_cov.swap_unpub_edits++; }
        if (g_pending_lf) { g_bd.fail_read_lba = (int)g_lba[g_kind][cur_file_of(want)][0]; g_sd.last_error.code = 3; }
        if (head) { head_ks_disk_swap(&g_machine, want); } else { new_ks_disk_swap(&g_machine, want); }
        g_bd.fail_read_lba = -1; g_sd.last_error.code = AM_SD_OK; g_pending_lf = 0;
        g_inj_ins_refuse = 0; g_inj_eject_refuse = 0;
        if (g_count_cov && inserted()) { g_cov.swaps_done++; }
    }
    okw0 = g_boundary_ok_writes;
    if (head) { ks_write_through(); } else { am_disk_io_publish(&g_disk_io, &g_machine); ks_persist(); }
    if (head && want == NULL && retry_before && gen_unmoved && cadence && g_boundary_ok_writes > okw0) { g_cov.retry_wrote++; }
    g_dirty_since_boundary = 0;
    if (g_count_cov) { g_cov.boundaries++; }
    r->n_boundaries++;
    if (r->nb < 1024u) {
        uint32_t c[4]; uint64_t t[3];
        side_counters(head, c, t);
        r->fail_at[r->nb++] = c[2];
    }
    record_state(head, 0);
}

static void exec_op(int head, run_t *r, const sop_t *o)
{
    uint32_t i, s, n;
    switch (o->kind) {
    case OP_BOUNDARY: do_boundary(head, r); break;
    case OP_QUIET: for (i = 0; i < o->a; i++) { do_boundary(head, r); } break;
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
        if (g_count_cov) { g_cov.edit_restore++; if (head && g_wt_retry) { g_cov.gen_nonet_pending++; } }
        g_dirty_since_boundary = 1;
        break;
    case OP_REVERT:
        if (!inserted()) { break; }
        { uint8_t cardbuf[SECTOR];
          s = g_nrecent ? g_recent[(o->b % (g_nrecent < 16u ? g_nrecent : 16u))] : (o->b % NSEC_F);
          read_card_sector(g_cur_file, s, cardbuf);
          if (memcmp(cardbuf, &g_disk_medium.bytes[s * SECTOR], SECTOR) != 0) {
              memcpy(&g_disk_medium.bytes[s * SECTOR], cardbuf, SECTOR); g_disk_medium.generation++;
              if (g_count_cov) { g_cov.revert++; if (head && g_wt_retry) { g_cov.revert_after_fail++; } }
              g_dirty_since_boundary = 1;
          } }
        break;
    case OP_SWAP: g_pending_name = k_names[(g_cur_file + 1 + (int)(o->a % 2u)) % NFILE]; g_pending_lf = (int)o->b; break;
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

static void side_setup(int head, int kind, run_t *r)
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
    g_sd.last_error.code = AM_SD_OK; g_d8_window_open = 1; g_d8_window_swaps = 0;
    trace_free(&g_tr);
    g_digest = 0;
    for (f = 0; f < NFILE; f++) { for (s = 0; s < NSEC_F; s++) { read_card_sector((int)f, s, buf); g_digest ^= sec_h(g_lba[kind][f][s], buf); } }
    compose_machine();
    memset(&g_disk_medium, 0, sizeof g_disk_medium);
    g_machine.timing.frame = 0u;
    if (head) {
        memset(g_disk_shadow, 0, sizeof g_disk_shadow);
        g_wt_generation = g_wt_commits = g_wt_sectors = g_wt_failures = 0u; g_wt_armed = 0; g_wt_retry = 0;
        g_wt_max_stop_us = g_wt_first_stop_us = g_wt_last_stop_us = 0u; g_wt_long_stops = 0u;
        g_ks_view.bytes = g_disk_medium.bytes; g_ks_view.generation = &g_disk_medium.generation; g_ks_view.quiet = NULL; g_ks_view.quiet_ctx = NULL;
        if (am_storage_load(&g_ks_bd, &g_ks_env, AM_KS_DISK_IMAGE, &g_ks_view, 0u) != AM_STORAGE_OK) { fatal("HEAD boot load"); }
        if (am_machine_disk_insert(&g_machine, &g_disk_medium) != AM_OK) { fatal("HEAD boot insert"); }
        ks_write_through_arm();
    } else {
        memset(&g_disk_io, 0, sizeof g_disk_io);
        am_disk_io_init(&g_disk_io, &g_disk_medium, &g_ks_card, (uint64_t)AM_KS_FIELD_US);
        if (am_disk_io_load(&g_disk_io, AM_KS_DISK_IMAGE, 0u) != 0) { fatal("new boot load"); }
        if (am_disk_io_insert(&g_disk_io, &g_machine) != AM_OK) { fatal("new boot insert"); }
    }
    g_sel = AM_KS_DISK_IMAGE; g_cur_file = 0;
    record_state(head, 1);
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

static void run_side(int head, int kind, const sop_t *ops, size_t nops, run_t *r)
{
    size_t i;
    uint32_t k;
    char path[1024];
    side_setup(head, kind, r);
    g_count_cov = head;
    for (i = 0; i < nops; i++) { exec_op(head, r, &ops[i]); }
    /* the power cut: the end of the schedule */
    {
        uint32_t c[4]; uint64_t t[3];
        side_counters(head, c, t);
        tr("STOP b=%u ins=%d retry=%d dirty=%d dg=%016llx", g_b, inserted(), side_retry(head), g_dirty_since_boundary, (unsigned long long)g_digest);
        if (head && (g_dirty_since_boundary || g_wt_retry)) { g_cov.stop_pending++; }
        if (inserted() && !g_dirty_since_boundary && !side_retry(head)) {
            r->stop_card_equal_checked = 1;
            if (!card_equals_medium()) { r->abs_fail = 1; tr("ABS stop: the card differs from the medium with nothing pending"); }
        }
    }
    /* the epilogue: heal the card, 160 boundaries, the card equals the medium */
    g_fail_all = 0; g_fail_grace = 0; g_bd.fail_write_lba = -1;
    for (k = 0; k < 160u; k++) { do_boundary(head, r); }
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
            printf("           HEAD: %s\n           NEW : %s\n", a->l[i], b->l[i]);
            return 1;
        }
    }
    if (a->n != b->n) {
        printf("  [FAIL] %s seed %u: one trace is a prefix of the other (%zu vs %zu records); next: %s\n", what, seed, a->n, b->n, a->n > b->n ? a->l[n] : b->l[n]);
        return 1;
    }
    return 0;
}

/* a seed: both sides, compared; returns 1 on a divergence or a failed absolute check */
static uint64_t g_tot_boundaries_cmp;
static int run_seed(uint32_t seed, int dump)
{
    static sop_t ops[NOPS];
    static run_t rh, rn;
    trace_t th, tn;
    int bad = 0;
    int kind = (int)(seed & 1u);
    gen_schedule(seed, ops);
    run_side(1, kind, ops, NOPS, &rh);
    th = g_tr; memset(&g_tr, 0, sizeof g_tr);
    run_side(0, kind, ops, NOPS, &rn);
    tn = g_tr; memset(&g_tr, 0, sizeof g_tr);
    if (dump) { size_t i; for (i = 0; i < th.n; i++) { printf("H %s\n", th.l[i]); } for (i = 0; i < tn.n; i++) { printf("N %s\n", tn.l[i]); } }
    bad |= compare(&th, &tn, seed, "T-DIFF");
    if (rh.abs_fail || rn.abs_fail) { printf("  [FAIL] T-DIFF seed %u: an absolute check failed (HEAD %d, NEW %d)\n", seed, rh.abs_fail, rn.abs_fail); bad = 1; }
    if (rh.final_card_hash != rn.final_card_hash) { printf("  [FAIL] T-DIFF seed %u: the final card images differ\n", seed); bad = 1; }
    g_tot_boundaries_cmp += rh.n_boundaries;
    trace_free(&th); trace_free(&tn);
    return bad;
}

/* ================================================================== T-DIFF-C: the two corners, constructed */
static int corner_run(const char *what, const sop_t *ops, size_t n, run_t *rh, run_t *rn)
{
    trace_t th, tn;
    int bad = 0;
    g_kind = 0;
    run_side(1, 0, ops, n, rh); th = g_tr; memset(&g_tr, 0, sizeof g_tr);
    run_side(0, 0, ops, n, rn); tn = g_tr; memset(&g_tr, 0, sizeof g_tr);
    bad |= compare(&th, &tn, 0u, what);
    if (rh->abs_fail || rn->abs_fail) { printf("  [FAIL] %s: an absolute check failed\n", what); bad = 1; }
    if (rh->final_card_hash != rn->final_card_hash) { printf("  [FAIL] %s: the final card images differ\n", what); bad = 1; }
    {   /* HEAD's own results, asserted */
        size_t i; int swapped = 0;
        for (i = 0; i < th.n; i++) { if (strstr(th.l[i], "[R0479] inserted:") != NULL) { swapped = 1; } }
        if (!strcmp(what, "T-DIFF-C (1) the revert corner")) {
            if (!swapped) { printf("  [FAIL] %s: HEAD's swap did not proceed\n", what); bad = 1; }
            for (i = 0; i < th.n; i++) { if (strstr(th.l[i], "REFUSED so they are not lost") != NULL) { printf("  [FAIL] %s: HEAD refused the swap\n", what); bad = 1; } }
        }
    }
    trace_free(&th); trace_free(&tn);
    return bad;
}
static int t_diff_c(void)
{
    sop_t c1[16], c2[16];
    static run_t rh, rn;
    int bad = 0;
    /* (1) the revert corner: the card fails the writes of sector S; the guest commits S; the guest restores S to what the
     * card holds; with the card still failing both sides attempt nothing at the retry field and a swap proceeds on both;
     * after the card heals neither writes S. */
    memset(c1, 0, sizeof c1);
    c1[0].kind = OP_COMMIT;   c1[0].a = 0u; c1[0].b = 77u; c1[0].c = 0x5Au;
    c1[1].kind = OP_CARDFAIL; c1[1].a = 0u; c1[1].b = 77u;          /* the single LBA of sector 77 */
    c1[2].kind = OP_BOUNDARY;                                       /* the write fails: failures == 1 */
    c1[3].kind = OP_REVERT;   c1[3].b = 0u;                         /* S restored to the card's content */
    c1[4].kind = OP_BOUNDARY;                                       /* nothing to write on either side */
    c1[5].kind = OP_QUIET;    c1[5].a = 60u;                        /* crosses the retry field (frame 50) with the card still failing */
    c1[6].kind = OP_SWAP;     c1[6].a = 0u; c1[6].b = 0u;
    c1[7].kind = OP_BOUNDARY;                                       /* the swap proceeds */
    c1[8].kind = OP_HEAL;
    c1[9].kind = OP_QUIET;    c1[9].a = 120u;
    bad |= corner_run("T-DIFF-C (1) the revert corner", c1, 10, &rh, &rn);
    {   /* HEAD's own results: one failed device write (the first boundary's), nothing attempted afterwards, no write of sector 77 either */
        if (rh.nb < 70u || rh.fail_at[0] != 1u || rh.fail_at[1] != 1u || rh.fail_at[62] != 1u || rh.fail_at[rh.nb - 1u] != 1u) {
            printf("  [FAIL] T-DIFF-C (1): HEAD's failures counter is not 1 from the first boundary to the last (no attempt at the retry field)\n"); bad = 1;
        }
    }
    /* (2) the retry-trigger corner: a run is pending after a failure; the guest edits another sector and restores it inside
     * one window (a generation move with no net change) at a field that is not a cadence multiple: both sides attempt the
     * pending run at that boundary (failures + 1 while the card still fails) and, with the card healed, write it. */
    memset(c2, 0, sizeof c2);
    c2[0].kind = OP_COMMIT;   c2[0].a = 0u; c2[0].b = 55u; c2[0].c = 0x33u;
    c2[1].kind = OP_CARDFAIL; c2[1].a = 0u; c2[1].b = 55u;
    c2[2].kind = OP_BOUNDARY;                                       /* frame 1: the write fails, failures == 1, retry pending */
    c2[3].kind = OP_EDITRESTORE; c2[3].b = 300u; c2[3].c = 0x44u;   /* another sector: no net change */
    c2[4].kind = OP_BOUNDARY;                                       /* frame 2, not a multiple of 50: HEAD scans (generation moved) */
    c2[5].kind = OP_HEAL;
    c2[6].kind = OP_QUIET;    c2[6].a = 60u;                        /* the cadence writes the run */
    bad |= corner_run("T-DIFF-C (2) the retry-trigger corner", c2, 7, &rh, &rn);
    if (rh.fail_at[0] != 1u || rh.fail_at[1] != 2u) { printf("  [FAIL] T-DIFF-C (2): HEAD's failures counter after the two boundaries is %u,%u, want 1,2 (the pending run attempted at the no-net-change boundary)\n", rh.fail_at[0], rh.fail_at[1]); bad = 1; }
    if (bad == 0) { printf("  [PASS] T-DIFF-C: the revert corner and the retry-trigger corner, the two sides equal and HEAD's own results as expected\n"); }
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
    if (strcmp(R0525_HEAD_DISK_SHA256, R0525_PINNED_HEAD_SHA256) != 0) {
        printf("  [FAIL] ref/ks_disk_head.inc has sha256 %s, the pinned reference is %s\n", R0525_HEAD_DISK_SHA256, R0525_PINNED_HEAD_SHA256);
        exit(1);
    }
}
static void print_cov(const char *prefix)
{
    printf("%scoverage: boundaries=%llu commits=%llu card_fail_writes=%llu dev_ok_writes=%llu retry_wrote=%llu refused_swap=%llu load_failed=%llu insert_refused=%llu "
           "eject_refused=%llu swap_unpub_edits=%llu swaps_done=%llu edit_restore=%llu revert=%llu revert_after_fail=%llu gen_nonet_pending=%llu partial=%llu "
           "frag_split=%llu stop_pending=%llu kbrst=%llu\n", prefix,
           (unsigned long long)g_cov.boundaries, (unsigned long long)g_cov.commits, (unsigned long long)g_cov.card_fail_writes, (unsigned long long)g_cov.dev_ok_writes,
           (unsigned long long)g_cov.retry_wrote, (unsigned long long)g_cov.refused_swap, (unsigned long long)g_cov.load_failed, (unsigned long long)g_cov.insert_refused,
           (unsigned long long)g_cov.eject_refused, (unsigned long long)g_cov.swap_unpub_edits, (unsigned long long)g_cov.swaps_done, (unsigned long long)g_cov.edit_restore,
           (unsigned long long)g_cov.revert, (unsigned long long)g_cov.revert_after_fail, (unsigned long long)g_cov.gen_nonet_pending, (unsigned long long)g_cov.partial,
           (unsigned long long)g_cov.frag_split, (unsigned long long)g_cov.stop_pending, (unsigned long long)g_cov.kbrst);
}
#define COV_FIELDS 19
static uint64_t *cov_ptrs(uint64_t *out[COV_FIELDS])
{
    uint64_t *p[COV_FIELDS] = { &g_cov.boundaries, &g_cov.commits, &g_cov.card_fail_writes, &g_cov.dev_ok_writes, &g_cov.retry_wrote, &g_cov.refused_swap, &g_cov.load_failed,
        &g_cov.insert_refused, &g_cov.eject_refused, &g_cov.swap_unpub_edits, &g_cov.swaps_done, &g_cov.edit_restore, &g_cov.revert, &g_cov.revert_after_fail,
        &g_cov.gen_nonet_pending, &g_cov.partial, &g_cov.frag_split, &g_cov.stop_pending, &g_cov.kbrst };
    memcpy(out, p, sizeof p);
    return out[0];
}

int main(int argc, char **argv)
{
    uint32_t lo = 1u, hi = 400u, seed;
    int dump = 0, bad = 0, shards;
    const char *sh_env = getenv("DIO_SHARDS");
    char cmd[6000], base_dir[1024];
    sha_check();
    if (argc >= 3 && strcmp(argv[1], "--dump") == 0) { lo = hi = (uint32_t)atoi(argv[2]); dump = 1; }
    else if (argc >= 3) { lo = (uint32_t)atoi(argv[1]); hi = (uint32_t)atoi(argv[2]); }
    shards = sh_env ? atoi(sh_env) : 4;
    if (shards < 1) { shards = 1; }
    printf("=== R0525 T-DIFF and T-DIFF-C: HEAD's disk code against am_disk_io, over the real storage unit and real FAT images ===\n");
    harness_begin();                                           /* R0463's payloads and images, through the pinned tools */
    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_DIO_IMAGE_GENERATOR, g_dir);
    run_shell(cmd, "make_disk_io_images.sh could not build the two further diskettes");
    snprintf(base_dir, sizeof base_dir, "%s", g_dir);
    build_layouts();
    bad |= t_diff_c();
    if (dump || shards == 1 || hi - lo < 4u) {
        for (seed = lo; seed <= hi; seed++) { bad |= run_seed(seed, dump); }
        printf("  T-DIFF: seeds %u..%u, %llu boundaries compared\n", lo, hi, (unsigned long long)g_tot_boundaries_cmp);
        print_cov("  ");
    } else {
        int k;
        pid_t pids[16];
        if (shards > 16) { shards = 16; }
        fflush(stdout);
        for (k = 0; k < shards; k++) {
            pid_t p = fork();
            if (p < 0) { fatal("fork"); }
            if (p == 0) {                                      /* a shard: its own work directory and copies of the pristine images */
                char shard[1100], res[1200];
                uint64_t *cp[COV_FIELDS];
                int i, sbad = 0;
                FILE *rf;
                snprintf(shard, sizeof shard, "%s/shard%d", base_dir, k);
                snprintf(cmd, sizeof cmd, "mkdir -p '%s' && cp --sparse=always -f '%s/dio_base.img' '%s/dio_frag.img' '%s/'", shard, base_dir, base_dir, shard);
                run_shell(cmd, "cannot prepare a shard directory");
                if (strlen(shard) >= sizeof g_dir) { fatal("the shard directory name is too long"); }
                memcpy(g_dir, shard, strlen(shard) + 1u);
                cov_ptrs(cp);
                for (seed = lo + (uint32_t)k; seed <= hi; seed += (uint32_t)shards) { sbad |= run_seed(seed, 0); }
                fflush(stdout);
                snprintf(res, sizeof res, "%s/result", shard);
                rf = fopen(res, "w");
                if (rf == NULL) { _exit(3); }
                fprintf(rf, "%d %llu", sbad, (unsigned long long)g_tot_boundaries_cmp);
                for (i = 0; i < COV_FIELDS; i++) { fprintf(rf, " %llu", (unsigned long long)*cp[i]); }
                fprintf(rf, "\n");
                (void)fclose(rf);
                _exit(sbad ? 1 : 0);
            }
            pids[k] = p;
        }
        {
            uint64_t *cp[COV_FIELDS];
            uint64_t tot_b = 0;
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
            printf("  T-DIFF: seeds %u..%u in %d shards, %llu boundaries compared\n", lo, hi, shards, (unsigned long long)tot_b);
            print_cov("  ");
        }
    }
    {   /* every coverage counter non-zero (the 400-seed run; a small run may legitimately miss a rare corner) */
        int small = (hi - lo + 1u) < 100u && !dump;
        if (!small && !dump) {
            uint64_t *cp[COV_FIELDS];
            int i, z = 0;
            cov_ptrs(cp);
            for (i = 0; i < COV_FIELDS; i++) { if (*cp[i] == 0u) { z++; } }
            if (z) { printf("  [FAIL] T-DIFF: %d coverage counter(s) are zero - the run is not a pass\n", z); bad = 1; }
            else   { printf("  [PASS] T-DIFF: every coverage counter is non-zero\n"); }
        }
    }
    if (bad) { printf("  [FAIL] R0525 T-DIFF: a divergence or a failed check - this is NOT repaired in code: it returns the release to Gate 1 and Gate 2 (A2.D6)\n"); return 1; }
    printf("  [PASS] R0525 T-DIFF: no divergence, nothing excluded, nothing fed\n");
    return 0;
}
