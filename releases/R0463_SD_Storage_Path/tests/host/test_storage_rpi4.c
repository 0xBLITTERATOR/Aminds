/*
 * test_storage_rpi4.c - R0463 Gate 3 part 2, specs/sd_storage_path.md §8.1
 * item 7 and §8.2; ADR-0059 D8's two host lists.
 *
 * OBJECTIVE. The storage file - the disk_* seam, the load, the cycle
 * refusals, guards 1-5 and CONV-SD8 - checked on the host against REAL FAT
 * card images, before any board.
 *
 * CONFIGURATION: host, `verify`. It links the SHIPPED translation unit
 * src/hal/rpi4/am_storage_rpi4.c with the pinned FatFs and drives it through
 * an injected, file-backed block device (ADR-0059 D8: "It compiles hosted
 * unchanged, and the host tests run it, not a replica"). No AArch64 host is
 * needed: this unit has no MMIO at all.
 *
 * INDEPENDENCE, three ways (ADR-0060 S2 "Test independence"):
 *   - the images are built by dosfstools and mtools, at pinned versions, by
 *     tests/host/make_storage_images.sh - never by FatFs's own f_mkfs;
 *   - the corruptions are raw byte edits, never made through FatFs;
 *   - this file carries its OWN FAT parser (the BPB, the FAT, the directory)
 *     so the chains it corrupts, the preconditions it asserts and the
 *     whitelist it verifies are not read with the library under test.
 *
 * THE FILES ARE SYNTHETIC. Every payload is generated here, with every
 * 512-byte sector distinct, so a mis-mapped sector cannot pass unnoticed. No
 * ADF and no ROM is ever read (Manifest: those live outside the repository
 * and are never copied).
 *
 * IT NEVER SKIPS. A missing tool, a missing image or an unexpected layout is
 * a FAILURE, printed, not a silent pass (spec §8.2).
 *
 * PASS: every check holds (the summary line prints the count).
 */
/* The root build compiles with -std=c17 (CMAKE_C_EXTENSIONS OFF), so POSIX's
 * fseeko, popen and pclose - which this test needs to drive a file-backed
 * block device and to call sha256sum, mcopy and fsck.fat - must be asked for
 * explicitly. */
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

static void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) {
        g_failures++;
        printf("  [FAIL] %s\n", what);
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

static void check_u(uint64_t got, uint64_t want, const char *what)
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
static void fatal(const char *what)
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
    g_clock_us += 7u;               /* deterministic, and never zero-length */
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

static const char *last_line(void)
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

static int bd_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count)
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

static int bd_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count)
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

static void bd_open(const char *path)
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

static void bd_close(void)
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

static int medium_is_zero(void)
{
    size_t i;

    for (i = 0u; i < sizeof g_medium; i++) {
        if (g_medium[i] != 0u) {
            return 0;
        }
    }
    return 1;
}

static void sample(int quiet, uint32_t generation)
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

static void real_quiet_query(void *ctx, am_storage_quiet_t *out)
{
    (void)ctx;
    *out = g_quiet_answer;
}

static am_storage_medium_view_t g_real_view;

static void real_view_bind(void)
{
    g_real_view.bytes = g_real_medium.bytes;
    g_real_view.generation = &g_real_medium.generation;
    g_real_view.quiet = real_quiet_query;
    g_real_view.quiet_ctx = NULL;
}

static void real_medium_reset(void)
{
    memset(g_real_medium.bytes, 0, sizeof g_real_medium.bytes);
    g_real_medium.generation = 0u;
    real_view_bind();
    g_quiet_answer.quiet = 1;
    g_quiet_answer.last_write_cck = 0u;
    g_quiet_answer.generation = 0u;
}

/* The stage samples the medium's own counter, so both move together. */
static void real_sample(int quiet, uint32_t generation)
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

/* Every sector distinct: a 32-bit xorshift seeded with the file's id and the
 * sector number (spec §8.2). */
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

static void read_file(const char *path, uint8_t *buf, uint32_t bytes)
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
static long file_size(const char *name)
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

static void run_shell(const char *cmd, const char *what)
{
    int rc = system(cmd);

    if (rc != 0) {
        printf("  [FAIL] setup command failed (%d): %s\n", rc, cmd);
        fatal(what);
    }
}

static void copy_image(const char *from, const char *to)
{
    char cmd[2400];

    snprintf(cmd, sizeof cmd, "cp --sparse=always -f '%s/%s' '%s/%s'",
             g_dir, from, g_dir, to);
    run_shell(cmd, "cannot copy an image");
}

/* Raw edits and raw reads: never through FatFs (ADR-0059 D8). */
static void img_write(const char *img, uint64_t off, const void *data, size_t n)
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

