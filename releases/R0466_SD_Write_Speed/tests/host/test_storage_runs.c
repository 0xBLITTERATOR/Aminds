/*
 * test_storage_runs.c - R0466 Gate 3, specs/sd_write_speed.md §6.1 C and D.
 *
 * OBJECTIVE: THE RUN COALESCING ITSELF, which is the release's whole point.
 * Without it CMD25 gains nothing: the reference card has 512-byte clusters,
 * FatFs clips every direct data transfer at the cluster boundary
 * (third_party/fatfs/ff.c:4164-4167), so one f_write of 901,120 bytes reaches
 * the seam as 1,760 ONE-SECTOR disk_write calls - and CMD25 with a count of 1
 * is CMD24. This suite is what says the coalescing happened.
 *
 * CONFIGURATION: host, `verify`. It links the SHIPPED translation unit
 * src/hal/rpi4/am_storage_rpi4.c with the pinned FatFs and drives it against
 * REAL FAT images built by dosfstools and mtools at pinned versions
 * (tests/host/make_storage_images.sh, R0463's, unchanged except for the
 * fourth image this release adds).
 *
 * WHAT MAKES THE EXPECTATIONS INDEPENDENT. Nothing here is hard-coded to
 * "1,760 blocks in one call" and then compared with itself. The LOAD's own
 * reads are the oracle: a read whose buffer lies inside the medium is a data
 * read, which is exactly how the seam classifies it, so the load yields the
 * file's data sectors IN FILE ORDER. The fragment partition computed from
 * that list is what the write-back's device calls must reproduce. On a
 * fragmented image the answer is "one call per fragment" without this file
 * ever parsing a FAT.
 *
 * THE FILES ARE SYNTHETIC. Every payload is generated here, every 512-byte
 * sector distinct. No ADF and no ROM is ever read.
 *
 * IT NEVER SKIPS: a missing tool, a missing image or an unexpected layout is
 * a FAILURE, printed, not a silent pass.
 *
 * NOT HARDWARE-VALIDATED (Manifest §34.5). H-1 - that the card programs a run
 * as a stream - is a hypothesis only Francesco's board discharges. No host
 * fake can time a real card's program cycle, so this suite never asserts that
 * anything is FASTER: it asserts that the right commands are issued, in the
 * right order, over runs of the right length.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/types.h>

#include "am_storage_rpi4.h"
#include "ff.h"
#include "diskio.h"

#ifndef AM_STORAGE_TEST_DIR
#error "AM_STORAGE_TEST_DIR must name the build tree directory for the images"
#endif
#ifndef AM_STORAGE_TEST_GENERATOR
#error "AM_STORAGE_TEST_GENERATOR must name make_storage_images.sh"
#endif

#define SECTOR        512u
#define DD_BYTES      AM_STORAGE_DD_BYTES
#define KERNEL8_BYTES 521320u
#define MAX_CALLS     4096u

static int g_checks;
static int g_failures;

static void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) {
        g_failures++;
        printf("  [FAIL] %s\n", what);
    }
}

static void check_u(uint64_t got, uint64_t want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %llu, want %llu\n", what,
               (unsigned long long)got, (unsigned long long)want);
    }
}

static void check_i(int got, int want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %d (%s), want %d (%s)\n", what,
               got, am_storage_error_name(got), want, am_storage_error_name(want));
    }
}

static void fatal(const char *what)
{
    printf("  [FAIL] setup: %s\n", what);
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures + 1);
    printf("  [FAIL] R0466 storage runs: the suite could not run\n");
    exit(1);
}

/* ====================================================================== */
/* The stage's side: the printed lines (R0463 spec §6, R0466 spec §5.1)    */
/* ====================================================================== */

#define MAX_LINES 64
#define MAX_LINE  600

static char g_lines[MAX_LINES][MAX_LINE];
static int  g_n_lines;

static void cap_print(void *ctx, const char *line)
{
    (void)ctx;
    if (g_n_lines < MAX_LINES) {
        snprintf(g_lines[g_n_lines], sizeof g_lines[0], "%s", line);
        g_n_lines++;
    }
}

