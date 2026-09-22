/*
 * storage_host_harness.h - R0463's host harness for the shipped storage unit,
 * shared by the releases that test that unit AFTER R0463.
 *
 * WHY A HEADER AND NOT A LIBRARY. Every function here is `static` and every
 * fixture is a file-scope object, because the harness was written as the
 * inside of one test executable and the cases reach into its state directly
 * (`g_medium`, `g_bd.reads`, `g_view`, ...). Making it a header keeps that
 * contract exactly - each including test gets its own private copy of the
 * whole harness - while letting a later release keep ITS cases in ITS OWN
 * directory, which is the rule Francesco set on 2026-09-22: a release's tests
 * live under releases/RXXXX/tests/, never appended to an older release's file.
 *
 * WHAT IT PROVIDES, unchanged from test_storage_rpi4.c where it lived:
 *   - check / check_i / check_u / fatal, and the g_checks / g_failures tally;
 *   - the captured-lines print sink and the test clock (g_env, g_clock_us);
 *   - the file-backed mock block device (g_dev / g_bd, with read/write counts
 *     and injectable failures);
 *   - the synthetic medium and its view (g_medium, g_view, sample(), and the
 *     real-am_disk_medium_t variants);
 *   - the image tooling: payloads, copies, raw edits, an INDEPENDENT FAT
 *     parser, mcopy extraction, sha256, fsck;
 *   - case_setup / keep_before / load_synth1.
 *
 * Including-file contract: call harness_begin() first in main (it writes the
 * payloads and builds the images through the pinned tools) and return
 * harness_end(name) last (it closes the device and prints the tally).
 */
#ifndef R0463_STORAGE_HOST_HARNESS_H
#define R0463_STORAGE_HOST_HARNESS_H

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/types.h>

#include "am_storage_rpi4.h"
#include "am_sha256.h"
#include "ff.h"
#include "diskio.h"
/* R0463 Gate 3 part 4 (spec §8.1 item 11, I-SD10): the RATIFIED medium type
 * itself, so the adapter the stage performs is exercised here rather than
 * asserted in a comment. The storage unit still names none of this - the view
 * is what it takes - which is the whole point being checked. */
#include "aminds/am_disk_medium.h"

#ifndef AM_STORAGE_TEST_DIR
#error "AM_STORAGE_TEST_DIR must name the build tree directory for the images"
#endif
#ifndef AM_STORAGE_TEST_GENERATOR
#error "AM_STORAGE_TEST_GENERATOR must name make_storage_images.sh"
#endif

#define SECTOR        512u
#define PART_LBA      2048u              /* make_storage_images.sh's -b */
#define DD_BYTES      AM_STORAGE_DD_BYTES
#define KERNEL8_BYTES 521320u            /* a kernel8.img-sized sibling (D8) */

static int g_checks;
static int g_failures;

static inline void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) {
        g_failures++;
        printf("  [FAIL] %s\n", what);
    }
}

static inline void check_i(int got, int want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %d (%s), want %d (%s)\n", what,
               got, am_storage_error_name(got), want, am_storage_error_name(want));
    }
}

static inline void check_u(uint64_t got, uint64_t want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %llu, want %llu\n", what,
               (unsigned long long)got, (unsigned long long)want);
    }
}

/* A setup failure is not a test failure to be counted and moved past: the
 * suite cannot mean anything without its images. */
static inline void fatal(const char *what)
{
    printf("  [FAIL] setup: %s\n", what);
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures + 1);
    printf("  [FAIL] R0463 am_storage_rpi4: the suite could not run\n");
    exit(1);
}

/* ====================================================================== */
/* The stage's side: the printed lines (spec §6)                          */
/* ====================================================================== */

#define MAX_LINES 64
#define MAX_LINE  600

static char g_lines[MAX_LINES][MAX_LINE];
static int  g_n_lines;

static inline void cap_print(void *ctx, const char *line)
{
    (void)ctx;
    if (g_n_lines < MAX_LINES) {
        snprintf(g_lines[g_n_lines], sizeof g_lines[0], "%s", line);
        g_n_lines++;
    }
}

