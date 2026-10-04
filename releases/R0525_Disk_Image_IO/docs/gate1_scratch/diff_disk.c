/*
 * R0525 Gate 1 SCRATCH EXPERIMENT (not a test, not part of any build): HEAD's disk write-through and
 * swap code, extracted VERBATIM from src/hal/rpi4/main.c (head_disk.inc, extract_head.sh), against the
 * A2 REVISION-2 design (disk_io_proto.inc, a transcription of specs/disk_io.md), on random schedules of
 * guest commits, pending-track commits, edit-and-restore, restore-to-the-card's-content, boundaries,
 * swap requests (with refused write-backs, failed loads, refused inserts), card failures (whole-card
 * and single-LBA, partial) and recoveries, /KBRST and the power cut. The card is a FAKE DEVICE with the
 * semantics of the real storage unit's write/load (whitelist of the loaded file's LBAs, writes merged by
 * LBA adjacency, a refused load zeroes the buffer and leaves nothing loaded: am_storage_rpi4.c:623-633,
 * :795-804, :917-960); the machine is a fake with the drive's insert/eject semantics (am_drive.c:1024-1068:
 * insert refused over a present medium; eject decodes the pending run; generation moves once per
 * changed sector, am_disk_medium.h). It is NOT the real storage unit over FAT images (that is T-DIFF at
 * Gate 3).
 *
 * Each side is its own executable (-DSIDE_HEAD / -DSIDE_NEW) driven by the same seeds; each prints one
 * line per seed (a digest of its whole trace) and, with -v SEED, the trace itself. Compared by diff(1).
 * The trace records, in order: every device write (LBA, count, FNV of the bytes, ok/FAIL), every device
 * read (the load, with the FNV of the loaded buffer), every printed line, and after every boundary the
 * card image digest (the whole card, XOR of per-sector hashes), whether a diskette is inserted, the
 * name last selected, the seven counters and the number of gov_prime() calls. The device-write list
 * gives the card image at every possible power-cut point (each write is atomic; the digest follows
 * every write).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include "aminds/am_status.h"
#include "aminds/am_disk_medium.h"
#include "am_storage_rpi4.h"

#define NSEC AM_STORAGE_DD_BYTES / 512u
#undef NSEC
#define NSEC 1760u
#define IMGB AM_DISK_MEDIUM_BYTES
#define NIMG 3u
#define CARD_SECTORS 24000u

/* ---------- what main.c supplies to the extracted code ---------- */
struct am_machine { struct { uint32_t frame; } timing; };
typedef struct am_machine am_machine_t;
static am_machine_t g_machine;
#define AM_KS_FIELD_US 19967u
#define AM_KS_DISK_IMAGE "BOOT.ADF"
#define AM_SD_OK 0
static struct { struct { int code; } last_error; } g_sd;
static int g_d8_window_open; static uint32_t g_d8_window_swaps;
static am_disk_medium_t g_disk_medium;
static am_storage_medium_view_t g_ks_view;
static am_storage_blockdev_t g_ks_bd;
static am_storage_env_t g_ks_env;

static uint64_t dig; static int verbose;
static void tr(const char *fmt, ...)
{
    char b[400]; va_list ap; size_t i; int n;
    va_start(ap, fmt); n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    (void)n;
    for (i = 0; b[i]; i++) { dig = (dig ^ (uint8_t)b[i]) * 1099511628211ULL; }
    dig = (dig ^ 10u) * 1099511628211ULL;
    if (verbose) { puts(b); }
}