static uint64_t g_clock_us;

static uint64_t cap_now(void *ctx)
{
    (void)ctx;
    g_clock_us += 7u;
    return g_clock_us;
}

static const am_storage_env_t g_env = { cap_print, cap_now, NULL };

static void lines_reset(void)
{
    g_n_lines = 0;
}

static const char *line_with(const char *needle)
{
    int i;

    for (i = 0; i < g_n_lines; i++) {
        if (strstr(g_lines[i], needle) != NULL) {
            return g_lines[i];
        }
    }
    return NULL;
}

/* The value of a "<field>=<n>" on a printed line, or (uint64_t)-1. */
static uint64_t field_of(const char *line, const char *field)
{
    const char *p = (line != NULL) ? strstr(line, field) : NULL;

    if (p == NULL) {
        return (uint64_t)-1;
    }
    return strtoull(p + strlen(field), NULL, 10);
}

/* ====================================================================== */
/* The medium (ADR-0061 D1's bytes, as the stage presents them)            */
/* ====================================================================== */

static uint8_t  g_medium[DD_BYTES];
static uint32_t g_generation;
static am_storage_quiet_t g_quiet_answer;

static void quiet_query(void *ctx, am_storage_quiet_t *out)
{
    (void)ctx;
    *out = g_quiet_answer;
}

static const am_storage_medium_view_t g_view = {
    g_medium, &g_generation, quiet_query, NULL
};

static void medium_reset(void)
{
    memset(g_medium, 0, sizeof g_medium);
    g_generation = 0u;
    g_quiet_answer.quiet = 1;
    g_quiet_answer.last_write_cck = 0u;
    g_quiet_answer.generation = 0u;
}

static void sample(int quiet, uint32_t generation)
{
    g_quiet_answer.quiet = quiet;
    g_quiet_answer.generation = generation;
    g_generation = generation;
}

/* ====================================================================== */
/* The block device: a file, RECORDING every call it is given              */
/* ====================================================================== */

typedef struct {
    uint32_t lba;
    uint32_t count;
} call_t;

static struct {
    FILE    *f;
    char     path[1024];

    /* every write call, in order (spec §6.1 D1: "asserted on a block device
     * that records every call's (lba, count), not on a counter") */
    call_t   wr[MAX_CALLS];
    uint32_t n_wr;

    /* THE ORACLE: the LBAs of the load's reads INTO THE MEDIUM, in file
     * order - the file's data sectors, classified exactly as the seam
     * classifies them, by the buffer's address. */
    int      record_reads;
    uint32_t rd_data[AM_STORAGE_MAX_SECTORS];
    uint32_t n_rd_data;
    uint32_t max_rd_count;      /* the largest multi-sector read seen */

    long     fail_lba;          /* this LBA's write fails; -1 = none */
    uint32_t failed_at;         /* what failed_lba() then reports */
} g_bd;

static int bd_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count)
{
    (void)dev;
    if (fseeko(g_bd.f, (off_t)lba * (off_t)SECTOR, SEEK_SET) != 0) {
        return 8;
    }
    if (fread(buf, 1u, (size_t)count * SECTOR, g_bd.f) != (size_t)count * SECTOR) {
        return 9;
    }
    if (g_bd.record_reads) {
        const uintptr_t lo = (uintptr_t)buf;
        const uintptr_t hi = lo + (uintptr_t)count * SECTOR;

        if (lo >= (uintptr_t)g_medium && hi <= (uintptr_t)g_medium + DD_BYTES) {
            uint32_t i;

            if (count > g_bd.max_rd_count) {
                g_bd.max_rd_count = count;
            }
            for (i = 0u; i < count; i++) {
                if (g_bd.n_rd_data < AM_STORAGE_MAX_SECTORS) {
                    g_bd.rd_data[g_bd.n_rd_data++] = lba + i;
                }
            }
        }
    }
    return 0;
}

