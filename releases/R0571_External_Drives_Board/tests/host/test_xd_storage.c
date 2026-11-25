/*
 * test_xd_storage.c - R0571 T-STOR (ADR-0092 D4, D2.2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)";
 * specs/external_drives_board.txt 13.4, 2.2, 4.1-4.4): THE STORAGE UNIT'S RECORDS, A FILE'S IDENTITY AND THE CONFIGURATION'S READ, on
 * real FAT32 images built by script (make_xd_images.sh, R0569's T-LN-FAT method) from synthetic payloads, through R0463's file-backed
 * block device (storage_host_harness.h, included). Compiled with AM_EXT_DRIVES against src/hal/rpi4/am_storage_rpi4.c itself.
 *   S1 A into record 0 and B into record 1; sector k of A's medium written through record 0: only A's file changes, in one block; through
 *      record 1: only B's file changes; the unit-less am_storage_write_sectors is record 0;
 *   S2 a reload of record 1 (C) leaves record 0's write-through to A intact, and record 1 then writes C;
 *   S3 a record outside 0..3 is refused (load and write); an unloaded record refuses its write;
 *   S4 identify: A's first cluster, the same for a case variant of A's name; distinct files distinct values; the record identity equals
 *      it after a load; a wrong-size file and a missing name refused; identify touches no record;
 *   S5 a load into record 1 leaves CONV-SD8's words alone (record 0's periodic write-back still due, review N2-3);
 *   S6 the configuration: present (its bytes), absent (ABSENT), 4,097 bytes (SIZE, nothing read), exactly 4,096 bytes (OK).
 */
#include "../../../R0463_SD_Storage_Path/tests/host/storage_host_harness.h"

#define AM_XD_CFG_MAX_T 4096u                          /* ADR-0092 D2.2's AM_XD_CFG_MAX, as the boot stop passes it */

static uint8_t g_mb[DD_BYTES];                          /* record 1's medium (B, then C) */
static const am_storage_medium_view_t g_vb = { g_mb, NULL, NULL, NULL };
static uint8_t g_pa[DD_BYTES], g_pb[DD_BYTES], g_pc[DD_BYTES], g_tmp[DD_BYTES];

/* a file of /aminds/disks on image `img`, extracted by mtools into `out` */
static void extract(const char *img, const char *name, uint8_t *out)
{
    char cmd[3000], dst[1100];

    path_of(dst, sizeof dst, "extract.bin");
    snprintf(cmd, sizeof cmd, "MTOOLSRC='%s/mtoolsrc_%s' mcopy -n -o 'z:/aminds/disks/%s' '%s'", g_dir, img, name, dst);
    run_shell(cmd, "mcopy could not extract a diskette");
    read_file(dst, out, DD_BYTES);
}

static void payload(const char *name, uint8_t *buf)
{
    char p[1100];

    path_of(p, sizeof p, name);
    read_file(p, buf, DD_BYTES);
}

static void write_text(const char *name, const char *text, size_t n)
{
    char p[1100];
    FILE *f;

    path_of(p, sizeof p, name);
    f = fopen(p, "wb");
    if (f == NULL || fwrite(text, 1u, n, f) != n) {
        fatal("cannot write a configuration payload");
    }
    (void)fclose(f);
}