/* ---------- the fake card ---------- */
static uint8_t card[CARD_SECTORS][512];
static uint64_t sech[CARD_SECTORS], card_dig, now_t;
static uint32_t file_map[NIMG][NSEC];
static const char *names[NIMG] = { "BOOT.ADF", "DISK2.ADF", "DISK3.ADF" };
static int fail_all, fail_lba_on, fail_grace; static uint32_t fail_lba;
static int load_fail_once, ins_refuse_once;
static uint32_t dev_wr_ord, gov_primes; static int dev_failed_seen;
static uint64_t C_dev_fail, C_dev_ok_writes, C_partial, C_frag_split, C_load_fail, C_refused_swap, C_ins_refused,
    C_edit_restore, C_revert, C_revert_after_fail, C_swap_unpub, C_stop_pending, C_retry_wrote, C_swaps_done,
    C_commit, C_commit_pend, C_kbrst, C_load_ok, C_swap_req, C_rewrite_same, C_card_fail, C_boundaries,
    C_eject_decode, C_long_stop;

static uint64_t rs;                                    /* the schedule's LCG */
static uint32_t rnd(void) { rs = rs * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(rs >> 33); }
static uint64_t sm64(uint64_t *x) { uint64_t z = (*x += 0x9E3779B97F4A7C15ULL); z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL; z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL; return z ^ (z >> 31); }
static void fill(uint8_t *dst, uint64_t seed) { uint64_t x = seed; uint32_t i; for (i = 0; i < 512; i += 8) { uint64_t v = sm64(&x); memcpy(dst + i, &v, 8); } }
static uint64_t hash_bytes(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ULL; size_t i; for (i = 0; i < n; i++) { h = (h ^ p[i]) * 1099511628211ULL; } return h; }
static uint64_t sec_hash(uint32_t lba) { uint64_t h = 1469598103934665603ULL ^ ((uint64_t)lba * 0x9E3779B97F4A7C15ULL); const uint64_t *w = (const uint64_t *)card[lba]; int i; for (i = 0; i < 64; i++) { h = (h ^ w[i]) * 1099511628211ULL; h ^= h >> 29; } return h; }

static void world_init(uint32_t seed)
{
    uint32_t i, s, lba = 0u, img;
    uint32_t next_s[NIMG] = { 0, 0, 0 };
    uint64_t x = 0x5EED0000ULL + seed;
    rs = 0xA11CE000ULL + seed * 7919ULL;
    dig = 1469598103934665603ULL; now_t = 0; card_dig = 0; dev_failed_seen = 0;
    fail_all = fail_lba_on = fail_grace = 0; load_fail_once = ins_refuse_once = 0; dev_wr_ord = 0; gov_primes = 0;
    /* layout: seeds % 3 == 0 contiguous files; otherwise files cut into random extents (fragmented), the
     * extents of the three files interleaved in a random order, never overlapping, with unused gaps */
    if (seed % 3u == 0u) {
        for (img = 0; img < NIMG; img++) { for (s = 0; s < NSEC; s++) { file_map[img][s] = lba++; } lba += 5; }
    } else {
        while (next_s[0] < NSEC || next_s[1] < NSEC || next_s[2] < NSEC) {
            img = rnd() % NIMG;
            if (next_s[img] >= NSEC) { continue; }
            { uint32_t len = (seed % 3u == 1u) ? 1u + rnd() % 40u : 3u + rnd() % 300u; if (len > NSEC - next_s[img]) { len = NSEC - next_s[img]; }
              for (i = 0; i < len; i++) { file_map[img][next_s[img]++] = lba++; }
              lba += rnd() % 4u; }
        }
    }
    for (i = 0; i < CARD_SECTORS; i++) { fill(card[i], sm64(&x)); }
    for (i = 0; i < CARD_SECTORS; i++) { sech[i] = sec_hash(i); card_dig ^= sech[i]; }
}

static uint64_t ks_now_us(void *ctx) { (void)ctx; return now_t; }
static void gov_prime(void) { gov_primes++; tr("GOV"); }
static void ks_sd_error(const char *w) { tr("SDERR %s", w); }
static void uart0_puts(const char *s)
{
    tr("P %s", s);
    if (strstr(s, "REFUSED so they are not lost")) { C_refused_swap++; }
    if (strstr(s, "insert refused")) { C_ins_refused++; }
    if (strstr(s, "load failed")) { C_load_fail++; }
}
static void *kbd_input_disk_select(void) { return NULL; }
static const char *g_selected = "";
static int am_disk_select_set_current(void *p, const char *n) { (void)p; g_selected = n; tr("SEL %s", n); return 0; }