static int bd_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count)
{
    (void)dev;
    if (g_bd.n_wr < MAX_CALLS) {
        g_bd.wr[g_bd.n_wr].lba = lba;
        g_bd.wr[g_bd.n_wr].count = count;
    }
    g_bd.n_wr++;

    if (g_bd.fail_lba >= 0 && (uint32_t)g_bd.fail_lba >= lba
        && (uint32_t)g_bd.fail_lba < lba + count) {
        /* The device knows which block it failed at; the seam reads it back
         * through failed_lba (I-lba). */
        g_bd.failed_at = (uint32_t)g_bd.fail_lba;
        return 5;
    }
    if (fseeko(g_bd.f, (off_t)lba * (off_t)SECTOR, SEEK_SET) != 0) {
        return 8;
    }
    if (fwrite(buf, 1u, (size_t)count * SECTOR, g_bd.f) != (size_t)count * SECTOR) {
        return 9;
    }
    (void)fflush(g_bd.f);
    return 0;
}

static uint32_t bd_failed_lba(void *dev)
{
    (void)dev;
    return g_bd.failed_at;
}

/* The two halves of the interface spec §4.4 defines: a device that reports
 * the failing block, and one that does not (failed_lba NULL). */
static const am_storage_blockdev_t g_dev      = { bd_read, bd_write, bd_failed_lba, &g_bd };
static const am_storage_blockdev_t g_dev_null = { bd_read, bd_write, NULL, &g_bd };

/* ====================================================================== */
/* Files and images                                                       */
/* ====================================================================== */

static char g_dir[1024];

/*
 * R0477: THE RETURN VALUE IS CHECKED, and that is the fix rather than a
 * pragma. At -O2 GCC proves `g_dir` can fill the buffer and warns that the
 * name may be truncated; under -Werror that failed the whole Release build.
 *
 * A SILENTLY TRUNCATED PATH IS WORSE THAN THE BUILD ERROR IT CAUSED: in a
 * storage test it would address the WRONG FILE and the test would go on to
 * pass or fail against something nobody named. So the truncation is made
 * fatal and loud instead of suppressed.
 */
static void path_of(char *out, size_t n, const char *name)
{
    int len = snprintf(out, n, "%s/%s", g_dir, name);

    if (len < 0 || (size_t)len >= n) {
        fprintf(stderr, "path_of: path too long (dir %u bytes + name %u bytes "
                        "does not fit %u) - refusing to address a truncated "
                        "path\n",
                (unsigned)strlen(g_dir), (unsigned)strlen(name), (unsigned)n);
        exit(2);
    }
}

static void write_payload(const char *name, uint32_t bytes, uint32_t id)
{
    char path[1024];
    FILE *f;
    uint8_t sect[SECTOR];
    uint32_t done = 0u, s = 0u, i;

    path_of(path, sizeof path, name);
    f = fopen(path, "wb");
    if (f == NULL) {
        fatal("cannot write a synthetic payload");
    }
    while (done < bytes) {
        uint32_t x = (id * 2654435761u) ^ (s * 2246822519u) ^ 0x9E3779B9u;
        uint32_t n = (bytes - done < SECTOR) ? (bytes - done) : SECTOR;

        for (i = 0u; i < SECTOR; i++) {
            x ^= x << 13; x ^= x >> 17; x ^= x << 5;
            sect[i] = (uint8_t)(x & 0xFFu);
        }
        if (fwrite(sect, 1u, n, f) != n) {
            fatal("short write of a synthetic payload");
        }
        done += n;
        s++;
    }
    (void)fclose(f);
}

static void run_shell(const char *cmd, const char *what)
{
    if (system(cmd) != 0) {
        printf("  [FAIL] setup command failed: %s\n", cmd);
        fatal(what);
    }
}

static void bd_close(void)
{
    if (g_bd.f != NULL) {
        (void)fclose(g_bd.f);
        g_bd.f = NULL;
    }
}

