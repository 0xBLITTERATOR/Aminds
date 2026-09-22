/*
 * test_write_sectors.c - R0482: am_storage_write_sectors, the direct-LBA
 * write, on a contiguous and a fragmented image, block operations counted.
 *
 * First appended to R0463's test file; in R0482's own directory since
 * 2026-09-22 (Francesco's instruction). The harness is R0463's header.
 */
#include "../../../R0463_SD_Storage_Path/tests/host/storage_host_harness.h"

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

int main(void)
{
    harness_begin();
    printf("=== R0482 direct sector write ===\n");
    case_write_sectors("base.img", 0);
    case_write_sectors("frag.img", 1);
    return harness_end("R0482 am_storage_write_sectors");
}