static int dev_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count)
{
    uint32_t k; int fail = 0; (void)dev;
    dev_wr_ord++;
    if (fail_all && fail_grace > 0) { fail_grace--; }            /* a card that dies after N more device writes */
    else if (fail_all) { fail = 1; }
    else if (fail_lba_on && lba <= fail_lba && fail_lba < lba + count) { fail = 1; }
    now_t += (fail ? 9000u : 300u + 40u * count) + ((dev_wr_ord % 11u == 0u) ? 25000u : 0u);
    tr("W lba=%u n=%u h=%016llx %s", lba, count, (unsigned long long)hash_bytes(buf, (size_t)count * 512u), fail ? "FAIL" : "ok");
    if (fail) { C_dev_fail++; dev_failed_seen = 1; return 1; }
    for (k = 0; k < count; k++) { card_dig ^= sech[lba + k]; memcpy(card[lba + k], buf + (size_t)k * 512u, 512u); sech[lba + k] = sec_hash(lba + k); card_dig ^= sech[lba + k]; }
    C_dev_ok_writes++;
    return 0;
}
static int dev_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count) { (void)dev; (void)lba; (void)buf; (void)count; return 0; }

/* the storage unit's semantics (am_storage_rpi4.c), faked */
static int g_loaded; static uint32_t g_n_sectors, g_sectors[NSEC]; static int g_loaded_img = -1;
static void zero_medium(const am_storage_medium_view_t *v) { if (v && v->bytes) { memset(v->bytes, 0, IMGB); } }
int am_storage_load(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name,
                    const am_storage_medium_view_t *medium, uint64_t t0)
{
    uint32_t i, s; int img = -1; (void)bd; (void)env; (void)t0;
    g_loaded = 0; g_n_sectors = 0; g_loaded_img = -1;                 /* a new load discards the old record (:795-804) */
    for (i = 0; i < NIMG; i++) { if (strcmp(name, names[i]) == 0) { img = (int)i; } }
    now_t += 811000u;
    if (img < 0 || load_fail_once) {
        load_fail_once = 0;
        if (img >= 0) { memset(medium->bytes, 0xEE, IMGB / 2u); }     /* a partial image, then the I-SD11 zeroing */
        zero_medium(medium);
        tr("R %s FAIL", name);
        return AM_STORAGE_ERR_READ;
    }
    for (s = 0; s < NSEC; s++) { memcpy(medium->bytes + (size_t)s * 512u, card[file_map[img][s]], 512u); g_sectors[s] = file_map[img][s]; }
    g_loaded = 1; g_n_sectors = NSEC; g_loaded_img = img; C_load_ok++;
    tr("R %s ok h=%016llx", name, (unsigned long long)hash_bytes(medium->bytes, IMGB));
    return AM_STORAGE_OK;
}
int am_storage_write_sectors(const am_storage_blockdev_t *bd, const am_storage_medium_view_t *medium, uint32_t first_sector, uint32_t count)
{
    uint32_t k, run_first, run_len, ndev = 0, okdev = 0;
    if (bd == NULL || bd->write == NULL || medium == NULL || medium->bytes == NULL) { return AM_STORAGE_ERR_ARGUMENT; }
    if (!g_loaded) { tr("SW NOT_LOADED"); return AM_STORAGE_ERR_NOT_LOADED; }
    if (count == 0u || first_sector >= g_n_sectors || count > (g_n_sectors - first_sector)) { return AM_STORAGE_ERR_ARGUMENT; }
    run_first = first_sector; run_len = 1u;
    for (k = first_sector + 1u; k <= first_sector + count; k++) {
        int extends = (k < first_sector + count) && (g_sectors[k] == g_sectors[k - 1u] + 1u);
        if (extends) { run_len++; continue; }
        ndev++;
        if (bd->write(bd->dev, g_sectors[run_first], medium->bytes + (size_t)run_first * 512u, run_len) != 0) {
            if (okdev > 0) { C_partial++; }
            return AM_STORAGE_ERR_WRITE;
        }
        okdev++;
        run_first = k; run_len = 1u;
    }
    if (ndev > 1) { C_frag_split++; }
    return AM_STORAGE_OK;
}