static uint64_t g_clock_us;

static inline uint64_t cap_now(void *ctx)
{
    (void)ctx;
    g_clock_us += 7u;               /* deterministic, and never zero-length */
    return g_clock_us;
}

static const am_storage_env_t g_env = { cap_print, cap_now, NULL };

static inline void lines_reset(void)
{
    g_n_lines = 0;
}

static inline const char *line_with(const char *needle)
{
    int i;

    for (i = 0; i < g_n_lines; i++) {
        if (strstr(g_lines[i], needle) != NULL) {
            return g_lines[i];
        }
    }
    return NULL;
}

static inline const char *last_line(void)
{
    return (g_n_lines > 0) ? g_lines[g_n_lines - 1] : "";
}

/* ====================================================================== */
/* The block device: a file (ADR-0059 D8, spec §1.2)                      */
/* ====================================================================== */

typedef struct {
    FILE    *f;
    char     path[1024];
    uint32_t reads, writes;
    int      fail_write_lba;     /* the write of this LBA fails; -1 = none  */
    int      fail_read_lba;
    int      probe_on_first_write;
    uint32_t probe_lba;          /* an LBA outside the whitelist            */
    int      probe_result;       /* the DRESULT the seam returned           */
    int      probe_done;
    /* R0463 Gate 4 (guard 5's short-write branch): a raw FAT edit made from
     * inside the block device, at the write-back's first write - see
     * case_guard5_short_write for why it cannot be made before it. */
    int      trunc_on_first_write;
    uint64_t trunc_off;          /* the byte offset of the FAT entry        */
    uint32_t trunc_value;        /* what to store there                     */
    int      trunc_done;
} bdev_t;

static bdev_t g_bd;

static inline int bd_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count)
{
    bdev_t *b = (bdev_t *)dev;

    b->reads++;
    if (b->fail_read_lba >= 0 && (uint32_t)b->fail_read_lba >= lba &&
        (uint32_t)b->fail_read_lba < lba + count) {
        return 7;                                   /* a device error code */
    }
    if (fseeko(b->f, (off_t)lba * (off_t)SECTOR, SEEK_SET) != 0) {
        return 8;
    }
    if (fread(buf, 1u, (size_t)count * SECTOR, b->f) != (size_t)count * SECTOR) {
        return 9;
    }
    return 0;
}

static inline int bd_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count)
{
    bdev_t *b = (bdev_t *)dev;

    b->writes++;

    /* ADR-0059 D8: "the whitelist refusing an out-of-set LBA, with the image
     * unchanged". The only way to reach the armed seam's refusal without a
     * FatFs defect is to call it while it is armed - which is here, inside
     * the block device, during the write-back's very first write, before
     * anything has been written. */
    if (b->probe_on_first_write && !b->probe_done) {
        static uint8_t probe_buf[SECTOR];

        b->probe_done = 1;
        memset(probe_buf, 0xA5, sizeof probe_buf);
        b->probe_result = (int)disk_write(0, probe_buf, (LBA_t)b->probe_lba, 1u);
        return 11;              /* nothing written: the image stays identical */
    }

    /* R0463 Gate 4: the chain loses its tail WHILE the write runs. A raw
     * edit, never through FatFs (ADR-0059 D8), written with a separate handle
     * and closed at once so the seam's own reads see it. */
    if (b->trunc_on_first_write && !b->trunc_done) {
        FILE *g = fopen(b->path, "r+b");
        uint8_t e[4];

        b->trunc_done = 1;
        e[0] = (uint8_t)(b->trunc_value & 0xFFu);
        e[1] = (uint8_t)((b->trunc_value >> 8) & 0xFFu);
        e[2] = (uint8_t)((b->trunc_value >> 16) & 0xFFu);
        e[3] = (uint8_t)((b->trunc_value >> 24) & 0x0Fu);
        if (g == NULL || fseeko(g, (off_t)b->trunc_off, SEEK_SET) != 0 ||
            fwrite(e, 1u, 4u, g) != 4u) {
            fatal("the mid-write FAT edit failed");
        }
        (void)fclose(g);
    }

    if (b->fail_write_lba >= 0 && (uint32_t)b->fail_write_lba >= lba &&
        (uint32_t)b->fail_write_lba < lba + count) {
        return 5;
    }
    if (fseeko(b->f, (off_t)lba * (off_t)SECTOR, SEEK_SET) != 0) {
        return 8;
    }
    if (fwrite(buf, 1u, (size_t)count * SECTOR, b->f) != (size_t)count * SECTOR) {
        return 9;
    }
    (void)fflush(b->f);
    return 0;
}

