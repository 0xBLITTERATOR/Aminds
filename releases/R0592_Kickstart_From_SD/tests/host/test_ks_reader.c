/*
 * test_ks_reader.c - R0592 AT-2 (ADR-0097 D3, RATIFIED by Francesco 2026-12-15; spec KS-1, KS-2, KS-13 AT-2): THE KICKSTART ROM'S READER,
 * am_storage_read_rom, driven through src/hal/rpi4/am_storage_rpi4.c ITSELF against real FAT images built by script (make_ks_images.sh: pinned dosfstools and
 * mtools, never FatFs's own mkfs), R0463's harness included for the checks, the paths and the payloads. The ROM is read IN PLACE from its path
 * (AMINDS_R0521_ROM, root CMakeLists.txt) and written only into the scratch directory; the scratch directory's files are deleted at exit. A missing ROM is a
 * FAIL, never a skip. Compiled twice: the default view and with AM_EXT_DRIVES (which adds the configuration's items 13).
 *
 * The block device here is this file's own: it counts every read call, records its (lba, count), counts the reads that touch the file's data clusters, and can fail
 * a read at a given LBA. A linker wrap of f_read (-Wl,--wrap=f_read) counts the f_read calls: the ROM's read is ONE call of 262,144 bytes.
 */
#include "../../../R0463_SD_Storage_Path/tests/host/storage_host_harness.h"
#include "am_kickstart_rom.h"
#include <unistd.h>

#ifndef AMINDS_R0521_ROM
#define AMINDS_R0521_ROM "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom"
#endif
#define ROMSZ 262144u
#define AM_SD_MAX_BLOCK_COUNT_T 65535u   /* am_sd_rpi4.h:310 (that header is the board's driver and is not included on the host) */

FRESULT __real_f_read(FIL *fp, void *buff, UINT btr, UINT *br);
static unsigned g_fread_calls, g_fread_last_bytes;
FRESULT __wrap_f_read(FIL *fp, void *buff, UINT btr, UINT *br)
{
    g_fread_calls++;
    g_fread_last_bytes = btr;
    return __real_f_read(fp, buff, btr, br);
}

typedef struct {
    FILE    *f;
    uint32_t calls, sectors;
    uint32_t lba[70000], cnt[70000];
    int      fail_lba;
    uint32_t failed;
    uint32_t dlo, dhi;      /* the file's data clusters' LBA range, [dlo, dhi]; dhi < dlo = none */
    uint32_t data_calls, data_sectors, data_max_call;
} kdev_t;
static kdev_t g_k;

static int k_read(void *dev, uint32_t lba, uint8_t *buf, uint32_t count)
{
    kdev_t *k = (kdev_t *)dev;

    if (k->calls < 70000u) { k->lba[k->calls] = lba; k->cnt[k->calls] = count; }
    k->calls++;
    k->sectors += count;
    if (k->dhi >= k->dlo && lba <= k->dhi && lba + count - 1u >= k->dlo) {
        k->data_calls++; k->data_sectors += count;
        if (count > k->data_max_call) k->data_max_call = count;
    }
    if (k->fail_lba >= 0 && (uint32_t)k->fail_lba >= lba && (uint32_t)k->fail_lba < lba + count) {
        k->failed = (uint32_t)k->fail_lba;
        return 7;
    }
    if (fseeko(k->f, (off_t)lba * (off_t)SECTOR, SEEK_SET) != 0) return 8;
    if (fread(buf, 1u, (size_t)count * SECTOR, k->f) != (size_t)count * SECTOR) return 9;
    return 0;
}
static int k_write(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count) { (void)dev; (void)lba; (void)buf; (void)count; g_k.sectors += 0; return 5; }
static uint32_t k_failed(void *dev) { return ((kdev_t *)dev)->failed; }
static am_storage_blockdev_t g_kdev = { k_read, k_write, k_failed, &g_k };

static int g_writes_seen;
static int k_write_counting(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count) { (void)dev; (void)lba; (void)buf; (void)count; g_writes_seen++; return 5; }