static void img_read(const char *img, uint64_t off, void *data, size_t n)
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
static long images_differ_at(const char *a, const char *b)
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
static uint32_t changed_sectors(const char *a, const char *b,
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

static uint32_t rd16(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void fat_parse(const char *img, fatinfo_t *fi)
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

static uint32_t fat_get(const char *img, const fatinfo_t *fi, uint32_t clus)
{
    uint8_t e[4];

    img_read(img, (uint64_t)fi->fatbase * SECTOR + (uint64_t)clus * 4u, e, sizeof e);
    return rd32(e) & 0x0FFFFFFFu;
}

static void fat_set(const char *img, const fatinfo_t *fi, uint32_t clus, uint32_t val)
{
    uint8_t e[4];

    e[0] = (uint8_t)(val & 0xFFu);
    e[1] = (uint8_t)((val >> 8) & 0xFFu);
    e[2] = (uint8_t)((val >> 16) & 0xFFu);
    e[3] = (uint8_t)((val >> 24) & 0x0Fu);
    img_write(img, (uint64_t)fi->fatbase * SECTOR + (uint64_t)clus * 4u, e, sizeof e);
}

static uint32_t clus_sect(const fatinfo_t *fi, uint32_t clus)
{
    return fi->database + (clus - 2u) * fi->spc;
}

static uint32_t fat_chain(const char *img, const fatinfo_t *fi, uint32_t start,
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
static int fat_find(const char *img, const fatinfo_t *fi, uint32_t dir_clus,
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
static uint32_t fat_count_entries(const char *img, const fatinfo_t *fi, uint32_t dir_clus)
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

static uint32_t find_free_cluster(const char *img, const fatinfo_t *fi, uint32_t from)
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

static void layout_of(const char *img, layout_t *L)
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

static void sha256_of_file(const char *name, char out[65])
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

static void mcopy_extract(const char *img, const char *in_image, const char *to)
{
    char cmd[3000];

    snprintf(cmd, sizeof cmd,
             "mcopy -n -i '%s/%s'@@%llu '::%s' '%s/%s' 2>/dev/null",
             g_dir, img, (unsigned long long)PART_LBA * SECTOR, in_image, g_dir, to);
    run_shell(cmd, "mcopy could not extract the file from the image");
}

static int fsck_clean(const char *img)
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
static void open_work(void)
{
    char path[1024];

    path_of(path, sizeof path, "work.img");
    bd_open(path);
}

static void case_setup(const char *pristine, layout_t *L)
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

static void keep_before(void)
{
    bd_close();
    copy_image("work.img", "before.img");
    open_work();
}

/* The load that most cases start from. */
static int load_synth1(void)
{
    return am_storage_load(&g_dev, &g_env, "SYNTH1.ADF", &g_view, g_clock_us);
}

/* ====================================================================== */
/* The cases                                                              */
/* ====================================================================== */

static void case_listing(void)
{
    layout_t L;
    uint32_t expected;
    char want[300];

    case_setup("base.img", &L);
    expected = fat_count_entries("work.img", &L.fi, L.disks_clus);
    check(expected >= 14u, "the base image's disks directory holds the entries this suite needs");

    check_i(am_storage_list(&g_dev, &g_env), AM_STORAGE_OK, "list of /aminds/disks");
    check(line_with("storage: entry SYNTH1.ADF 901120") != NULL,
          "the 8.3 name is listed with its size");
    check(line_with("storage: entry Synthetic long name disk two.adf 901120") != NULL,
          "the long name is listed IN FULL (ADR-0060 S3.7, the bounded FILINFO copy)");
    snprintf(want, sizeof want, "storage: %u entries in /aminds/disks", expected);
    check_u(strcmp(last_line(), want) == 0 ? 1u : 0u, 1u,
            "the entry count equals this file's own count of the directory");
    if (strcmp(last_line(), want) != 0) {
        printf("        got '%s', want '%s'\n", last_line(), want);
    }
}

static void case_load_and_hash(void)
{
    layout_t L;
    static uint8_t payload[DD_BYTES];
    char path[1024], sha[65], want[200];
    const char *line;

    case_setup("base.img", &L);
    check_u(L.n_chain, 1760u, "SYNTH1.ADF occupies 1,760 clusters at a 512-byte cluster");

    check_i(load_synth1(), AM_STORAGE_OK, "the load of SYNTH1.ADF");

    path_of(path, sizeof path, "adf1.bin");
    read_file(path, payload, DD_BYTES);
    check(memcmp(g_medium, payload, DD_BYTES) == 0,
          "every one of the 901,120 bytes reached the medium, in order");

    line = line_with("storage: loaded SYNTH1.ADF");
    check(line != NULL, "the load prints its line");
    if (line != NULL) {
        check(strstr(line, "bytes=901120 clusters=1760 sectors=1760") != NULL,
              "the line carries the byte, cluster and sector counts");
        sha256_of_file("adf1.bin", sha);
        snprintf(want, sizeof want, "sha256=%s", sha);
        check(strstr(line, want) != NULL,
              "the SHA-256 equals sha256sum's of the same file (spec §7, §8.1 item 5)");
        check(strstr(line, " stop=0us") == NULL, "the stop's duration is measured");
    }

    /* The long name, opened by name. */
    lines_reset();
    medium_reset();
    check_i(am_storage_load(&g_dev, &g_env, "Synthetic long name disk two.adf",
                            &g_view, g_clock_us),
            AM_STORAGE_OK, "the load of the long-name image");
    path_of(path, sizeof path, "adf2.bin");
    read_file(path, payload, DD_BYTES);
    check(memcmp(g_medium, payload, DD_BYTES) == 0,
          "the long-name image's bytes reached the medium");
}

static void case_fragmented_load(void)
{
    layout_t L;
    static uint8_t payload[DD_BYTES];
    char path[1024];
    uint32_t i, fragments = 1u;

    case_setup("frag.img", &L);
    for (i = 1u; i < L.n_chain; i++) {
        if (L.chain[i] != L.chain[i - 1u] + 1u) {
            fragments++;
        }
    }
    check(fragments >= 2u, "the fragmented image's file really is fragmented (ADR-0059 D8)");

    check_i(load_synth1(), AM_STORAGE_OK, "the load over a fragmented chain");
    path_of(path, sizeof path, "adf1.bin");
    read_file(path, payload, DD_BYTES);
    check(memcmp(g_medium, payload, DD_BYTES) == 0,
          "a fragmented chain still delivers the bytes in file order");
}

static void case_refusals(void)
{
    layout_t L;
    uint8_t entry[32];
    uint32_t size_le;
    dirent_t disks_entry, aminds;
    uint8_t deleted = 0xE5u;

    /* a name that is not there */
    case_setup("base.img", &L);
    check_i(am_storage_load(&g_dev, &g_env, "NOSUCH.ADF", &g_view, g_clock_us),
            AM_STORAGE_ERR_OPEN, "a name that is not in the directory: open");
    check(line_with("load refused open") != NULL, "and it prints the refusal");
    check(medium_is_zero(), "the medium is left empty (I-SD11)");

    /* a name that is not a name */
    lines_reset();
    check_i(am_storage_load(&g_dev, &g_env, "../KERNEL8.IMG", &g_view, g_clock_us),
            AM_STORAGE_ERR_ARGUMENT, "a path instead of a name: argument");

    /* the wrong size, by raw edit of the directory entry */
    case_setup("base.img", &L);
    size_le = DD_BYTES + 512u;
    {
        uint8_t v[4] = { (uint8_t)(size_le & 0xFFu), (uint8_t)((size_le >> 8) & 0xFFu),
                         (uint8_t)((size_le >> 16) & 0xFFu), (uint8_t)((size_le >> 24) & 0xFFu) };
        img_write("work.img", (uint64_t)L.adf.sect * SECTOR + L.adf.off + 28u, v, 4u);
    }
    keep_before();
    check_i(load_synth1(), AM_STORAGE_ERR_SIZE, "a file that is not 901,120 bytes: size");
    check(medium_is_zero(), "and nothing of it reached the medium");
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "a refused load writes nothing to the card");

    /* the directory itself, removed by raw edit */
    case_setup("base.img", &L);
    fat_parse("work.img", &L.fi);
    if (!fat_find("work.img", &L.fi, L.fi.root_clus, "AMINDS     ", &aminds)) {
        fatal("the /aminds entry vanished");
    }
    if (!fat_find("work.img", &L.fi, aminds.clus, "DISKS      ", &disks_entry)) {
        fatal("the /aminds/disks entry vanished");
    }
    img_write("work.img", (uint64_t)disks_entry.sect * SECTOR + disks_entry.off, &deleted, 1u);
    lines_reset();
    check_i(am_storage_load(&g_dev, &g_env, "SYNTH1.ADF", &g_view, g_clock_us),
            AM_STORAGE_ERR_NO_DIRECTORY, "a missing /aminds/disks: no-directory (ADR-0059 D6)");
    lines_reset();
    check_i(am_storage_list(&g_dev, &g_env), AM_STORAGE_ERR_NO_DIRECTORY,
            "and the listing refuses it too, with a printed line");
    check(line_with("list refused no-directory") != NULL, "the printed line names it");

    /* a FAT16 volume (ADR-0059 D4, D8) */
    bd_close();
    copy_image("fat16.img", "work.img");
    open_work();
    medium_reset();
    lines_reset();
    check_i(am_storage_load(&g_dev, &g_env, "SYNTH1.ADF", &g_view, g_clock_us),
            AM_STORAGE_ERR_NOT_FAT32, "a FAT16 volume is refused: not-fat32");
    check(line_with("load refused not-fat32") != NULL, "and says so");

    /* the block device failing under FatFs */
    case_setup("base.img", &L);
    g_bd.fail_read_lba = (int)PART_LBA;            /* the boot sector */
    check_i(load_synth1(), AM_STORAGE_ERR_MOUNT, "a card that cannot be read: mount");
    check(line_with("dev=7") != NULL, "the block device's own code is printed");

    (void)entry;
}

static void case_cycles(void)
{
    layout_t L;
    uint32_t mid;

    /*
     * (a) a cyclic chain. The loop-back is placed HALFWAY DOWN the chain, not
     * at its last cluster: the load reads exactly 901,120 bytes and stops, so
     * it never follows the last cluster's link at all (ADR-0059 D5: "The
     * check is bounded by the file's size, because f_read stops there"). A
     * loop-back beyond the file's last cluster is invisible to the load, and
     * harmless for the same reason.
     *
     * The code is `duplicate-sector`, not `duplicate-cluster`: the revisited
     * cluster's SECTORS are recorded by the seam inside the f_read that
     * re-reads them, which happens before the load records the cluster. The
     * cluster check is the backstop behind it (spec §5.1).
     */
    case_setup("base.img", &L);
    mid = L.n_chain / 2u;
    fat_set("work.img", &L.fi, L.chain[mid], L.chain[0]);
    keep_before();
    check_i(load_synth1(), AM_STORAGE_ERR_DUPLICATE_SECTOR,
            "a cyclic chain is refused at load (ADR-0059 D5)");
    check(medium_is_zero(), "the medium is left empty");
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "and the card is untouched");

    /* (b) a cluster repeated at once: a self-loop halfway down the chain */
    case_setup("base.img", &L);
    fat_set("work.img", &L.fi, L.chain[mid], L.chain[mid]);
    check_i(load_synth1(), AM_STORAGE_ERR_DUPLICATE_SECTOR,
            "a duplicated cluster is refused at load");

    /* (c) a bad-cluster mark mid-chain */
    case_setup("base.img", &L);
    fat_set("work.img", &L.fi, L.chain[mid], 0x0FFFFFF7u);
    check_i(load_synth1(), AM_STORAGE_ERR_READ,
            "a bad-cluster mark is refused at load: read (f_read's FR_INT_ERR)");

    /* (d) a short chain: an end-of-chain mark before the size is reached */
    case_setup("base.img", &L);
    fat_set("work.img", &L.fi, L.chain[mid], 0x0FFFFFFFu);
    check_i(load_synth1(), AM_STORAGE_ERR_READ, "a short chain is refused at load: read");
    check(medium_is_zero(), "the medium is left empty after every refused load (I-SD11)");
}

static void case_conv_sd8(void)
{
    layout_t L;

    case_setup("base.img", &L);
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_NOT_LOADED, "a write-back before any load: not-loaded");

    check_i(load_synth1(), AM_STORAGE_OK, "the load CONV-SD8's samples follow");

    /* one quiet status is not enough */
    sample(1, 1u);
    check_i(am_storage_status(&g_view, 1), 0, "CONV-SD8: one quiet status is not enough");
    g_bd.writes = 0u;
    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_NOT_DUE, "and a write-back asked for anyway is refused: not-due");
    check_u(g_bd.writes, 0u, "with no write to the card at all");

    /* a second quiet status with the same changed indicator: due */
    sample(1, 1u);
    check_i(am_storage_status(&g_view, 1), 1, "CONV-SD8: two quiet statuses, indicator changed: due");

    /* but not while the window is closed (ADR-0059 D3: t >= 65 s) */
    check_i(am_storage_status(&g_view, 0), 0, "and never before the t = 65 s window opens");

    /* a guest write in flight at either sample holds it off (guard 4) */
    sample(0, 2u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 2u);
    check_i(am_storage_status(&g_view, 1), 0,
            "guard 4: a write in flight at the earlier sample holds the write-back off");
    sample(1, 2u);
    check_i(am_storage_status(&g_view, 1), 1, "and the next quiet pair releases it");

    /* an indicator that moves between the two samples is not a quiet pair */
    sample(1, 3u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 4u);
    check_i(am_storage_status(&g_view, 1), 0,
            "CONV-SD8: the indicator must be equal at both statuses");
}