/* R0466: failed_lba is NULL here, deliberately. R0463's whole suite
 * therefore re-runs against the "may be NULL" half of the interface (spec
 * §4.4), where lba= names the run's first LBA; R0466's own suite drives the
 * half that reports the failing block. */
static am_storage_blockdev_t g_dev = { bd_read, bd_write, NULL, &g_bd };

static inline void bd_open(const char *path)
{
    if (g_bd.f != NULL) {
        (void)fclose(g_bd.f);
    }
    memset(&g_bd, 0, sizeof g_bd);
    g_bd.fail_write_lba = -1;
    g_bd.fail_read_lba = -1;
    snprintf(g_bd.path, sizeof g_bd.path, "%s", path);
    g_bd.f = fopen(path, "r+b");
    if (g_bd.f == NULL) {
        fatal("cannot open the working image");
    }
}

static inline void bd_close(void)
{
    if (g_bd.f != NULL) {
        (void)fclose(g_bd.f);
        g_bd.f = NULL;
    }
}

/* ====================================================================== */
/* The medium, as R0462 will present it (I-SD10)                          */
/* ====================================================================== */

static uint8_t  g_medium[DD_BYTES];
static uint32_t g_generation;
static am_storage_quiet_t g_quiet_answer;

static inline void quiet_query(void *ctx, am_storage_quiet_t *out)
{
    (void)ctx;
    *out = g_quiet_answer;
}

static const am_storage_medium_view_t g_view = {
    g_medium, &g_generation, quiet_query, NULL
};

static inline void medium_reset(void)
{
    memset(g_medium, 0, sizeof g_medium);
    g_generation = 0u;
    g_quiet_answer.quiet = 1;
    g_quiet_answer.last_write_cck = 0u;
    g_quiet_answer.generation = 0u;
}

static inline int medium_is_zero(void)
{
    size_t i;

    for (i = 0u; i < sizeof g_medium; i++) {
        if (g_medium[i] != 0u) {
            return 0;
        }
    }
    return 1;
}

static inline void sample(int quiet, uint32_t generation)
{
    g_quiet_answer.quiet = quiet;
    g_quiet_answer.generation = generation;
    g_generation = generation;
}

/* ====================================================================== */
/* The stage's adapter over the RATIFIED medium (spec §8.1 item 11, I-SD10) */
/* ====================================================================== */

/*
 * The same three assignments main.c's ks_storage_load makes, over a real
 * am_disk_medium_t: bytes and generation come from the medium (ADR-0061 D1),
 * the writes-quiet query does NOT - it is the machine's entry (D5.4), which
 * is why this is a callback and not a third medium field.
 */
static am_disk_medium_t g_real_medium;

static inline void real_quiet_query(void *ctx, am_storage_quiet_t *out)
{
    (void)ctx;
    *out = g_quiet_answer;
}

static am_storage_medium_view_t g_real_view;

static inline void real_view_bind(void)
{
    g_real_view.bytes = g_real_medium.bytes;
    g_real_view.generation = &g_real_medium.generation;
    g_real_view.quiet = real_quiet_query;
    g_real_view.quiet_ctx = NULL;
}