static void kopen(const char *img, int fail_lba)
{
    char p[1100];

    if (g_k.f != NULL) fclose(g_k.f);
    memset(&g_k, 0, sizeof g_k);
    g_k.fail_lba = fail_lba;
    g_k.dhi = 0u; g_k.dlo = 1u;
    path_of(p, sizeof p, img);
    g_k.f = fopen(p, "rb");
    if (g_k.f == NULL) fatal("cannot open an image");
    g_kdev.write = k_write_counting;
    g_writes_seen = 0;
    lines_reset();
    g_fread_calls = 0; g_fread_last_bytes = 0;
}

/* the file's first and last data cluster from <img>.chain; 0 when none */
static int chain_of(const char *img, uint32_t *first, uint32_t *last)
{
    char p[1100], name[200];
    FILE *f;
    int n;

    snprintf(name, sizeof name, "%s.chain", img);
    path_of(p, sizeof p, name);
    f = fopen(p, "r");
    if (f == NULL) fatal("a chain file is missing");
    n = fscanf(f, "%u %u", first, last);
    fclose(f);
    return n == 2;
}

static uint32_t g_spc, g_database;
static void geometry(const char *img)
{
    fatinfo_t fi;
    fat_parse(img, &fi);
    g_spc = fi.spc; g_database = fi.database;
}
static uint32_t cl_lba(uint32_t c) { return g_database + (c - 2u) * g_spc; }

static void aim(const char *img)   /* set the data range of the image's file */
{
    uint32_t a, b;
    if (chain_of(img, &a, &b)) { geometry(img); g_k.dlo = cl_lba(a); g_k.dhi = cl_lba(b) + g_spc - 1u; }
}

static uint8_t g_rom[ROMSZ], g_romc[ROMSZ];
static uint8_t g_buf[ROMSZ + 64u];

static void canary(void) { memset(g_buf, 0xA5, sizeof g_buf); }
static int canary_intact(void) { size_t i; for (i = 0; i < sizeof g_buf; i++) if (g_buf[i] != 0xA5) return 0; return 1; }
static int canary_tail_intact(void) { size_t i; for (i = ROMSZ; i < sizeof g_buf; i++) if (g_buf[i] != 0xA5) return 0; return 1; }

static int read_rom(const char *img, uint32_t cap, uint32_t want, uint32_t *len)
{
    int rc;
    kopen(img, -1);
    aim(img);
    *len = 77u;
    rc = am_storage_read_rom(&g_kdev, &g_env, g_buf, cap, want, len);
    return rc;
}

static void sha_of(const uint8_t *b, uint32_t n, uint8_t d[32]) { am_sha256_t c; am_sha256_init(&c); am_sha256_update(&c, b, n); am_sha256_final(&c, d); }

static void cleanup(void)   /* the scratch files by name (the ROM copy included), then the directory */
{
    static const char *const img[] = { "k_ok", "k_ok64", "k_changed", "k_s0", "k_s262143", "k_s262145", "k_s524288", "k_fat16", "k_lower", "k_nofile",
                                       "k_nodir", "k_noaminds", "k_isdir", "k_dot_only", "k_dot_ok", "k_zero", "k_cfg3", "k_cfg4096", "k_cfg4097" };
    static const char *const pay[] = { "rom.bin", "rom_changed.bin", "s0.bin", "s262143.bin", "s262145.bin", "s524288.bin", "marker.bin", "d3.txt", "d4096.txt", "d4097.txt" };
    char p[1400];
    size_t i;

    for (i = 0; i < sizeof img / sizeof img[0]; i++) {
        snprintf(p, sizeof p, "%s/%s.img", AM_STORAGE_TEST_DIR, img[i]); (void)unlink(p);
        snprintf(p, sizeof p, "%s/%s.img.chain", AM_STORAGE_TEST_DIR, img[i]); (void)unlink(p);
        snprintf(p, sizeof p, "%s/mtoolsrc_%s.img", AM_STORAGE_TEST_DIR, img[i]); (void)unlink(p);
    }
    for (i = 0; i < sizeof pay / sizeof pay[0]; i++) {
        snprintf(p, sizeof p, "%s/%s", AM_STORAGE_TEST_DIR, pay[i]); (void)unlink(p);
    }
    (void)rmdir(AM_STORAGE_TEST_DIR);
}