/*
 * R0480 - THE WRITE-THROUGH SPAN, and this case exists because its absence let
 * a real defect reach the board.
 *
 * am_storage_writeback_span reused am_storage_writeback's body, which carries
 * guards 3 and 4 (CONV-SD8) with the comment "The caller does not get to skip
 * them by calling this directly". Those guards demand TWO consecutive quiet
 * samples with an UNCHANGED generation - the rule "write when the guest has
 * stopped writing". Write-through's rule is the opposite, "write BECAUSE the
 * guest just wrote", so every committed track printed `writeback refused
 * not-due` on Francesco's board and nothing ever reached the card.
 *
 * SO THIS CASE CALLS THE SPAN WITH NO am_storage_status AT ALL. That is the
 * write-through condition exactly, and under the old code it could not pass.
 */
static void case_writeback_span(void)
{
    layout_t L;
    static uint8_t payload[DD_BYTES];
    static uint8_t before[DD_BYTES];
    char path[1024];
    uint32_t off = 100u * SECTOR;          /* one sector, well inside */

    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "R0480: the span case's load");
    keep_before();
    memcpy(before, g_medium, DD_BYTES);

    /* the guest writes ONE sector - a track's worth would be eleven */
    memset(g_medium + off, 0xA5u, SECTOR);

    /* NO am_storage_status call: the write-through path never makes one, and
     * that is precisely what the old guards refused. */
    check_i(am_storage_writeback_span(&g_dev, &g_env, &g_view, off, SECTOR,
                                      g_clock_us),
            AM_STORAGE_OK,
            "*** the span write-back completes WITHOUT a due-sample - the "
            "condition that printed 'refused not-due' on the board");

    mcopy_extract("work.img", "/aminds/disks/SYNTH1.ADF", "out.bin");
    check_u((uint64_t)file_size("out.bin"), (uint64_t)DD_BYTES,
            "the file on the card is still 901,120 bytes");
    path_of(path, sizeof path, "out.bin");
    read_file(path, payload, DD_BYTES);

    check(memcmp(payload + off, g_medium + off, SECTOR) == 0,
          "*** the changed sector reached the card (mcopy, independent of FatFs)");
    check(memcmp(payload, before, off) == 0,
          "*** and EVERYTHING BEFORE it is untouched - a span must not write "
          "the whole image");
    check(memcmp(payload + off + SECTOR, before + off + SECTOR,
                 DD_BYTES - off - SECTOR) == 0,
          "*** and everything after it too");

    /* the refusals the span owes, which a whole-image call cannot express */
    check_i(am_storage_writeback_span(&g_dev, &g_env, &g_view, 0u, 0u,
                                      g_clock_us),
            AM_STORAGE_ERR_ARGUMENT, "an EMPTY span is refused, not ignored");
    check_i(am_storage_writeback_span(&g_dev, &g_env, &g_view,
                                      DD_BYTES - SECTOR, 2u * SECTOR,
                                      g_clock_us),
            AM_STORAGE_ERR_ARGUMENT, "a span running past the image is refused");
    check_i(am_storage_writeback_span(&g_dev, &g_env, &g_view, DD_BYTES,
                                      SECTOR, g_clock_us),
            AM_STORAGE_ERR_ARGUMENT, "and so is one starting past its end");
}