static inline void real_medium_reset(void)
{
    memset(g_real_medium.bytes, 0, sizeof g_real_medium.bytes);
    g_real_medium.generation = 0u;
    real_view_bind();
    g_quiet_answer.quiet = 1;
    g_quiet_answer.last_write_cck = 0u;
    g_quiet_answer.generation = 0u;
}

/* The stage samples the medium's own counter, so both move together. */
static inline void real_sample(int quiet, uint32_t generation)
{
    g_quiet_answer.quiet = quiet;
    g_quiet_answer.generation = generation;
    g_real_medium.generation = generation;
}

/* ====================================================================== */
/* Files, payloads and raw edits                                          */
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
static inline void path_of(char *out, size_t n, const char *name)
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

/* Every sector distinct: a 32-bit xorshift seeded with the file's id and the
 * sector number (spec §8.2). */
static inline void write_payload(const char *name, uint32_t bytes, uint32_t id)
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

static inline void read_file(const char *path, uint8_t *buf, uint32_t bytes)
{
    FILE *f = fopen(path, "rb");

    if (f == NULL || fread(buf, 1u, bytes, f) != bytes) {
        fatal("cannot read a file back");
    }
    (void)fclose(f);
}

/* Sizes are asked for by NAME, like everything else in this file: the test
 * runs with the source tree as its working directory (the `verify` target's
 * WORKING_DIRECTORY), and the images live in the build tree. */
static inline long file_size(const char *name)
{
    char path[1024];
    FILE *f;
    long n;

    path_of(path, sizeof path, name);
    f = fopen(path, "rb");

    if (f == NULL) {
        return -1;
    }
    (void)fseek(f, 0, SEEK_END);
    n = ftell(f);
    (void)fclose(f);
    return n;
}

static inline void run_shell(const char *cmd, const char *what)
{
    int rc = system(cmd);

    if (rc != 0) {
        printf("  [FAIL] setup command failed (%d): %s\n", rc, cmd);
        fatal(what);
    }
}

static inline void copy_image(const char *from, const char *to)
{
    char cmd[2400];

    snprintf(cmd, sizeof cmd, "cp --sparse=always -f '%s/%s' '%s/%s'",
             g_dir, from, g_dir, to);
    run_shell(cmd, "cannot copy an image");
}

/* Raw edits and raw reads: never through FatFs (ADR-0059 D8). */
static inline void img_write(const char *img, uint64_t off, const void *data, size_t n)
{
    char path[1024];
    FILE *f;

    path_of(path, sizeof path, img);
    f = fopen(path, "r+b");
    if (f == NULL || fseeko(f, (off_t)off, SEEK_SET) != 0 ||
        fwrite(data, 1u, n, f) != n) {
        fatal("raw edit failed");
    }
    (void)fclose(f);
}

static inline void img_read(const char *img, uint64_t off, void *data, size_t n)
{
    char path[1024];
    FILE *f;

    path_of(path, sizeof path, img);
    f = fopen(path, "rb");
    if (f == NULL || fseeko(f, (off_t)off, SEEK_SET) != 0 ||
        fread(data, 1u, n, f) != n) {
        fatal("raw read failed");
    }
    (void)fclose(f);
}

/* The whole image, compared byte for byte. Returns the first differing
 * sector, or -1. */
static inline long images_differ_at(const char *a, const char *b)
{
    char pa[1024], pb[1024];
    FILE *fa, *fb;
    static uint8_t ba[1u << 20], bb[1u << 20];
    uint64_t off = 0u;
    long diff = -1;

    path_of(pa, sizeof pa, a);
    path_of(pb, sizeof pb, b);
    fa = fopen(pa, "rb");
    fb = fopen(pb, "rb");
    if (fa == NULL || fb == NULL) {
        fatal("cannot compare images");
    }
    for (;;) {
        size_t na = fread(ba, 1u, sizeof ba, fa);
        size_t nb = fread(bb, 1u, sizeof bb, fb);
        size_t i;

        if (na != nb) {
            diff = (long)(off / SECTOR);
            break;
        }
        if (na == 0u) {
            break;
        }
        if (memcmp(ba, bb, na) != 0) {
            for (i = 0u; i < na; i++) {
                if (ba[i] != bb[i]) {
                    diff = (long)((off + i) / SECTOR);
                    break;
                }
            }
            break;
        }
        off += na;
    }
    (void)fclose(fa);
    (void)fclose(fb);
    return diff;
}