/* ---------- the fake machine's drive ---------- */
static am_machine_t *const M = &g_machine;
static am_disk_medium_t *drive_medium;
static struct { uint32_t sec; uint8_t data[512]; } pend[32]; static int npend;
static int gen_moved;
static void decode_edit(uint32_t s, const uint8_t *d)
{
    uint8_t *p = g_disk_medium.bytes + (size_t)s * 512u;
    if (memcmp(p, d, 512u) != 0) { memcpy(p, d, 512u); g_disk_medium.generation++; gen_moved = 1; }
}
static void decode_run(void) { int i; if (!drive_medium) { npend = 0; return; } for (i = 0; i < npend; i++) { decode_edit(pend[i].sec, pend[i].data); } npend = 0; }
am_status_t am_machine_disk_insert(am_machine_t *m, am_disk_medium_t *medium)
{
    (void)m;
    if (medium == NULL) { return AM_ERROR_INVALID_ARGUMENT; }
    if (drive_medium != NULL) { return AM_ERROR_INVALID_ARGUMENT; }
    if (ins_refuse_once) { ins_refuse_once = 0; return AM_ERROR_INVALID_ARGUMENT; }
    drive_medium = medium; return AM_OK;
}
am_status_t am_machine_disk_eject(am_machine_t *m)
{
    (void)m;
    if (drive_medium == NULL) { return AM_OK; }
    if (npend) { C_eject_decode++; }
    decode_run(); drive_medium = NULL; return AM_OK;
}

/* ---------- the two sides ---------- */
#ifdef SIDE_HEAD
#include "head_disk.inc"
static void side_boot(void)
{
    g_wt_generation = g_wt_commits = g_wt_sectors = g_wt_failures = 0u; g_wt_armed = g_wt_retry = 0; g_wt_max_stop_us = g_wt_first_stop_us = g_wt_last_stop_us = 0u; g_wt_long_stops = 0u; g_d8_window_swaps = 0u;
    g_ks_view.bytes = g_disk_medium.bytes; g_ks_view.generation = &g_disk_medium.generation;
    g_ks_bd.write = dev_write; g_ks_bd.read = dev_read; g_ks_env.now_us = NULL;
    (void)am_storage_load(&g_ks_bd, &g_ks_env, AM_KS_DISK_IMAGE, &g_ks_view, 0);
    (void)am_machine_disk_insert(M, &g_disk_medium);
    ks_write_through_arm();
}
static void side_tail(void) { ks_write_through(); }
static void side_counters(char *o, size_t n) { snprintf(o, n, "c=%u s=%u f=%u ls=%u max=%llu first=%llu last=%llu", g_wt_commits, g_wt_sectors, g_wt_failures, g_wt_long_stops, (unsigned long long)g_wt_max_stop_us, (unsigned long long)g_wt_first_stop_us, (unsigned long long)g_wt_last_stop_us); }
static void side_frame(uint32_t field_no, int kbrst) { (void)field_no; (void)kbrst; }
#else
#include "disk_io_proto.inc"
static void side_boot(void)
{
    static const dio_card_t c = { ks_card_write, ks_card_load, NULL, NULL };
    dio_card_t cc = c; cc.now_us = ks_now_us; g_d8_window_swaps = 0u;
    g_ks_bd.write = dev_write; g_ks_bd.read = dev_read; g_ks_env.now_us = NULL;
    dio_init(&g_dio, &g_disk_medium, &cc, (uint64_t)AM_KS_FIELD_US);
    (void)dio_load(&g_dio, AM_KS_DISK_IMAGE, 0);
    (void)dio_insert(&g_dio, M);
}
static void side_tail(void) { dio_publish(&g_dio, M); ks_persist(); }
static void side_counters(char *o, size_t n) { snprintf(o, n, "c=%u s=%u f=%u ls=%u max=%llu first=%llu last=%llu", g_dio.commits, g_dio.sectors, g_dio.failures, g_dio.long_stops, (unsigned long long)g_dio.max_stop_us, (unsigned long long)g_dio.first_stop_us, (unsigned long long)g_dio.last_stop_us); }
static void side_frame(uint32_t field_no, int kbrst) { (void)field_no; (void)kbrst; }
#endif