/*
 * R0482 - THE DIRECT SECTOR WRITE. One track of the guest's, written straight
 * to the LBAs the load recorded, on a contiguous image and on a FRAGMENTED
 * one - where LBA contiguity breaks and the same call must split into several
 * device writes without misplacing a byte.
 *
 * THE BLOCK OPERATIONS ARE COUNTED, because they are the release's whole
 * point: R0480's path cost 25 reads and 2 writes per commit on the board's
 * card; this must cost ZERO reads.
 */
static void case_write_sectors(const char *image, int fragmented)
{
    layout_t L;
    static uint8_t payload[DD_BYTES];
    static uint8_t before[DD_BYTES];
    char path[1024];
    uint32_t first = 110u, count = 11u;            /* one track: 11 sectors */
    uint32_t off = first * SECTOR, len = count * SECTOR;
    unsigned r0, w0;

    case_setup(image, &L);
    check_i(load_synth1(), AM_STORAGE_OK,
            fragmented ? "R0482: the load, over a FRAGMENTED chain"
                       : "R0482: the load, over a contiguous chain");
    keep_before();
    memcpy(before, g_medium, DD_BYTES);
    memset(g_medium + off, 0x3Cu, len);

    r0 = (unsigned)g_bd.reads; w0 = (unsigned)g_bd.writes;
    check_i(am_storage_write_sectors(&g_dev, &g_view, first, count),
            AM_STORAGE_OK, "*** a track's eleven sectors are written by LBA");
    check_u((uint64_t)((unsigned)g_bd.reads - r0), 0u,
            "*** with ZERO block reads - no mount, no directory walk, no FAT "
            "walk; R0480's path cost 25 of them per commit");
    if (fragmented) {
        /* One track may sit wholly inside one fragment, so this count proves
         * nothing about splitting - the WHOLE-IMAGE pass below is what does.
         * (The first version asserted `>= 1` here: a criterion that cannot
         * fail, caught when two mutations of the run logic both passed.) */
    } else {
        check_u((uint64_t)((unsigned)g_bd.writes - w0), 1u,
                "*** and ONE device write for the whole contiguous track");
    }

    mcopy_extract("work.img", "/aminds/disks/SYNTH1.ADF", "out.bin");
    path_of(path, sizeof path, "out.bin");
    read_file(path, payload, DD_BYTES);
    check(memcmp(payload + off, g_medium + off, len) == 0,
          "*** the track reached the FILE (mcopy, independent of this unit) - "
          "the recorded LBAs really are the file's sectors, in file order");
    check(memcmp(payload, before, off) == 0
              && memcmp(payload + off + len, before + off + len,
                        DD_BYTES - off - len) == 0,
          "*** and every other byte of the file is untouched");

    if (fragmented) {
        /*
         * THE WHOLE IMAGE, ACROSS EVERY FRAGMENT BOUNDARY. This is the pass
         * that makes the run logic falsifiable: writing each run at the first
         * run's LBA, or from the first run's bytes, both corrupt the file here
         * and both were shown to pass the single-track check above.
         */
        uint32_t i;

        for (i = 0u; i < DD_BYTES; i++) {
            g_medium[i] = (uint8_t)(g_medium[i] ^ (uint8_t)(0x5Au + (i >> 9)));
        }
        w0 = (unsigned)g_bd.writes; r0 = (unsigned)g_bd.reads;
        check_i(am_storage_write_sectors(&g_dev, &g_view, 0u, 1760u),
                AM_STORAGE_OK, "*** the whole image, by LBA, across every fragment");
        check((unsigned)g_bd.writes - w0 > 1u,
              "*** and the call SPLIT: more than one device write, because the "
              "chain is fragmented and an LBA run ends where a fragment does");
        check_u((uint64_t)((unsigned)g_bd.reads - r0), 0u, "still with zero reads");
        mcopy_extract("work.img", "/aminds/disks/SYNTH1.ADF", "out.bin");
        path_of(path, sizeof path, "out.bin");
        read_file(path, payload, DD_BYTES);
        check(memcmp(payload, g_medium, DD_BYTES) == 0,
              "*** and EVERY byte of the file is the medium's - each run landed "
              "at its own LBA, from its own bytes (mcopy, independent)");
    }

    check_i(am_storage_write_sectors(&g_dev, &g_view, 0u, 0u),
            AM_STORAGE_ERR_ARGUMENT, "an empty range is refused");
    check_i(am_storage_write_sectors(&g_dev, &g_view, 1759u, 2u),
            AM_STORAGE_ERR_ARGUMENT,
            "a range past the recorded list is refused - the list is the whitelist");
    check_i(am_storage_write_sectors(&g_dev, &g_view, 1760u, 1u),
            AM_STORAGE_ERR_ARGUMENT, "and so is one starting past its end");
}

