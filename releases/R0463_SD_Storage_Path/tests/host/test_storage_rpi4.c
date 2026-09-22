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
/* R0480 and R0482 once appended their cases here because the harness lived
 * here. Their cases are in their own directories now, and the harness is a
 * header every one of the three includes (storage_host_harness.h). */
#include "storage_host_harness.h"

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
    harness_begin();
    printf("=== R0463 storage path: the load, the refusals and guards 1-5 ===\n");

    case_listing();
    case_load_and_hash();
    case_fragmented_load();
    case_refusals();
    case_cycles();
    case_conv_sd8();
    case_writeback("base.img", "the write-back's load, over a contiguous chain");
    case_writeback("frag.img", "the write-back's load, over a FRAGMENTED chain");
    case_guard1();
    case_guard2();
    case_guard5();
    case_guard5_short_write();
    case_seam_unbound();
    case_medium_adapter();
    case_status_window();

    return harness_end("R0463 am_storage_rpi4");
}