/* ---------- the schedule ---------- */
#ifndef VAR_FIELDCOUNT
static uint32_t field_no;
#endif
static int kbrst_pending; static const char *want;
static uint32_t recent[64]; static int nrecent; static uint32_t dev_fail_since_insert;

static void guest_write(uint32_t s, const uint8_t *d)
{
    if (!drive_medium) { return; }
    decode_edit(s, d);
    recent[nrecent++ & 63] = s;
}
static void fresh(uint8_t *d) { uint64_t x = ((uint64_t)rnd() << 32) | rnd(); fill(d, x); }

static void boundary(void)
{
    uint64_t w0; int swapped = 0; char cb[200];
    C_boundaries++;
    if (kbrst_pending) { decode_run(); kbrst_pending = 0; C_kbrst++; field_no++;
#ifdef PHASE_REAL
        g_machine.timing.frame = 0u;     /* /KBRST rewinds the machine's field count (guest.c:986) */
#endif
    } else { field_no++;
#ifdef PHASE_REAL
        g_machine.timing.frame++;
#endif
    }
#ifndef PHASE_REAL
#ifndef PHASE_OFFSET
#define PHASE_OFFSET 0u
#endif
    g_machine.timing.frame = field_no + PHASE_OFFSET;   /* equalised: HEAD sees the field number the new side's count takes */
#endif
    w0 = C_dev_ok_writes;
    if (want) { const char *w = want; want = NULL; if (npend && drive_medium) { C_swap_unpub++; } C_swaps_done++; ks_disk_swap(M, w); swapped = 1; }
    {   int moved = gen_moved; uint64_t ok0 = C_dev_ok_writes;
        side_tail();
        if (!moved && !swapped && dev_fail_since_insert && C_dev_ok_writes > ok0) { C_retry_wrote++; }
    }
    (void)w0; gen_moved = 0;
    if (dev_failed_seen) { dev_fail_since_insert = 1; }
    side_counters(cb, sizeof cb);
    tr("B f=%u card=%016llx med=%d sel=%s gov=%u %s", field_no, (unsigned long long)card_dig, drive_medium != NULL, g_selected, gov_primes, cb);
}

static uint32_t diff_card_vs_medium(void)
{
    uint32_t s, n = 0;
    if (!drive_medium || !g_loaded || g_loaded_img < 0) { return 0xFFFFFFFFu; }
    for (s = 0; s < NSEC; s++) { if (memcmp(g_disk_medium.bytes + (size_t)s * 512u, card[file_map[g_loaded_img][s]], 512u)) { n++; } }
    return n;
}