static void case_writeback(const char *image, const char *what)
{
    layout_t L;
    static uint8_t payload[DD_BYTES];
    static uint32_t changed[4096];
    char path[1024], sha_extracted[65], want[200];
    const char *line;
    uint32_t n_changed, i, j, in_white = 0u;

    case_setup(image, &L);
    check_i(load_synth1(), AM_STORAGE_OK, what);
    keep_before();

    /* the guest changes two sectors of the medium */
    memset(g_medium + 0u, 0x5Au, SECTOR);
    memset(g_medium + (DD_BYTES - SECTOR), 0xC3u, SECTOR);

    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    check_i(am_storage_status(&g_view, 1), 1, "the write-back becomes due");

    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_OK, "the write-back completes");

    line = line_with("storage: written");
    check(line != NULL, "and prints ADR-0059 D8's boot-2 line");
    if (line != NULL) {
        check(strstr(line, "bytes=901120 fsync=0") != NULL,
              "with the byte count and f_sync's result");
        check(strstr(line, "generation=1") != NULL, "and the medium's change counter");
    }

    /* the file, read back with mtools, is the medium */
    mcopy_extract("work.img", "/aminds/disks/SYNTH1.ADF", "out.bin");
    check_u((uint64_t)file_size("out.bin"), (uint64_t)DD_BYTES,
            "the file on the card is still 901,120 bytes");
    path_of(path, sizeof path, "out.bin");
    read_file(path, payload, DD_BYTES);
    check(memcmp(payload, g_medium, DD_BYTES) == 0,
          "and every byte of it is the medium's (mcopy, independent of FatFs)");
    sha256_of_file("out.bin", sha_extracted);
    if (line != NULL) {
        snprintf(want, sizeof want, "sha256=%s", sha_extracted);
        check(strstr(line, want) != NULL,
              "the printed SHA-256 is sha256sum's of the file now on the card");
    }

    /* nothing outside the whitelist moved (ADR-0059 D8) */
    n_changed = changed_sectors("before.img", "work.img", changed, 4096u);
    for (i = 0u; i < n_changed && i < 4096u; i++) {
        int ok = (changed[i] == L.adf.sect);            /* the directory sector */

        for (j = 0u; !ok && j < L.n_chain; j++) {
            uint32_t s;

            for (s = 0u; s < L.fi.spc; s++) {
                if (changed[i] == clus_sect(&L.fi, L.chain[j]) + s) {
                    ok = 1;
                    break;
                }
            }
        }
        if (ok) {
            in_white++;
        } else {
            printf("        sector %u changed and is outside the whitelist\n", changed[i]);
        }
    }
    check_u(in_white, n_changed,
            "every sector that changed across the whole image is a data sector of the file or its directory sector");
    check(n_changed >= 3u, "the two changed data sectors and the directory sector did change");
    check(fsck_clean("work.img"), "fsck.fat -n finds the card clean afterwards");

    /* guard 3: nothing changed since, so no further stop is taken */
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    check_i(am_storage_status(&g_view, 1), 0,
            "guard 3: with the indicator back at the mark, no write-back is due");
}

/*
 * Spec §8.1 item 11 (I-SD10): THE MEDIUM ADAPTER, over the ratified
 * am_disk_medium_t. ADR-0061 is ratified, so the question §1.2 left open -
 * can the view simply BE the medium? - is answered in the specification (no:
 * writes-quiet is the machine's entry, D5.4). What is checked here is the
 * part that can be checked by running it: a view built the way the stage
 * builds it, over the real type, loads and writes back EXACTLY as the
 * array-backed view does.
 */
static void case_medium_adapter(void)
{
    layout_t L;
    static uint8_t array_loaded[DD_BYTES];
    static uint8_t payload[DD_BYTES];
    char path[1024];
    const char *array_line;
    char array_sha[200];

    /* (a) the array-backed load, kept for comparison */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "the array-backed load, for comparison");
    memcpy(array_loaded, g_medium, DD_BYTES);
    array_line = line_with("storage: loaded ");
    check(array_line != NULL, "premise: the array-backed load printed its line");
    {
        /*
         * R0477: TRUNCATION HERE IS NOT BENIGN, which is why it is fatal
         * rather than silenced. `array_sha` is compared at :1239 with
         * `strcmp` against the OTHER load's full line, so a truncated copy
         * would make that comparison fail for ever - a false negative that
         * looks like a storage defect and is not one.
         */
        const char *src = (array_line != NULL) ? array_line : "";
        int len = snprintf(array_sha, sizeof array_sha, "%s", src);

        if (len < 0 || (size_t)len >= sizeof array_sha) {
            fprintf(stderr, "the captured line is %u bytes and does not fit "
                            "%u - a truncated copy would fail the strcmp "
                            "below for ever\n",
                    (unsigned)strlen(src), (unsigned)sizeof array_sha);
            exit(2);
        }
    }

    /* (b) the same load through a view over a REAL am_disk_medium_t */
    case_setup("base.img", &L);
    real_medium_reset();
    check_u((uint64_t)sizeof g_real_medium.bytes, (uint64_t)DD_BYTES,
            "ADR-0061 D1's medium carries exactly the 901,120 bytes the unit loads");
    lines_reset();
    check_i(am_storage_load(&g_dev, &g_env, "SYNTH1.ADF", &g_real_view, g_clock_us),
            AM_STORAGE_OK, "the load through the stage's adapter over am_disk_medium_t");
    check(memcmp(g_real_medium.bytes, array_loaded, DD_BYTES) == 0,
          "every byte landed in the medium's own bytes, identical to the array-backed load");
    check_u((uint64_t)g_real_medium.generation, 0u,
            "the load did not touch `generation` - it is the machine's to advance (ADR-0061 D1)");
    {
        const char *line = line_with("storage: loaded ");

        check(line != NULL, "and the same line was printed");
        if (line != NULL && array_line != NULL) {
            check(strcmp(line, array_sha) == 0,
                  "with the SAME SHA-256 and counts: the adapter changes nothing the capture shows");
        }
    }

    /* (c) a refused load zeroes the medium's bytes and still leaves the
     *     counter alone (I-SD11 over the real type) */
    case_setup("base.img", &L);
    real_medium_reset();
    g_real_medium.generation = 7u;
    check_i(am_storage_load(&g_dev, &g_env, "MISSING.ADF", &g_real_view, g_clock_us),
            AM_STORAGE_ERR_OPEN, "a missing file is refused through the adapter too");
    {
        size_t i;
        int zero = 1;

        for (i = 0u; i < DD_BYTES; i++) {
            if (g_real_medium.bytes[i] != 0u) {
                zero = 0;
                break;
            }
        }
        check(zero, "the medium's bytes are left zeroed (I-SD11)");
    }
    check_u((uint64_t)g_real_medium.generation, 7u,
            "and `generation` is untouched by the refusal");

    /* (d) a completed write-back through the adapter reaches the card */
    case_setup("base.img", &L);
    real_medium_reset();
    check_i(am_storage_load(&g_dev, &g_env, "SYNTH1.ADF", &g_real_view, g_clock_us),
            AM_STORAGE_OK, "reload through the adapter");
    memset(g_real_medium.bytes, 0xA5u, SECTOR);       /* the guest's change */
    real_sample(1, 1u);
    (void)am_storage_status(&g_real_view, 1);
    real_sample(1, 1u);
    check_i(am_storage_status(&g_real_view, 1), 1,
            "CONV-SD8 releases the write-back through the adapter");
    check_i(am_storage_writeback(&g_dev, &g_env, &g_real_view, g_clock_us),
            AM_STORAGE_OK, "and the write-back completes");
    mcopy_extract("work.img", "/aminds/disks/SYNTH1.ADF", "out.bin");
    path_of(path, sizeof path, "out.bin");
    read_file(path, payload, DD_BYTES);
    check(memcmp(payload, g_real_medium.bytes, DD_BYTES) == 0,
          "the file on the card is the MEDIUM's bytes (mcopy, independent of FatFs)");
    check(fsck_clean("work.img"), "fsck.fat -n finds the card clean afterwards");
}