/* Every sector whose content changed between two images. */
static inline uint32_t changed_sectors(const char *a, const char *b,
                                uint32_t *out, uint32_t max)
{
    char pa[1024], pb[1024];
    FILE *fa, *fb;
    static uint8_t sa[SECTOR], sb[SECTOR];
    uint32_t lba = 0u, n = 0u;

    path_of(pa, sizeof pa, a);
    path_of(pb, sizeof pb, b);
    fa = fopen(pa, "rb");
    fb = fopen(pb, "rb");
    if (fa == NULL || fb == NULL) {
        fatal("cannot compare images");
    }
    for (;;) {
        size_t na = fread(sa, 1u, SECTOR, fa);
        size_t nb = fread(sb, 1u, SECTOR, fb);

        if (na != SECTOR || nb != SECTOR) {
            break;
        }
        if (memcmp(sa, sb, SECTOR) != 0) {
            if (n < max) {
                out[n] = lba;
            }
            n++;
        }
        lba++;
    }
    (void)fclose(fa);
    (void)fclose(fb);
    return n;
}

/* ====================================================================== */
/* This file's OWN FAT parser (independent of FatFs)                      */
/* ====================================================================== */

typedef struct {
    uint32_t spc, rsvd, nfat, fatsz, root_clus;
    uint32_t fatbase, database;
} fatinfo_t;

typedef struct {
    uint32_t sect, off, clus, size;
    uint8_t  attr;
} dirent_t;