static uint64_t stop_card, final_card;
static void run_seed(uint32_t seed, uint32_t nops, uint32_t *dstop, uint32_t *dfinal)
{
    uint32_t op, i; uint8_t d[512];
    world_init(seed);
    memset(&g_disk_medium, 0, sizeof g_disk_medium); drive_medium = NULL; npend = 0; gen_moved = 0;
    field_no = 0; kbrst_pending = 0; want = NULL; nrecent = 0; dev_fail_since_insert = 0; g_selected = "";
    g_machine.timing.frame = 0; g_loaded = 0; g_loaded_img = -1;
    side_boot();
    tr("BOOT card=%016llx", (unsigned long long)card_dig);
    for (op = 0; op < nops; op++) {
        uint32_t k = rnd() % 100u;
        if (k < 40u) { boundary(); }
        else if (k < 52u) {                                    /* commit: a sector, a track (11), or scattered */
            uint32_t kind = rnd() % 3u, s = rnd() % NSEC, n;
            C_commit++;
            if (kind == 0) { fresh(d); guest_write(s, d); }
            else if (kind == 1) { uint32_t t = (rnd() % (NSEC / 11u)) * 11u; for (i = 0; i < 11; i++) { fresh(d); guest_write(t + i, d); } }
            else { n = 2u + rnd() % 21u; for (i = 0; i < n; i++) { fresh(d); guest_write(rnd() % NSEC, d); } }
        }
        else if (k < 56u) {                                    /* a track left open in the drive's buffer */
            uint32_t t = (rnd() % (NSEC / 11u)) * 11u, n = 1u + rnd() % 11u;
            C_commit_pend++;
            if (drive_medium) { npend = 0; for (i = 0; i < n; i++) { pend[npend].sec = t + i; fresh(pend[npend].data); npend++; } }
        }
        else if (k < 60u) { decode_run(); }                    /* the run ends inside the line */
        else if (k < 63u) { uint32_t s = rnd() % NSEC; if (drive_medium) { C_rewrite_same++; memcpy(d, g_disk_medium.bytes + (size_t)s * 512u, 512u); guest_write(s, d); } }
        else if (k < 68u) {                                    /* edit and restore inside one window */
            uint32_t s = rnd() % NSEC; uint8_t o[512];
            if (drive_medium) { C_edit_restore++; memcpy(o, g_disk_medium.bytes + (size_t)s * 512u, 512u); fresh(d); guest_write(s, d); guest_write(s, o); }
        }
        else if (k < 76u) {                                    /* restore a recently written sector to the CARD's content */
            if (drive_medium && g_loaded && g_loaded_img >= 0 && nrecent > 0) {
                uint32_t s = recent[rnd() % (nrecent < 64 ? (uint32_t)nrecent : 64u)];
                const uint8_t *cc = card[file_map[g_loaded_img][s]];
                if (memcmp(g_disk_medium.bytes + (size_t)s * 512u, cc, 512u) != 0) { C_revert++; if (dev_fail_since_insert) { C_revert_after_fail++; } }
                guest_write(s, cc);
            }
        }
        else if (k < 82u) { want = names[rnd() % NIMG]; C_swap_req++; }
        else if (k < 86u) {
            C_card_fail++;
            if (rnd() % 100u < 35u) { fail_all = 1; fail_lba_on = 0; fail_grace = (int)(rnd() % 3u); }
            else { fail_all = 0; fail_lba_on = 1; fail_lba = file_map[(rnd() % NIMG)][rnd() % NSEC]; }
            tr("FAILMODE all=%d grace=%d lba=%d %u", fail_all, fail_grace, fail_lba_on, fail_lba);
        }
        else if (k < 91u) { fail_all = 0; fail_lba_on = 0; tr("HEAL"); }
        else if (k < 94u) { load_fail_once = 1; }
        else if (k < 95u) { ins_refuse_once = 1; }
        else if (k < 98u) {
#ifndef NO_KBRST
            kbrst_pending = 1;
#endif
        }
        else { uint32_t n = 20u + rnd() % 150u; for (i = 0; i < n; i++) { boundary(); } }   /* a quiet stretch: the retry cadence runs */
    }
    /* the power cut: the card image as it stands, against the live medium */
    *dstop = diff_card_vs_medium();
    stop_card = card_dig;
    tr("STOP card=%016llx diff=%u", (unsigned long long)card_dig, *dstop);
    if (*dstop != 0u && *dstop != 0xFFFFFFFFu) { C_stop_pending++; }
    /* the epilogue (not a cut): heal, end the run, 160 boundaries, no swap */
    fail_all = 0; fail_lba_on = 0; load_fail_once = 0; ins_refuse_once = 0; want = NULL;
    decode_run();
    for (i = 0; i < 160u; i++) { boundary(); }
    *dfinal = diff_card_vs_medium();
    final_card = card_dig;
    tr("FINAL card=%016llx diff=%u", (unsigned long long)card_dig, *dfinal);
}