/*
 * Spec §8.1 item 12 (I-SD17): THE STATUS WINDOW AS THE STAGE DRIVES IT.
 * main.c calls am_storage_status at EVERY 5 s status and supplies
 * window_open = (seconds >= 65); the t = 60 s status - the one that prints
 * ADR-0056 D8's block - is excluded structurally, because 65 > 60. This runs
 * that exact sequence with the flag computed the same way, so the rule is
 * checked rather than trusted to a constant nobody exercises.
 */
static void case_status_window(void)
{
    layout_t L;
    unsigned seconds;
    int due_at_60 = 0;
    int due_at_65 = 0;

    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "a load, so a write-back is possible at all");

    /* The guest changes the medium before t = 60 s and then goes quiet: the
     * change must WAIT for the window, not be written inside the D8 status
     * (ADR-0059 D3: "A guest write made before t = 60 s stays in the medium
     * until the first eligible status"). */
    memset(g_medium, 0x11u, SECTOR);
    for (seconds = 55u; seconds <= 70u; seconds += 5u) {
        int window_open = (seconds >= 65u);     /* ks_on_status's own expression */
        int due;

        sample(1, 1u);                          /* quiet, and changed */
        due = am_storage_status(&g_view, window_open);
        if (seconds == 55u || seconds == 60u) {
            check_i(due, 0, "no write-back is due before the t = 65 s window opens");
        }
        if (seconds == 60u) {
            due_at_60 = due;
        }
        if (seconds == 65u) {
            due_at_65 = due;
        }
    }
    check_i(due_at_60, 0,
            "the t = 60 s status - ADR-0056 D8's run end - can never carry a stop");
    check_i(due_at_65, 1,
            "and the first status at t >= 65 s, with two quiet samples and a changed indicator, is due");
}

static void case_guard1(void)
{
    layout_t L;
    uint32_t mid, spare, next;
    uint8_t entry[32];
    uint8_t deleted = 0xE5u;
    dirent_t moved;
    char path[1024];

    /* (a) the FAT changed under us */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 1: the load it will compare against");
    mid = L.n_chain / 2u;
    spare = find_free_cluster("work.img", &L.fi, L.chain[L.n_chain - 1u] + 2u);
    next = fat_get("work.img", &L.fi, L.chain[mid]);
    fat_set("work.img", &L.fi, L.chain[mid - 1u], spare);
    fat_set("work.img", &L.fi, spare, next);
    fat_set("work.img", &L.fi, L.chain[mid], 0u);
    keep_before();
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    check_i(am_storage_status(&g_view, 1), 1, "a write-back is due before guard 1 runs");
    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_GUARD1_SEQUENCE, "a FAT changed since the load: guard1-sequence");
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "and the card is byte for byte unchanged");
    check(line_with("writeback refused guard1-sequence") != NULL, "the refusal is printed");

    /* the mark moved with the attempt (I-SD11): no retry at the next status */
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    check_i(am_storage_status(&g_view, 1), 0,
            "I-SD11: a refused write-back is not retried at the next status");

    /* (b) the directory entry relocated into the directory's second cluster */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 1: the load before the entry moves");
    {
        uint32_t dchain[64];
        uint32_t dn = fat_chain("work.img", &L.fi, L.disks_clus, dchain, 64u);
        uint32_t target;

        check(dn >= 2u, "the disks directory spans two clusters, as this case needs");
        target = clus_sect(&L.fi, dchain[dn - 1u]);
        img_read("work.img", (uint64_t)L.adf.sect * SECTOR + L.adf.off, entry, 32u);
        /* a free slot in the last sector of the last cluster */
        {
            uint8_t sect[SECTOR];
            uint32_t o, slot = 0u;

            img_read("work.img", (uint64_t)target * SECTOR, sect, SECTOR);
            for (o = 0u; o < SECTOR; o += 32u) {
                if (sect[o] == 0x00u) {
                    slot = o;
                    break;
                }
            }
            check(slot != 0u, "the second directory cluster has a free slot to move it into");
            img_write("work.img", (uint64_t)target * SECTOR + slot, entry, 32u);
            img_write("work.img", (uint64_t)L.adf.sect * SECTOR + L.adf.off, &deleted, 1u);
        }
        if (!fat_find("work.img", &L.fi, L.disks_clus, "SYNTH1  ADF", &moved)) {
            fatal("the relocated entry cannot be found again");
        }
        check(moved.sect != L.adf.sect, "the entry now lives in another sector");
    }
    keep_before();
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_GUARD1_DIR_SECT,
            "a relocated directory entry: guard1-dir-sect");
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "and the card is byte for byte unchanged");

    /* (c) the file's size changed since the load */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 1: the load before the size changes");
    {
        uint8_t v[4] = { 0x00u, 0x00u, 0x0Du, 0x00u };   /* 851,968 */

        img_write("work.img", (uint64_t)L.adf.sect * SECTOR + L.adf.off + 28u, v, 4u);
    }
    keep_before();
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_GUARD1_SIZE, "a size changed since the load: guard1-size");
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "and the card is byte for byte unchanged");

    /* (d) a swapped card: the same path, a different volume */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 1: the load before the card is swapped");
    bd_close();
    copy_image("frag.img", "work.img");
    open_work();
    keep_before();
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    lines_reset();
    {
        int rc = am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us);

        check(rc == AM_STORAGE_ERR_GUARD1_DIR_SECT || rc == AM_STORAGE_ERR_GUARD1_SEQUENCE,
              "a swapped card is refused by guard 1");
        if (rc != AM_STORAGE_ERR_GUARD1_DIR_SECT && rc != AM_STORAGE_ERR_GUARD1_SEQUENCE) {
            printf("        got %s\n", am_storage_error_name(rc));
        }
    }
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "and the swapped card is byte for byte unchanged");
    (void)path;
}