int main(void)
{
    char cmd[2200], p[1100];
    static char cfg_long[4097], cfg_edge[4096];
    static uint8_t buf[AM_XD_CFG_MAX_T];
    uint32_t len = 99u, ca = 0u, ca2 = 0u, cb = 0u, cc = 0u, x = 0u;
    size_t i;

    printf("=== R0571 T-STOR: the storage records, the identity, the configuration (spec 13.4) ===\n");
    snprintf(g_dir, sizeof g_dir, "%s", AM_STORAGE_TEST_DIR);
    snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_dir);
    run_shell(cmd, "cannot make the image directory in the build tree");
    write_payload("adf_a.bin", DD_BYTES, 21u);
    write_payload("adf_b.bin", DD_BYTES, 22u);
    write_payload("adf_c.bin", DD_BYTES, 23u);
    write_payload("small.bin", 4096u, 24u);
    write_text("cfg.txt", "external 1\ndf1 B.adf\n", 21u);
    for (i = 0; i < sizeof cfg_long; i++) cfg_long[i] = (i % 64u == 63u) ? '\n' : '#';
    for (i = 0; i < sizeof cfg_edge; i++) cfg_edge[i] = (i % 64u == 63u) ? '\n' : '#';
    write_text("cfg_long.txt", cfg_long, sizeof cfg_long);
    write_text("cfg_edge.txt", cfg_edge, sizeof cfg_edge);
    snprintf(cmd, sizeof cmd, "'%s' '%s'", AM_STORAGE_TEST_GENERATOR, g_dir);
    run_shell(cmd, "make_xd_images.sh could not build the card images");
    payload("adf_a.bin", g_pa); payload("adf_b.bin", g_pb); payload("adf_c.bin", g_pc);

    path_of(p, sizeof p, "xd.img");
    bd_open(p);

    /* S1 */
    medium_reset();
    check_i(am_storage_load_rec(&g_dev, &g_env, 0u, "A.adf", &g_view, 0u), AM_STORAGE_OK, "S1 A loaded into record 0");
    check_i(am_storage_load_rec(&g_dev, &g_env, 1u, "B.adf", &g_vb, 0u), AM_STORAGE_OK, "S1 B loaded into record 1");
    check(memcmp(g_medium, g_pa, DD_BYTES) == 0 && memcmp(g_mb, g_pb, DD_BYTES) == 0, "S1 the media hold A and B");
    memset(g_medium + 100u * SECTOR, 0x5A, SECTOR);
    g_bd.writes = 0u;
    check_i(am_storage_write_sectors_rec(&g_dev, 0u, &g_view, 100u, 1u), AM_STORAGE_OK, "S1 sector 100 of A through record 0");
    check_u(g_bd.writes, 1u, "S1 one device write");
    extract("xd.img", "A.adf", g_tmp);
    check(memcmp(g_tmp, g_medium, DD_BYTES) == 0, "S1 A's file is A's medium (sector 100 changed)");
    extract("xd.img", "B.adf", g_tmp);
    check(memcmp(g_tmp, g_pb, DD_BYTES) == 0, "S1 B's file is untouched by record 0's write");
    memset(g_mb + 200u * SECTOR, 0xC3, 2u * SECTOR);
    check_i(am_storage_write_sectors_rec(&g_dev, 1u, &g_vb, 200u, 2u), AM_STORAGE_OK, "S1 sectors 200-201 of B through record 1");
    extract("xd.img", "B.adf", g_tmp);
    check(memcmp(g_tmp, g_mb, DD_BYTES) == 0, "S1 B's file is B's medium (sectors 200-201 changed)");
    extract("xd.img", "A.adf", g_tmp);
    check(memcmp(g_tmp, g_medium, DD_BYTES) == 0, "S1 A's file is untouched by record 1's write");
    memset(g_medium + 101u * SECTOR, 0x11, SECTOR);
    check_i(am_storage_write_sectors(&g_dev, &g_view, 101u, 1u), AM_STORAGE_OK, "S1 the unit-less write is record 0's");
    extract("xd.img", "A.adf", g_tmp);
    check(memcmp(g_tmp, g_medium, DD_BYTES) == 0, "S1 the unit-less write landed in A");

    /* S2 */
    check_i(am_storage_load_rec(&g_dev, &g_env, 1u, "C.adf", &g_vb, 0u), AM_STORAGE_OK, "S2 C reloaded into record 1");
    memset(g_medium + 300u * SECTOR, 0x77, SECTOR);
    check_i(am_storage_write_sectors_rec(&g_dev, 0u, &g_view, 300u, 1u), AM_STORAGE_OK, "S2 record 0 writes after record 1's reload");
    extract("xd.img", "A.adf", g_tmp);
    check(memcmp(g_tmp, g_medium, DD_BYTES) == 0, "S2 record 0's write-through still lands in A");
    extract("xd.img", "C.adf", g_tmp);
    check(memcmp(g_tmp, g_pc, DD_BYTES) == 0, "S2 C untouched by record 0");
    memset(g_mb + 7u * SECTOR, 0x99, SECTOR);
    check_i(am_storage_write_sectors_rec(&g_dev, 1u, &g_vb, 7u, 1u), AM_STORAGE_OK, "S2 record 1 writes C now");
    extract("xd.img", "C.adf", g_tmp);
    check(memcmp(g_tmp, g_mb, DD_BYTES) == 0, "S2 C's file is record 1's medium");
    extract("xd.img", "B.adf", g_tmp);
    check(memcmp(g_tmp + 7u * SECTOR, g_pb + 7u * SECTOR, SECTOR) == 0, "S2 B no longer written by record 1");

    /* S3 */
    check_i(am_storage_load_rec(&g_dev, &g_env, 4u, "A.adf", &g_vb, 0u), AM_STORAGE_ERR_ARGUMENT, "S3 load into record 4 refused");
    check_i(am_storage_write_sectors_rec(&g_dev, 4u, &g_view, 0u, 1u), AM_STORAGE_ERR_ARGUMENT, "S3 write through record 4 refused");
    check_i(am_storage_write_sectors_rec(&g_dev, 2u, &g_view, 0u, 1u), AM_STORAGE_ERR_NOT_LOADED, "S3 record 2, never loaded, refuses");

    /* S4 */
    check_i(am_storage_identify(&g_dev, &g_env, "A.adf", &ca), AM_STORAGE_OK, "S4 identify A");
    check_i(am_storage_identify(&g_dev, &g_env, "a.ADF", &ca2), AM_STORAGE_OK, "S4 identify a case variant of A");
    check(ca != 0u && ca == ca2, "S4 A and its case variant give one identity");
    check_i(am_storage_identify(&g_dev, &g_env, "B.adf", &cb), AM_STORAGE_OK, "S4 identify B");
    check_i(am_storage_identify(&g_dev, &g_env, "C.adf", &cc), AM_STORAGE_OK, "S4 identify C");
    check(cb != ca && cc != ca && cc != cb, "S4 distinct files give distinct identities");
    check_u(am_storage_rec_identity(0u), ca, "S4 record 0's identity is A's first cluster");
    check_u(am_storage_rec_identity(1u), cc, "S4 record 1's identity is C's first cluster");
    check_u(am_storage_rec_identity(2u), 0u, "S4 an unloaded record's identity is 0");
    x = 7u;
    check_i(am_storage_identify(&g_dev, &g_env, "W.adf", &x), AM_STORAGE_ERR_SIZE, "S4 a wrong-size file is not an identity");
    check_u(x, 0u, "S4 ... and the out value is 0");
    x = 7u;
    check(am_storage_identify(&g_dev, &g_env, "missing.adf", &x) != AM_STORAGE_OK && x == 0u, "S4 a missing name is refused");
    memset(g_medium + 400u * SECTOR, 0x3C, SECTOR);
    check_i(am_storage_write_sectors_rec(&g_dev, 0u, &g_view, 400u, 1u), AM_STORAGE_OK, "S4 record 0 writes after the identifies");
    extract("xd.img", "A.adf", g_tmp);
    check(memcmp(g_tmp, g_medium, DD_BYTES) == 0, "S4 identify touched no record (A still written)");

    /* S5 */
    medium_reset();
    g_generation = 5u;
    check_i(am_storage_load_rec(&g_dev, &g_env, 0u, "A.adf", &g_view, 0u), AM_STORAGE_OK, "S5 A reloaded into record 0 (mark 5)");
    g_generation = 6u;
    sample(1, 6u);
    (void)am_storage_status(&g_view, 1);          /* the two consecutive quiet statuses of CONV-SD8 */
    sample(1, 6u);
    check(am_storage_status(&g_view, 1) == 1, "S5 the periodic write-back is due before record 1's load");
    check_i(am_storage_load_rec(&g_dev, &g_env, 1u, "B.adf", &g_vb, 0u), AM_STORAGE_OK, "S5 B loaded into record 1 after the samples");
    check(am_storage_status(&g_view, 1) == 1, "S5 CONV-SD8's words survive a load into record 1: still due (review N2-3)");
    /* FINDING F-WB (Gate 3, recorded): the write-backs are record 0's (spec 4.2) but the path is single and set by each call (spec 4.1),
     * and they take no name: after a load into record 1 the path names B, and guard 1 refuses record 0's write-back (the open file's
     * chain is not record 0's). Nothing is written to either file. Unreached from the Kickstart image (main.c:2745-2756). */
    extract("xd.img", "B.adf", g_tmp);
    check_i(am_storage_writeback(&g_dev, &g_env, &g_view, 0u), AM_STORAGE_ERR_GUARD1_SEQUENCE,
            "S5 F-WB: record 0's write-back after a load into record 1 is refused by guard 1");
    extract("xd.img", "B.adf", g_pb);
    check(memcmp(g_tmp, g_pb, DD_BYTES) == 0, "S5 F-WB: ... and B's file is unchanged");
    bd_close();

    /* S6 */
    path_of(p, sizeof p, "xd.img");
    bd_open(p);
    memset(buf, 0, sizeof buf);
    check_i(am_storage_read_config(&g_dev, &g_env, buf, AM_XD_CFG_MAX_T, &len), AM_STORAGE_OK, "S6 drives.txt read");
    check(len == 21u && memcmp(buf, "external 1\ndf1 B.adf\n", 21u) == 0, "S6 ... its 21 bytes");
    bd_close();
    path_of(p, sizeof p, "xd_nocfg.img");
    bd_open(p);
    len = 99u;
    check_i(am_storage_read_config(&g_dev, &g_env, buf, AM_XD_CFG_MAX_T, &len), AM_STORAGE_ERR_ABSENT, "S6 no drives.txt: absent");
    check_u(len, 0u, "S6 ... nothing read");
    bd_close();
    path_of(p, sizeof p, "xd_long.img");
    bd_open(p);
    len = 99u;
    g_bd.reads = 0u;
    check_i(am_storage_read_config(&g_dev, &g_env, buf, AM_XD_CFG_MAX_T, &len), AM_STORAGE_ERR_SIZE, "S6 4,097 bytes: refused whole");
    check_u(len, 0u, "S6 ... nothing read");
    bd_close();
    path_of(p, sizeof p, "xd_edge.img");
    bd_open(p);
    check_i(am_storage_read_config(&g_dev, &g_env, buf, AM_XD_CFG_MAX_T, &len), AM_STORAGE_OK, "S6 exactly 4,096 bytes: read");
    check(len == 4096u && memcmp(buf, cfg_edge, 4096u) == 0, "S6 ... all 4,096 bytes");
    bd_close();

    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    printf("  [%s] R0571 T-STOR: four records, the identity by first cluster, the configuration's read\n", g_failures ? "FAIL" : "PASS");
    return g_failures ? 1 : 0;
}