int main(int argc, char **argv)
{
    uint32_t lo = 1, hi = 400, nops = 3000, seed, dstop, dfinal;
    uint64_t tot_stop_diff = 0, tot_final_diff = 0, seeds_final_diff = 0;
    int i;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v") && i + 1 < argc) { verbose = 1; lo = hi = (uint32_t)atoi(argv[++i]); }
        else if (!strcmp(argv[i], "-n") && i + 1 < argc) { nops = (uint32_t)atoi(argv[++i]); }
        else if (!strcmp(argv[i], "-r") && i + 2 < argc) { lo = (uint32_t)atoi(argv[i + 1]); hi = (uint32_t)atoi(argv[i + 2]); i += 2; }
    }
    for (seed = lo; seed <= hi; seed++) {
        run_seed(seed, nops, &dstop, &dfinal);
        if (!verbose) { printf("seed %u dig=%016llx stop_card=%016llx final_card=%016llx stop_diff=%d final_diff=%d\n", seed, (unsigned long long)dig, (unsigned long long)stop_card, (unsigned long long)final_card, (int)dstop, (int)dfinal); }
        if (dstop != 0xFFFFFFFFu) { tot_stop_diff += dstop; }
        if (dfinal != 0xFFFFFFFFu && dfinal) { tot_final_diff += dfinal; seeds_final_diff++; }
    }
    fprintf(stderr, "coverage: boundaries=%llu swaps_done=%llu swap_req=%llu refused_swaps=%llu failed_loads=%llu load_ok=%llu insert_refused=%llu "
        "card_fail_ops=%llu dev_write_fail=%llu dev_write_ok=%llu partial_fail_calls=%llu frag_split_calls=%llu retry_wrote=%llu "
        "swaps_with_open_track=%llu eject_decodes=%llu edit_restore=%llu revert_to_card=%llu revert_after_failure=%llu "
        "commits=%llu pend_tracks=%llu kbrst=%llu rewrite_same=%llu stops_with_card_differing=%llu "
        "final_diff_seeds=%llu final_diff_sectors=%llu\n",
        (unsigned long long)C_boundaries, (unsigned long long)C_swaps_done, (unsigned long long)C_swap_req, (unsigned long long)C_refused_swap, (unsigned long long)C_load_fail, (unsigned long long)C_load_ok, (unsigned long long)C_ins_refused,
        (unsigned long long)C_card_fail, (unsigned long long)C_dev_fail, (unsigned long long)C_dev_ok_writes, (unsigned long long)C_partial, (unsigned long long)C_frag_split, (unsigned long long)C_retry_wrote,
        (unsigned long long)C_swap_unpub, (unsigned long long)C_eject_decode, (unsigned long long)C_edit_restore, (unsigned long long)C_revert, (unsigned long long)C_revert_after_fail,
        (unsigned long long)C_commit, (unsigned long long)C_commit_pend, (unsigned long long)C_kbrst, (unsigned long long)C_rewrite_same, (unsigned long long)C_stop_pending,
        (unsigned long long)seeds_final_diff, (unsigned long long)tot_final_diff);
    (void)tot_stop_diff;
    return 0;
}
