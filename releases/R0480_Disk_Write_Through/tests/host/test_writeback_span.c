/*
 * test_writeback_span.c - R0480: am_storage_writeback_span on real FAT images.
 *
 * First appended to R0463's test file because the FAT-image harness lived
 * there; in R0480's own directory since 2026-09-22 (Francesco's instruction).
 * The harness is R0463's header.
 */
#include "../../../R0463_SD_Storage_Path/tests/host/storage_host_harness.h"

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

int main(void)
{
    harness_begin();
    printf("=== R0480 write-through span ===\n");
    case_writeback_span();
    return harness_end("R0480 am_storage_writeback_span");
}