static void case_guard2(void)
{
    layout_t L;
    uint32_t dir_cluster_sector;

    /* (a) a chain cross-linked into the image's OWN directory cluster */
    case_setup("base.img", &L);
    {
        uint32_t last = L.chain[L.n_chain - 1u];
        uint32_t prev = L.chain[L.n_chain - 2u];
        uint32_t dir_clus;

        /* the cluster that holds the directory entry's sector */
        dir_clus = 2u + (L.adf.sect - L.fi.database) / L.fi.spc;
        dir_cluster_sector = clus_sect(&L.fi, dir_clus);
        check_u(dir_cluster_sector, L.adf.sect - ((L.adf.sect - L.fi.database) % L.fi.spc),
                "the test's own directory-cluster arithmetic");

        /* replace the chain's last cluster with the directory's own */
        fat_set("work.img", &L.fi, prev, dir_clus);
        fat_set("work.img", &L.fi, dir_clus, 0x0FFFFFFFu);
        fat_set("work.img", &L.fi, last, 0u);
    }
    check_i(load_synth1(), AM_STORAGE_OK,
            "a chain holding the directory's cluster still loads (its sectors are image bytes)");
    keep_before();
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_GUARD2_DIR_CLUSTER,
            "but the write-back is refused before any byte: guard2-dir-cluster");
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "and the card is byte for byte unchanged");

    /* (b) the seam refusing an LBA outside the armed whitelist */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 2: the load that fills the whitelist");
    keep_before();
    g_medium[0] ^= 0xFFu;
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    g_bd.probe_on_first_write = 1;
    g_bd.probe_lba = PART_LBA;                   /* the volume's boot sector */
    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_GUARD2_LBA, "an LBA outside the whitelist: guard2-lba");
    check(g_bd.probe_done, "the probe really ran inside the armed write-back");
    check_i(g_bd.probe_result, (int)RES_ERROR,
            "and the seam refused it instead of writing the boot sector");
    check_u((uint64_t)(images_differ_at("work.img", "before.img") + 1), 0u,
            "with the image unchanged (ADR-0059 D8)");
}

static void case_guard5(void)
{
    layout_t L;
    const char *line;

    /* (a) the card failing on a data sector */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 5: the load before a failing card");
    g_medium[0] ^= 0xFFu;
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    g_bd.fail_write_lba = (int)clus_sect(&L.fi, L.chain[3]);
    lines_reset();
    /*
     * R0466 (spec §4.4), THE ONE DOCUMENTED SHIFT, and it is asserted here
     * rather than left to be discovered: base.img's file is CONTIGUOUS, so
     * the seam coalesces all 1,760 sectors into ONE pending run, and that
     * run cannot reach the card until something flushes it. Nothing does
     * until f_sync writes the directory entry - so a card that fails on a
     * data sector now surfaces in the `sync` phase, not `write`, and guard 5
     * still names THE PHASE THAT FAILED. The block is still named exactly,
     * under lba=. R0466's own suite asserts the `write` half on a FRAGMENTED
     * image, where a flush does happen inside f_write.
     */
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_SYNC, "a card that fails on a data sector of a coalesced run: sync");
    line = line_with("writeback refused sync");
    check(line != NULL, "guard 5 prints the error line instead of the completion line");
    if (line != NULL) {
        check(strstr(line, "dev=5") != NULL, "carrying the block device's own code");
    }
    check(line_with("storage: written") == NULL, "and no completion line is printed");

    /* (b) the card failing on the directory sector, inside f_sync */
    case_setup("base.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 5: the load before a failing f_sync");
    g_medium[0] ^= 0xFFu;
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    g_bd.fail_write_lba = (int)L.adf.sect;              /* the directory sector */
    lines_reset();
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_SYNC, "a directory-entry write that fails: sync");
    check(line_with("storage: written") == NULL, "and again no completion line");
}

/*
 * R0463 Gate 4 - spec §8.1 item 7 ("each guard of §5.2") and ADR-0059 D8's
 * write path: "guard 5 printing the error line on A SHORT WRITE".
 *
 * THE GAP GATE 4 FOUND. case_guard5 above drives the CARD into failing, which
 * is `write` and `sync`. A short write is neither: it is f_write returning
 * FR_OK having written fewer bytes than it was handed, and nothing in the
 * suite reached that branch - AM_STORAGE_ERR_SHORT_WRITE was code with no
 * case behind it, in a release whose acceptance names it.
 *
 * HOW IT IS REACHED, on the library's own text rather than by a test seam.
 * FatFs stops short in exactly one place: "Could not allocate a new cluster
 * (disk full)" (ff.c:4146, `if (clst == 0) break;`), reached when it must
 * extend the chain and create_chain refuses. Two conditions, both of a real
 * card:
 *   1. NO FREE CLUSTER. With FF_FS_NOFSINFO 0 the mount reads FSInfo's free
 *      count (ff.c:3659) and create_chain returns 0 immediately when it is
 *      zero (ff.c:1563). The count is zeroed here by raw edit.
 *   2. THE CHAIN ENDS BEFORE THE SIZE. It cannot be edited before the
 *      write-back: guard 1 walks the chain first and refuses a break it can
 *      see (`guard1-walk`) - that is guard 1 working, and it is why the edit
 *      is made MID-WRITE, from inside the block device, at a cluster far
 *      enough down the chain that its FAT sector is not the one FatFs holds
 *      in its single window at that moment.
 * Both edits are raw bytes, never through FatFs (ADR-0059 D8).
 *
 * What the case then asserts is D5 item 5 and D8: the named refusal, its
 * printed line, NO completion line, and - the write having been abandoned
 * part-way, which is ADR-0059's own registered crash window - every sector it
 * did touch still inside the whitelist.
 */