static const char *lastlba(void)   /* the text after "lba=" in the last printed line */
{
    const char *l = last_line();
    const char *p = strstr(l, "lba=");
    return p ? p + 4 : "";
}

int main(void)
{
    char cmd[2200], p[1100];
    const char *romp = getenv("AMINDS_R0521_ROM");
    FILE *f;
    uint32_t len, i, a, b, k;
    uint8_t d1[32], d2[32], pinned[32];
    int rc;
    static const char *absent_imgs[4] = { "k_nofile.img", "k_nodir.img", "k_noaminds.img", "k_isdir.img" };
    static const uint32_t absent_fr[4] = { 4u, 5u, 5u, 4u };   /* FR_NO_FILE / FR_NO_PATH */

    printf("=== R0592 AT-2: the Kickstart ROM's reader on real FAT32 images (spec KS-2, AT-2 items 1-15) ===\n");
    if (romp == NULL) romp = AMINDS_R0521_ROM;
    f = fopen(romp, "rb");
    if (f == NULL || fread(g_rom, 1u, ROMSZ, f) != ROMSZ) fatal("the Kickstart ROM is required (read in place from its path) and could not be read - this check never skips");
    { uint8_t t; if (fread(&t, 1, 1, f) != 0) fatal("the ROM file is longer than 262,144 bytes"); }
    fclose(f);
    atexit(cleanup);
    snprintf(g_dir, sizeof g_dir, "%s", AM_STORAGE_TEST_DIR);
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_dir);
    run_shell(cmd, "cannot make the image directory in the build tree");
    /* the payloads: the ROM only into the scratch directory; one byte changed; synthetic sizes; resource-fork marker; drives.txt texts */
    memcpy(g_romc, g_rom, ROMSZ); g_romc[1000] ^= 0x01u;
    path_of(p, sizeof p, "rom.bin");         f = fopen(p, "wb"); if (f == NULL || fwrite(g_rom, 1u, ROMSZ, f) != ROMSZ) fatal("write rom.bin"); fclose(f);
    path_of(p, sizeof p, "rom_changed.bin"); f = fopen(p, "wb"); if (f == NULL || fwrite(g_romc, 1u, ROMSZ, f) != ROMSZ) fatal("write rom_changed.bin"); fclose(f);
    write_payload("s0.bin", 0u, 30u); write_payload("s262143.bin", 262143u, 31u); write_payload("s262145.bin", 262145u, 32u); write_payload("s524288.bin", 524288u, 33u);
    write_payload("marker.bin", 4096u, 34u);
    write_payload("d3.txt", 3u, 35u); write_payload("d4096.txt", 4096u, 36u); write_payload("d4097.txt", 4097u, 37u);
    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_STORAGE_TEST_GENERATOR, g_dir);
    run_shell(cmd, "make_ks_images.sh could not build the card images");
    sha_of(g_rom, ROMSZ, pinned);
    check(memcmp(pinned, am_ksrom_entry_digest(0), 32) == 0, "setup: the ROM at its path is the pinned Kickstart 1.3 rev 34.5 (the list's entry 0)");

    /* 1 present and exact */
    canary();
    rc = read_rom("k_ok.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_OK, "1 the file present and exact: OK");
    check_u(len, ROMSZ, "1 ... length 262,144");
    check(memcmp(g_buf, g_rom, ROMSZ) == 0, "1 ... the bytes equal the source's");
    check(canary_tail_intact(), "1 ... nothing written beyond `want` (the reader never writes past the buffer's 262,144)");
    sha_of(g_buf, len, d1);
    check(am_ksrom_check(len, d1, NULL) == AM_KSROM_OK, "1 ... the digest of what the reader returned is the list's entry 0");
    check_u(g_fread_calls, 1u, "14 exactly ONE f_read for the whole file");
    check_u(g_fread_last_bytes, ROMSZ, "14 ... of 262,144 bytes");
    check_u(g_writes_seen, 0u, "1 ... the seam is idle: no write attempted");
    printf("  [RECORD] k_ok.img (512-byte clusters): %u disk_read calls, %u sectors in all; %u calls and %u sectors on the file's data clusters (max %u sectors per call)\n",
           g_k.calls, g_k.sectors, g_k.data_calls, g_k.data_sectors, g_k.data_max_call);
    check_u(g_k.data_sectors, ROMSZ / 512u, "14 ... the data clusters are read once each (512 sectors)");
    check(g_k.data_max_call <= AM_SD_MAX_BLOCK_COUNT_T, "14 ... no call above AM_SD_MAX_BLOCK_COUNT (65,535 blocks)");

    canary();
    rc = read_rom("k_ok64.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_OK, "1b 32 KiB clusters: OK");
    check(memcmp(g_buf, g_rom, ROMSZ) == 0 && len == ROMSZ, "1b ... the bytes equal the source's");
    check_u(g_fread_calls, 1u, "14b exactly ONE f_read on a 32 KiB-cluster volume too");
    printf("  [RECORD] k_ok64.img (32 KiB clusters, spc %u): %u disk_read calls, %u sectors in all; %u calls and %u sectors on the file's data clusters (max %u sectors per call):",
           g_spc, g_k.calls, g_k.sectors, g_k.data_calls, g_k.data_sectors, g_k.data_max_call);
    for (i = 0; i < g_k.calls && i < 70000u; i++) if (g_k.lba[i] >= g_k.dlo && g_k.lba[i] <= g_k.dhi) printf(" [%u+%u]", g_k.lba[i], g_k.cnt[i]);
    printf("\n");
    check_u(g_k.data_sectors, ROMSZ / 512u, "14b ... the data is 512 sectors in all");
    check(g_k.data_max_call <= g_spc && g_k.data_max_call <= AM_SD_MAX_BLOCK_COUNT_T, "14b ... each data call is at most one cluster and below 65,535 blocks (ff.c clips at the cluster boundary)");
    check_u(g_k.data_calls, (ROMSZ / 512u) / g_spc, "14b ... 8 data calls of one 32 KiB cluster each");

    /* 2 a different case */
    canary();
    rc = read_rom("k_lower.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_OK, "2 the file stored as /aminds/rom/kickstart_a500.rom: OK (FAT names are case-insensitive)");
    check(memcmp(g_buf, g_rom, ROMSZ) == 0, "2 ... the bytes equal the source's");

    /* 3-6 absent */
    for (i = 0; i < 4; i++) {
        static const char *what[4] = { "3 the file absent, /aminds/ROM present", "4 /aminds/ROM absent", "5 /aminds absent", "6 a directory named Kickstart_A500.ROM" };
        canary();
        rc = read_rom(absent_imgs[i], ROMSZ, ROMSZ, &len);
        check_i(rc, AM_STORAGE_ERR_ABSENT, what[i]);
        check_u(len, 0u, "... out_len 0");
        check_u(am_storage_last_fr(), absent_fr[i], "... the FatFs result is FR_NO_FILE (4) or FR_NO_PATH (5) as expected (KS-1.5, KS-2.4)");
        check(canary_intact(), "... the buffer is untouched");
        check(line_with("rom refused absent") != NULL, "... the unit's own line says `rom refused absent`");
    }

    /* 7 wrong sizes: nothing read */
    {
        static const char *im[4] = { "k_s0.img", "k_s262143.img", "k_s262145.img", "k_s524288.img" };
        static const uint32_t sz[4] = { 0u, 262143u, 262145u, 524288u };
        for (i = 0; i < 4; i++) {
            canary();
            rc = read_rom(im[i], ROMSZ, ROMSZ, &len);
            check_i(rc, AM_STORAGE_ERR_SIZE, "7 a file of the wrong size: SIZE");
            check_u(len, sz[i], "7 ... out_len is the file's own size");
            check_u(g_k.data_calls, 0u, "7 ... NO data block read issued (the block device's count of reads on the file's clusters)");
            check(canary_intact(), "7 ... the buffer's canary is intact");
            check_u(g_fread_calls, 0u, "7 ... no f_read issued");
        }
        /* a size above cap with want 0 is refused without reading, as the configuration's rule says */
        canary();
        rc = read_rom("k_s262145.img", ROMSZ, 0u, &len);
        check_i(rc, AM_STORAGE_ERR_SIZE, "7 a size above `cap` (want 0): SIZE");
        check(g_k.data_calls == 0u && canary_intact() && len == 0u, "7 ... nothing read, buffer intact, out_len 0 (the configuration's call keeps R0571 T-STOR S6: only a ROM call, want != 0, names the file's size)");
        /* want is exact, not a maximum: 262,143 wanted from the 262,143-byte file is OK */
        canary();
        rc = read_rom("k_s262143.img", ROMSZ, 262143u, &len);
        check_i(rc, AM_STORAGE_OK, "7 want = the file's size: OK");
        check_u(len, 262143u, "7 ... length 262,143");
        canary();
        rc = read_rom("k_ok.img", ROMSZ, 0u, &len);
        check_i(rc, AM_STORAGE_OK, "7 want 0 = any size up to cap: the ROM reads");
    }

    /* 8 one byte changed: the reader is OK, the digest decides */
    canary();
    rc = read_rom("k_changed.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_OK, "8 right size, one byte changed: the reader is OK (identity is the list's)");
    check(memcmp(g_buf, g_romc, ROMSZ) == 0 && memcmp(g_buf, g_rom, ROMSZ) != 0, "8 ... the bytes are the changed copy");
    sha_of(g_buf, len, d2);
    check(am_ksrom_check(len, d2, NULL) == AM_KSROM_UNKNOWN, "8 ... and the list says UNKNOWN");

    /* 9 resource fork names */
    canary();
    rc = read_rom("k_dot_only.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_ERR_ABSENT, "9 ._Kickstart_A500.ROM beside a missing right file: ABSENT");
    canary();
    rc = read_rom("k_dot_ok.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_OK, "9 ._Kickstart_A500.ROM beside the right file: OK");
    check(memcmp(g_buf, g_rom, ROMSZ) == 0, "9 ... and it is the right file's bytes, not the resource fork's");

    /* 10 read errors at the first, a middle and the last data block */
    for (k = 0; k < 2; k++) {
        const char *img = (k == 0) ? "k_ok.img" : "k_ok64.img";
        uint32_t aims[3];
        geometry(img);
        chain_of(img, &a, &b);
        aims[0] = cl_lba(a); aims[1] = cl_lba((a + b) / 2u); aims[2] = cl_lba(b) + g_spc - 1u;
        for (i = 0; i < 3; i++) {
            char want[40], what[120];
            uint32_t j, start = 0xFFFFFFFFu;
            kopen(img, (int)aims[i]);
            aim(img);
            canary();
            len = 77u;
            rc = am_storage_read_rom(&g_kdev, &g_env, g_buf, ROMSZ, ROMSZ, &len);
            snprintf(what, sizeof what, "10 %s: a read error at the %s data block (LBA %u): READ", img, i == 0 ? "first" : i == 1 ? "middle" : "last", aims[i]);
            check_i(rc, AM_STORAGE_ERR_READ, what);
            check_u(len, 0u, "10 ... out_len 0: never a length with a short buffer");
            check(rc != AM_STORAGE_OK, "10 ... never OK");
            check_u(g_k.failed, aims[i], "10 ... the device failed at the aimed LBA (failed_lba)");
            for (j = 0; j < g_k.calls && j < 70000u; j++) if (g_k.lba[j] <= aims[i] && aims[i] < g_k.lba[j] + g_k.cnt[j]) start = g_k.lba[j];
            snprintf(want, sizeof want, "%u", start);
            check(strcmp(lastlba(), want) == 0, "10 ... the line's lba= names the failing call's first LBA (the unit's seam_error path)");
            check(line_with("rom refused read") != NULL, "10 ... the unit's line says `rom refused read`");
        }
    }

    /* 11, 12 not FAT32, not readable */
    canary(); rc = read_rom("k_fat16.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_ERR_NOT_FAT32, "11 a FAT16 image: NOT_FAT32");
    canary(); rc = read_rom("k_zero.img", ROMSZ, ROMSZ, &len);
    check_i(rc, AM_STORAGE_ERR_MOUNT, "12 a zero-filled image: MOUNT");
    check(canary_intact(), "12 ... the buffer is untouched");

#ifdef AM_EXT_DRIVES
    /* 13 the configuration's path (want 0, cap 4,096) */
    {
        static uint8_t cbuf[4096];
        static uint8_t exp[4097];
        FILE *g;
        const char *im[3] = { "k_cfg3.img", "k_cfg4096.img", "k_cfg4097.img" };
        const char *nm[3] = { "d3.txt", "d4096.txt", "d4097.txt" };
        for (i = 0; i < 3; i++) {
            kopen(im[i], -1);
            memset(cbuf, 0xA5, sizeof cbuf);
            len = 77u;
            rc = am_storage_read_config(&g_kdev, &g_env, cbuf, 4096u, &len);
            path_of(p, sizeof p, nm[i]);
            g = fopen(p, "rb"); memset(exp, 0, sizeof exp);
            if (g == NULL) fatal("payload missing");
            { size_t got = fread(exp, 1, sizeof exp, g); (void)got; } fclose(g);
            if (i < 2) {
                uint32_t n = (i == 0) ? 3u : 4096u;
                check_i(rc, AM_STORAGE_OK, "13 the configuration of 3 / 4,096 bytes reads (want 0)");
                check_u(len, n, "13 ... its length");
                check(memcmp(cbuf, exp, n) == 0, "13 ... its bytes");
            } else {
                size_t j, same = 1;
                check_i(rc, AM_STORAGE_ERR_SIZE, "13 the configuration of 4,097 bytes is refused: SIZE");
                for (j = 0; j < sizeof cbuf; j++) if (cbuf[j] != 0xA5) same = 0;
                check(same == 1 && g_fread_calls == 0u, "13 ... nothing read");
            }
        }
        kopen("k_nofile.img", -1);
        len = 5u;
        check_i(am_storage_read_config(&g_kdev, &g_env, cbuf, 4096u, &len), AM_STORAGE_ERR_ABSENT, "13 no /aminds/drives.txt: ABSENT");
    }
#endif

    /* 15 the error names */
    {
        int c, d;
#ifdef AM_EXT_DRIVES
        const int want_count = AM_STORAGE_ERR_ABSENT + 2;
#else
        const int want_count = AM_STORAGE_ERR_ABSENT + 1;
#endif
        check_i(AM_STORAGE_ERR_COUNT, want_count, "15 AM_STORAGE_ERR_COUNT: ABSENT is in every view, NO_IDENTITY only under AM_EXT_DRIVES");
        check(strcmp(am_storage_error_name(AM_STORAGE_ERR_ABSENT), "absent") == 0, "15 `absent` is spelled in every view");
        for (c = 0; c < AM_STORAGE_ERR_COUNT; c++) {
            check(strcmp(am_storage_error_name(c), "?") != 0, "15 every code up to COUNT has a name");
            for (d = c + 1; d < AM_STORAGE_ERR_COUNT; d++) check(strcmp(am_storage_error_name(c), am_storage_error_name(d)) != 0, "15 the names are pairwise different");
        }
        check(strcmp(am_storage_error_name(AM_STORAGE_ERR_COUNT), "?") == 0, "15 outside the set is \"?\"");
#ifdef AM_EXT_DRIVES
        check(strcmp(am_storage_error_name(AM_STORAGE_ERR_NO_IDENTITY), "no-identity") == 0, "15 `no-identity` under AM_EXT_DRIVES");
#endif
    }
    if (g_k.f != NULL) fclose(g_k.f);
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf(g_failures == 0 ? "  [PASS] R0592 AT-2: the Kickstart ROM's reader\n" : "  [FAIL] R0592 AT-2\n");
    return g_failures == 0 ? 0 : 1;
}