/* A fresh working copy of a pristine image, opened as the block device. */
static void case_setup(const char *pristine)
{
    char cmd[2400];
    char path[1024];

    bd_close();
    snprintf(cmd, sizeof cmd, "cp --sparse=always -f '%s/%s' '%s/work.img'",
             g_dir, pristine, g_dir);
    run_shell(cmd, "cannot copy an image");

    path_of(path, sizeof path, "work.img");
    memset(&g_bd, 0, sizeof g_bd);
    g_bd.fail_lba = -1;
    snprintf(g_bd.path, sizeof g_bd.path, "%s", path);
    g_bd.f = fopen(path, "r+b");
    if (g_bd.f == NULL) {
        fatal("cannot open the working image");
    }
    medium_reset();
    lines_reset();
}

/* The load, with the oracle recording. */
static int load_synth1(const am_storage_blockdev_t *dev)
{
    int rc;

    g_bd.record_reads = 1;
    g_bd.n_rd_data = 0u;
    g_bd.max_rd_count = 0u;
    rc = am_storage_load(dev, &g_env, "SYNTH1.ADF", &g_view, g_clock_us);
    g_bd.record_reads = 0;
    return rc;
}

/* Two quiet statuses with a changed indicator: CONV-SD8 releases the
 * write-back (R0463 §5.2, unchanged by this release). */
static void make_due(void)
{
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    if (am_storage_status(&g_view, 1) != 1) {
        fatal("CONV-SD8 did not release the write-back");
    }
}

/* ====================================================================== */
/* The oracle: the fragment partition of the load's own data sectors       */
/* ====================================================================== */

static uint32_t fragment_count(void)
{
    uint32_t i, n;

    if (g_bd.n_rd_data == 0u) {
        return 0u;
    }
    n = 1u;
    for (i = 1u; i < g_bd.n_rd_data; i++) {
        if (g_bd.rd_data[i] != g_bd.rd_data[i - 1u] + 1u) {
            n++;
        }
    }
    return n;
}

/* The k-th fragment (0-based) of the load's data sectors. */
static void fragment_at(uint32_t k, uint32_t *lba, uint32_t *count)
{
    uint32_t i, n = 0u, first = 0u;

    *lba = 0u;
    *count = 0u;
    for (i = 0u; i < g_bd.n_rd_data; i++) {
        if (i != 0u && g_bd.rd_data[i] != g_bd.rd_data[i - 1u] + 1u) {
            if (n == k) {
                *lba = g_bd.rd_data[first];
                *count = i - first;
                return;
            }
            n++;
            first = i;
        }
    }
    if (n == k && g_bd.n_rd_data != 0u) {
        *lba = g_bd.rd_data[first];
        *count = g_bd.n_rd_data - first;
    }
}

static int is_data_sector(uint32_t lba)
{
    uint32_t i;

    for (i = 0u; i < g_bd.n_rd_data; i++) {
        if (g_bd.rd_data[i] == lba) {
            return 1;
        }
    }
    return 0;
}

/* ====================================================================== */
/* D1-D4: the coalescing, on each image                                    */
/* ====================================================================== */

/*
 * The same assertions for every image, because the RULE is the same and only
 * the layout differs: every contiguous stretch of the file becomes exactly
 * ONE device write call, the directory write is its own call after them, and
 * runs= counts them all.
 */