static void fsinfo_free_zero(const char *img)
{
    uint8_t bs[SECTOR];
    uint8_t zero[4] = { 0u, 0u, 0u, 0u };
    uint32_t fsi;

    img_read(img, (uint64_t)PART_LBA * SECTOR, bs, sizeof bs);
    fsi = rd16(bs + 48);                       /* BPB_FSInfo32 */
    check_u(fsi, 1u,
            "premise: FSInfo is the sector after the VBR - FatFs trusts it nowhere else (ff.c:3651)");
    /* FSI_Free_Count, ff.c:197 */
    img_write(img, ((uint64_t)PART_LBA + fsi) * SECTOR + 488u, zero, 4u);
}

static void case_guard5_short_write(void)
{
    layout_t L;
    static uint32_t changed[4096];
    const char *line;
    uint32_t k, n_changed, i, j, our_edit, in_white = 0u;

    /*
     * R0466: this case runs on frag.img, not base.img, and the reason is the
     * deferral. The mechanism below edits the FAT from inside the block
     * device AT THE FIRST WRITE, so that f_write meets a chain that ends
     * early. With the seam coalescing, a CONTIGUOUS file's first device
     * write happens at f_sync - after f_write has already walked the whole
     * chain - so the edit would land too late and f_write would simply
     * succeed. On a fragmented file the first flush happens INSIDE f_write,
     * when the second fragment arrives, which is early enough. The branch
     * being tested (ff.c:4146's "could not allocate a new cluster") and the
     * two preconditions are unchanged.
     */
    case_setup("frag.img", &L);
    check_i(load_synth1(), AM_STORAGE_OK, "guard 5: the load before a short write");
    fsinfo_free_zero("work.img");
    keep_before();

    g_medium[0] ^= 0xFFu;
    sample(1, 1u);
    (void)am_storage_status(&g_view, 1);
    sample(1, 1u);
    check_i(am_storage_status(&g_view, 1), 1, "the write-back becomes due");

    /*
     * R0466: the chain is cut NEAR ITS END, not at the half-way point. The
     * edit has to land on a FAT sector FatFs is not already holding in its
     * single-sector window - that was true of the half-way cluster when the
     * first device write happened at the very start of f_write, and stopped
     * being true once the seam coalesced, because the first flush now comes
     * after a whole fragment has been written. A cluster near the end of the
     * chain is far from the window at that moment, and the branch under test
     * (ff.c:4146, "could not allocate a new cluster") is the same one.
     */
    k = L.n_chain - 8u;                     /* the chain will end here */
    our_edit = L.fi.fatbase + (uint32_t)((uint64_t)L.chain[k - 1u] * 4u / SECTOR);
    g_bd.trunc_on_first_write = 1;
    g_bd.trunc_off = (uint64_t)L.fi.fatbase * SECTOR + (uint64_t)L.chain[k - 1u] * 4u;
    g_bd.trunc_value = 0x0FFFFFFFu;         /* an end-of-chain mark */
    lines_reset();

    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, g_clock_us),
            AM_STORAGE_ERR_SHORT_WRITE,
            "a write that stops short of 901,120 bytes: short-write");
    check(g_bd.trunc_done, "premise: the mid-write FAT edit really happened");
    line = line_with("writeback refused short-write");
    check(line != NULL, "guard 5 prints the error line (ADR-0059 D5 item 5)");
    check(line_with("storage: written") == NULL, "and no completion line is printed");

    n_changed = changed_sectors("before.img", "work.img", changed, 4096u);
    for (i = 0u; i < n_changed && i < 4096u; i++) {
        int ok = (changed[i] == our_edit);       /* this test's own FAT edit */

        for (j = 0u; !ok && j < L.n_chain; j++) {
            uint32_t s;

            for (s = 0u; s < L.fi.spc; s++) {
                if (changed[i] == clus_sect(&L.fi, L.chain[j]) + s) {
                    ok = 1;
                    break;
                }
            }
        }
        if (ok) {
            in_white++;
        } else {
            printf("        sector %u changed and is outside the whitelist\n", changed[i]);
        }
    }
    check_u(in_white, n_changed,
            "the abandoned write touched only data sectors of the file (plus the test's own FAT edit)");
    check(n_changed >= 2u, "premise: it had written something before it stopped");
}

static void case_seam_unbound(void)
{
    static uint8_t buf[SECTOR];

    bd_close();
    /* No entry point is running, so the seam holds no block device: a write
     * that arrives anyway is refused, not silently accepted. */
    check_i((int)disk_write(0, buf, (LBA_t)PART_LBA, 1u), (int)RES_PARERR,
            "the seam refuses a write with no block device bound");
    check_i((int)disk_status(0), (int)STA_NOINIT, "and reports the drive not ready");
}

/* ====================================================================== */

int main(void)
{
    char cmd[2600];

    snprintf(g_dir, sizeof g_dir, "%s", AM_STORAGE_TEST_DIR);
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_dir);
    run_shell(cmd, "cannot make the image directory in the build tree");

    printf("=== R0463 storage path: the load, the refusals and guards 1-5 ===\n");

    /* The payloads are written here, synthetic, every sector distinct. */
    write_payload("adf1.bin", DD_BYTES, 1u);
    write_payload("adf2.bin", DD_BYTES, 2u);
    write_payload("kernel8.bin", KERNEL8_BYTES, 3u);

    /* The images come from the pinned, independent tools. A missing tool is a
     * failure, never a skip (spec §8.2). */
    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_STORAGE_TEST_GENERATOR, g_dir);
    run_shell(cmd, "make_storage_images.sh could not build the card images");

    case_listing();
    case_load_and_hash();
    case_fragmented_load();
    case_refusals();
    case_cycles();
    case_conv_sd8();
    case_writeback("base.img", "the write-back's load, over a contiguous chain");
    case_writeback("frag.img", "the write-back's load, over a FRAGMENTED chain");
    case_writeback_span();
    case_write_sectors("base.img", 0);
    case_write_sectors("frag.img", 1);
    case_guard1();
    case_guard2();
    case_guard5();
    case_guard5_short_write();
    case_seam_unbound();
    case_medium_adapter();
    case_status_window();

    bd_close();

    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) {
        printf("  [PASS] R0463 am_storage_rpi4: all %d checks\n", g_checks);
        return 0;
    }
    printf("  [FAIL] R0463 am_storage_rpi4: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