static inline uint32_t rd16(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
static inline uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline void fat_parse(const char *img, fatinfo_t *fi)
{
    uint8_t bs[SECTOR];

    img_read(img, (uint64_t)PART_LBA * SECTOR, bs, sizeof bs);
    if (rd16(bs + 11) != SECTOR) {
        fatal("the image's sector size is not 512");
    }
    fi->spc = bs[13];
    fi->rsvd = rd16(bs + 14);
    fi->nfat = bs[16];
    fi->fatsz = rd16(bs + 22);
    if (fi->fatsz == 0u) {
        fi->fatsz = rd32(bs + 36);
    }
    fi->root_clus = rd32(bs + 44);
    fi->fatbase = PART_LBA + fi->rsvd;
    fi->database = PART_LBA + fi->rsvd + fi->nfat * fi->fatsz +
                   (rd16(bs + 17) * 32u) / SECTOR;   /* root entries: 0 on FAT32 */
}

static inline uint32_t fat_get(const char *img, const fatinfo_t *fi, uint32_t clus)
{
    uint8_t e[4];

    img_read(img, (uint64_t)fi->fatbase * SECTOR + (uint64_t)clus * 4u, e, sizeof e);
    return rd32(e) & 0x0FFFFFFFu;
}

static inline void fat_set(const char *img, const fatinfo_t *fi, uint32_t clus, uint32_t val)
{
    uint8_t e[4];

    e[0] = (uint8_t)(val & 0xFFu);
    e[1] = (uint8_t)((val >> 8) & 0xFFu);
    e[2] = (uint8_t)((val >> 16) & 0xFFu);
    e[3] = (uint8_t)((val >> 24) & 0x0Fu);
    img_write(img, (uint64_t)fi->fatbase * SECTOR + (uint64_t)clus * 4u, e, sizeof e);
}

static inline uint32_t clus_sect(const fatinfo_t *fi, uint32_t clus)
{
    return fi->database + (clus - 2u) * fi->spc;
}

static inline uint32_t fat_chain(const char *img, const fatinfo_t *fi, uint32_t start,
                          uint32_t *out, uint32_t max)
{
    uint32_t n = 0u, c = start;

    while (c >= 2u && c < 0x0FFFFFF8u && n < max) {
        out[n++] = c;
        c = fat_get(img, fi, c);
    }
    return n;
}

/* Find an 8.3 entry (11 raw bytes, e.g. "SYNTH1  ADF") in a directory
 * chain. LFN entries, deleted entries and the volume label are skipped. */
static inline int fat_find(const char *img, const fatinfo_t *fi, uint32_t dir_clus,
                    const char *sfn11, dirent_t *out)
{
    uint32_t chain[64];
    uint32_t n = fat_chain(img, fi, dir_clus, chain, 64u);
    uint32_t i, s, o;
    uint8_t buf[SECTOR];

    for (i = 0u; i < n; i++) {
        for (s = 0u; s < fi->spc; s++) {
            uint32_t lba = clus_sect(fi, chain[i]) + s;

            img_read(img, (uint64_t)lba * SECTOR, buf, sizeof buf);
            for (o = 0u; o < SECTOR; o += 32u) {
                if (buf[o] == 0x00u) {
                    return 0;                    /* the end of the directory */
                }
                /* The volume label is skipped as well as deleted and LFN
                 * entries: mkfs.fat -n AMINDS puts a label entry named
                 * "AMINDS     " in the root, with the same eleven bytes as
                 * the /aminds directory and a start cluster of 0. */
                if (buf[o] == 0xE5u || (buf[o + 11u] & 0x0Fu) == 0x0Fu ||
                    (buf[o + 11u] & 0x08u) != 0u) {
                    continue;
                }
                if (memcmp(buf + o, sfn11, 11u) == 0) {
                    out->sect = lba;
                    out->off = o;
                    out->attr = buf[o + 11];
                    out->clus = (rd16(buf + o + 20) << 16) | rd16(buf + o + 26);
                    out->size = rd32(buf + o + 28);
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* The entries f_readdir must report: not deleted, not LFN, not the volume
 * label, and not a dot entry. */
static inline uint32_t fat_count_entries(const char *img, const fatinfo_t *fi, uint32_t dir_clus)
{
    uint32_t chain[64];
    uint32_t n = fat_chain(img, fi, dir_clus, chain, 64u);
    uint32_t i, s, o, count = 0u;
    uint8_t buf[SECTOR];

    for (i = 0u; i < n; i++) {
        for (s = 0u; s < fi->spc; s++) {
            img_read(img, (uint64_t)(clus_sect(fi, chain[i]) + s) * SECTOR, buf, sizeof buf);
            for (o = 0u; o < SECTOR; o += 32u) {
                if (buf[o] == 0x00u) {
                    return count;
                }
                if (buf[o] == 0xE5u || (buf[o + 11] & 0x0Fu) == 0x0Fu ||
                    (buf[o + 11] & 0x08u) != 0u || buf[o] == '.') {
                    continue;
                }
                count++;
            }
        }
    }
    return count;
}

static inline uint32_t find_free_cluster(const char *img, const fatinfo_t *fi, uint32_t from)
{
    uint32_t c;

    for (c = from; c < from + 40000u; c++) {
        if (fat_get(img, fi, c) == 0u) {
            return c;
        }
    }
    fatal("no free cluster found in the image");
    return 0u;
}

/* The layout the tests need, read once per image. */
typedef struct {
    fatinfo_t fi;
    uint32_t  disks_clus;
    dirent_t  adf;                   /* SYNTH1.ADF */
    uint32_t  chain[AM_STORAGE_MAX_CLUSTERS];
    uint32_t  n_chain;
} layout_t;

static inline void layout_of(const char *img, layout_t *L)
{
    dirent_t aminds, disks;

    fat_parse(img, &L->fi);
    if (!fat_find(img, &L->fi, L->fi.root_clus, "AMINDS     ", &aminds)) {
        fatal("no /aminds directory in the image");
    }
    if (!fat_find(img, &L->fi, aminds.clus, "DISKS      ", &disks)) {
        fatal("no /aminds/disks directory in the image");
    }
    L->disks_clus = disks.clus;
    if (!fat_find(img, &L->fi, L->disks_clus, "SYNTH1  ADF", &L->adf)) {
        fatal("no SYNTH1.ADF in /aminds/disks");
    }
    L->n_chain = fat_chain(img, &L->fi, L->adf.clus, L->chain, AM_STORAGE_MAX_CLUSTERS);
}

/* ====================================================================== */
/* External oracles: sha256sum, mcopy, fsck.fat                           */
/* ====================================================================== */

static inline void sha256_of_file(const char *name, char out[65])
{
    char cmd[2200];
    FILE *p;

    snprintf(cmd, sizeof cmd, "sha256sum '%s/%s'", g_dir, name);
    p = popen(cmd, "r");
    if (p == NULL || fscanf(p, "%64s", out) != 1) {
        fatal("sha256sum failed - GNU coreutils is a prerequisite of this test");
    }
    (void)pclose(p);
    out[64] = '\0';
}

static inline void mcopy_extract(const char *img, const char *in_image, const char *to)
{
    char cmd[3000];

    snprintf(cmd, sizeof cmd,
             "mcopy -n -i '%s/%s'@@%llu '::%s' '%s/%s' 2>/dev/null",
             g_dir, img, (unsigned long long)PART_LBA * SECTOR, in_image, g_dir, to);
    run_shell(cmd, "mcopy could not extract the file from the image");
}

static inline int fsck_clean(const char *img)
{
    char cmd[4400];        /* three copies of the directory path, plus img */

    snprintf(cmd, sizeof cmd,
             "dd if='%s/%s' of='%s/.fsck.img' bs=512 skip=%u status=none && "
             "/usr/sbin/fsck.fat -n '%s/.fsck.img' >/dev/null 2>&1",
             g_dir, img, g_dir, PART_LBA, g_dir);
    return system(cmd) == 0;
}

/* ====================================================================== */
/* Case helpers                                                           */
/* ====================================================================== */

/* A fresh working copy of a pristine image, opened as the block device, with
 * a "before" copy kept for the byte-for-byte comparisons. */
static inline void open_work(void)
{
    char path[1024];

    path_of(path, sizeof path, "work.img");
    bd_open(path);
}

static inline void case_setup(const char *pristine, layout_t *L)
{
    bd_close();
    copy_image(pristine, "work.img");
    if (L != NULL) {
        layout_of("work.img", L);
    }
    open_work();
    medium_reset();
    lines_reset();
}

static inline void keep_before(void)
{
    bd_close();
    copy_image("work.img", "before.img");
    open_work();
}

/* The load that most cases start from. */
static inline int load_synth1(void)
{
    return am_storage_load(&g_dev, &g_env, "SYNTH1.ADF", &g_view, g_clock_us);
}

/* ====================================================================== */
/* The cases                                                              */
/* ====================================================================== */

/* ---- the frame every including test runs inside ------------------------ */

static inline void harness_begin(void)
{
    char cmd[2600];

    snprintf(g_dir, sizeof g_dir, "%s", AM_STORAGE_TEST_DIR);
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_dir);
    run_shell(cmd, "cannot make the image directory in the build tree");

    /* The payloads are written here, synthetic, every sector distinct. */
    write_payload("adf1.bin", DD_BYTES, 1u);
    write_payload("adf2.bin", DD_BYTES, 2u);
    write_payload("kernel8.bin", KERNEL8_BYTES, 3u);

    /* The images come from the pinned, independent tools. A missing tool is a
     * failure, never a skip (spec §8.2). */
    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_STORAGE_TEST_GENERATOR, g_dir);
    run_shell(cmd, "make_storage_images.sh could not build the card images");
}

static inline int harness_end(const char *name)
{
    bd_close();
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) {
        printf("  [PASS] %s: all %d checks\n", name, g_checks);
        return 0;
    }
    printf("  [FAIL] %s: %d of %d checks failed\n", name, g_failures, g_checks);
    return 1;
}

#endif /* R0463_STORAGE_HOST_HARNESS_H */