static void case_runs(const char *image, const char *what, uint32_t want_csize)
{
    char msg[300];
    const char *line;
    uint32_t i, k;
    uint32_t n_data_calls = 0u;
    uint32_t n_window_calls = 0u;
    uint32_t last_data_call = 0u;
    uint32_t first_window_call = MAX_CALLS;
    uint32_t total_blocks = 0u;

    printf("%s\n", what);
    case_setup(image);

    check_i(load_synth1(&g_dev), AM_STORAGE_OK, "the load");
    check_u(g_bd.n_rd_data, DD_BYTES / SECTOR,
            "the load read all 1,760 data sectors into the medium");
    /* Every expectation below is derived from csize, never copied from a
     * csize = 1 figure (spec §6.1 C). */
    check_u(g_bd.max_rd_count, want_csize,
            "the load read a whole cluster at a time, as ADR-0059 D5 requires");

    /* the guest changes the first and last sectors of the medium */
    memset(g_medium, 0x5Au, SECTOR);
    memset(g_medium + (DD_BYTES - SECTOR), 0xC3u, SECTOR);
    make_due();

    g_bd.n_wr = 0u;
    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_OK, "the write-back completes");

    for (i = 0u; i < g_bd.n_wr && i < MAX_CALLS; i++) {
        if (is_data_sector(g_bd.wr[i].lba)) {
            n_data_calls++;
            last_data_call = i;
            total_blocks += g_bd.wr[i].count;
        } else {
            n_window_calls++;
            if (i < first_window_call) {
                first_window_call = i;
            }
        }
    }

    /* D1 / D2: ONE call per contiguous fragment, with the fragment's own
     * first LBA and length, in file order. */
    snprintf(msg, sizeof msg,
             "one device write call per contiguous fragment (%u fragment(s))",
             fragment_count());
    check_u(n_data_calls, fragment_count(), msg);
    for (k = 0u; k < fragment_count() && k < n_data_calls; k++) {
        uint32_t lba = 0u, count = 0u;

        fragment_at(k, &lba, &count);
        snprintf(msg, sizeof msg,
                 "fragment %u is one call of %u block(s) at LBA %u, in file order",
                 k, count, lba);
        check(g_bd.wr[k].lba == lba && g_bd.wr[k].count == count, msg);
    }
    check_u(total_blocks, DD_BYTES / SECTOR,
            "the calls' concatenation is the whole image: 1,760 blocks");

    /* D3: the directory write is its own call, and it arrives AFTER the data
     * runs it follows. */
    check_u(n_window_calls, 1u, "the directory write is its own, single call");
    check(first_window_call > last_data_call,
          "and it arrives after every data run (order is preserved)");

    /* D4: runs= equals the number of device calls actually made. */
    line = line_with("storage: written");
    check(line != NULL, "the completed write-back prints its line");
    check_u(field_of(line, " runs="), g_bd.n_wr,
            "runs= equals the number of device write calls made (spec §4.5)");
    snprintf(msg, sizeof msg, "runs= reads %u: %u run(s) plus the directory write",
             fragment_count() + 1u, fragment_count());
    check_u(field_of(line, " runs="), fragment_count() + 1u, msg);

    /* The bytes really are on the card. */
    {
        static uint8_t back[DD_BYTES];
        uint32_t off = 0u;

        for (i = 0u; i < g_bd.n_rd_data; i++) {
            if (fseeko(g_bd.f, (off_t)g_bd.rd_data[i] * (off_t)SECTOR, SEEK_SET) != 0
                || fread(back + off, 1u, SECTOR, g_bd.f) != SECTOR) {
                fatal("cannot read the image back");
            }
            off += SECTOR;
        }
        check(memcmp(back, g_medium, DD_BYTES) == 0,
              "and every byte of the file on the card is the medium's");
    }
}

/* ====================================================================== */
/* D5-D7: a deferred failure, named by the phase it surfaced in            */
/* ====================================================================== */

/*
 * The documented shift (spec §4.4): a run's device failure can surface LATER
 * than the disk_write that contributed its sectors, and is named by the phase
 * it surfaced in - not by the phase the sectors came from.
 */
static void case_deferred_failure_write(void)
{
    const char *line;
    uint32_t lba = 0u, count = 0u, target;

    printf("D5. a fragmented image: the failure surfaces inside f_write, named `write`\n");
    case_setup("frag.img");
    check_i(load_synth1(&g_dev), AM_STORAGE_OK, "the load");
    check(fragment_count() >= 2u, "premise: the image's file really is fragmented");

    /* A block INSIDE the first run, but not its first: the run is flushed
     * when the second fragment arrives, which is inside f_write. */
    fragment_at(0u, &lba, &count);
    check(count >= 2u, "premise: the first fragment is more than one block");
    target = lba + count - 1u;
    g_bd.fail_lba = (long)target;

    memset(g_medium, 0x11u, SECTOR);
    make_due();
    g_bd.n_wr = 0u;
    lines_reset();

    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_WRITE, "the write-back is refused as `write`");
    line = line_with("writeback refused write");
    check(line != NULL, "and the refusal line names that phase");
    check_u(field_of(line, " dev="), 5u, "carrying the block device's own code");
    check_u(field_of(line, " lba="), target,
            "lba= names THE BLOCK THE DEVICE FAILED AT, not the run's first (I-lba)");
    check(line_with("storage: written") == NULL, "no completion line is printed");
}

static void case_deferred_failure_sync(void)
{
    const char *line;
    uint32_t target;

    printf("D7. a contiguous image: the run is flushed at f_sync, and is named `sync`\n");
    case_setup("base.img");
    check_i(load_synth1(&g_dev), AM_STORAGE_OK, "the load");
    check_u(fragment_count(), 1u, "premise: the file is contiguous, so there is ONE run");

    /* The whole 1,760-block run stays pending through f_write and can only
     * reach the card at the flush f_sync causes - which is what makes this
     * failure detectable there and nowhere earlier. */
    target = g_bd.rd_data[1000];
    g_bd.fail_lba = (long)target;

    memset(g_medium, 0x22u, SECTOR);
    make_due();
    g_bd.n_wr = 0u;
    lines_reset();

    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_SYNC, "the write-back is refused as `sync`");
    line = line_with("writeback refused sync");
    check(line != NULL, "and the refusal line names that phase");
    check_u(field_of(line, " lba="), target, "with lba= naming the failing block");
    check_u(g_bd.n_wr, 1u,
            "exactly one device call was made: the whole run, in one flush");
    check(line_with("storage: written") == NULL, "no completion line is printed");
}

static void case_failed_lba_null(void)
{
    const char *line;
    uint32_t target;

    printf("D6. with failed_lba NULL, the same refusal names the run's FIRST LBA\n");
    case_setup("base.img");
    check_i(load_synth1(&g_dev_null), AM_STORAGE_OK, "the load");
    check_u(fragment_count(), 1u, "premise: one run");

    target = g_bd.rd_data[1000];
    g_bd.fail_lba = (long)target;

    memset(g_medium, 0x33u, SECTOR);
    make_due();
    g_bd.n_wr = 0u;
    lines_reset();

    check_i(am_storage_writeback(&g_dev_null, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_SYNC, "the refusal is otherwise identical");
    line = line_with("writeback refused sync");
    check(line != NULL, "the same phase is named");
    check_u(field_of(line, " lba="), g_bd.rd_data[0],
            "and lba= is the run's first LBA - what a caller with no such notion means");
}

/* ====================================================================== */

int main(void)
{
    char cmd[2600];

    snprintf(g_dir, sizeof g_dir, "%s", AM_STORAGE_TEST_DIR);
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_dir);
    run_shell(cmd, "cannot make the image directory in the build tree");

    printf("=== R0466 run coalescing: one CMD25 run per contiguous fragment ===\n");

    write_payload("adf1.bin", DD_BYTES, 1u);
    write_payload("adf2.bin", DD_BYTES, 2u);
    write_payload("kernel8.bin", KERNEL8_BYTES, 3u);

    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_STORAGE_TEST_GENERATOR, g_dir);
    run_shell(cmd, "make_storage_images.sh could not build the card images");

    /* D1, D3, D4: a contiguous file, 512-byte clusters - the reference card's
     * own geometry, where the release either coalesces or delivers nothing. */
    case_runs("base.img", "D1. a contiguous image, 512-byte clusters", 1u);
    /* D2: one call per fragment, in file order. */
    case_runs("frag.img", "D2. a FRAGMENTED image", 1u);
    /* §6.1 C: the multi-sector seam paths, which no suite had ever
     * exercised - arrival with count > 1, where guard 2's per-sector loop and
     * the run's append rule meet. */
    case_runs("csize8.img", "C. an image with EIGHT-sector clusters (csize > 1)", 8u);

    case_deferred_failure_write();
    case_deferred_failure_sync();
    case_failed_lba_null();

    bd_close();

    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) {
        printf("  [PASS] R0466 storage runs: all %d checks\n", g_checks);
        return 0;
    }
    printf("  [FAIL] R0466 storage runs: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
