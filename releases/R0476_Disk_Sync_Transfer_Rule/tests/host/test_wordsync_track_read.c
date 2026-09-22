/*
 * test_wordsync_track_read.c - R0476: a whole-track read with WORDSYNC ON
 * through the R0462 drive, which nothing exercised before this release.
 *
 * First appended to tests/machine/test_disk_drive.c because the drive harness
 * lived there; in R0476's own directory since 2026-09-22 (Francesco's
 * instruction). The harness is R0462's header.
 */
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"

/*
 * R0476 (ADR-0031 Amendment A2) - A WHOLE-TRACK READ WITH WORDSYNC **ON**,
 * THROUGH THE DRIVE, WHICH NOTHING EXERCISED BEFORE.
 *
 * Its absence was the real gap behind R-DEMO1, and it was found at R0476's
 * Gate 2 review rather than by me: group_d_read above writes
 * `wr16(m, ADKCON, ADK_WORDSYNC)` with bit 15 CLEAR, which is a CLEAR, so
 * every drive-level read in this file ran with the gate wide open and the
 * amended branch was never entered here at all.
 *
 * WHAT IT PROVES is exactly the shape RKM Devices Appendix C describes for
 * the Amiga's own trackdisk - "The Amiga does a full track read ... The data
 * buffer is examined ... It can then search past the gap for the next sync
 * byte" - and that Capricorn One executes: a buffer a loader can SEARCH.
 * The first transferred word is itself a $4489, being the SECOND of the
 * pair node015B of the RKM Devices manual puts at words 2-3 of every
 * sector; under the rule R0476 repealed it, and every later mark, would
 * have been withheld and the buffer would have been unsearchable.
 */
#define R0476_WORDS 1200u

static void group_d_read_wordsync(void)
{
    static am_machine_t *m = &g_machine;
    unsigned wrong = 0u;
    unsigned marks_ram = 0u;
    unsigned marks_trk = 0u;
    uint16_t first = 0u;
    uint16_t i;
    uint64_t spent;
    int found = 0;

    printf("(d) R0476: a whole-track read with WORDSYNC ON - the searchable "
           "buffer\n");

    seed_medium(&g_medium);
    CHECK(compose(m, &am_machine_profile_a500_pal), "a PAL machine is composed");
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "a diskette is in");
    seek(m, 1u, 1u);
    wr16(m, DSKSYNC, AM_DRIVE_SYNC_WORD);
    wr16(m, ADKCON, (uint16_t)(ADK_SET | ADK_WORDSYNC));
    CHECK((m->chipset.adkcon & ADK_WORDSYNC) != 0u,
          "*** WORDSYNC is actually SET this time - bit 15 makes it a SET, and "
          "every other drive-level read in this file clears it instead");

    arm_dma(m, READ_BUFFER, (uint16_t)R0476_WORDS, 0);
    seed_rotation(m, 0u);
    spent = run_until_dskblk(m, ((uint64_t)AM_DRIVE_TRACK_WORDS_PAL
                                 + (uint64_t)R0476_WORDS)
                                * AM_DRIVE_WORD_CCK + 200000u);
    CHECK(spent != 0u,
          "*** DSKBLK fires: the read completes even though the gate had to "
          "open first, and the words before the first match never counted "
          "against LENGTH");

    for (i = 0u; i < AM_DRIVE_TRACK_WORDS_PAL; i++) {
        if (m->drive.trk[i] == AM_DRIVE_SYNC_WORD) {
            first = i;
            found = 1;
            break;
        }
    }
    CHECK(found, "the synthesised track has a sync mark to open the gate with");

    for (i = 0u; i < (uint16_t)R0476_WORDS; i++) {
        uint16_t got = 0u;
        uint16_t want = m->drive.trk[(uint16_t)((first + 1u + i)
                                                % AM_DRIVE_TRACK_WORDS_PAL)];

        (void)am_memory_storage_read16(&m->memory,
                                       READ_BUFFER + (uint32_t)i * 2u, &got);
        if (got != want) {
            wrong++;
        }
        if (got == AM_DRIVE_SYNC_WORD) {
            marks_ram++;
        }
        if (want == AM_DRIVE_SYNC_WORD) {
            marks_trk++;
        }
    }
    CHECK(wrong == 0u,
          "*** the buffer is the track from the word AFTER the first match, "
          "unbroken - \"DMA will start with the following word from the disk\" "
          "(node0195), and nothing after it is filtered");

    {
        uint16_t head = 0u;

        (void)am_memory_storage_read16(&m->memory, READ_BUFFER, &head);
        CHECK(head == AM_DRIVE_SYNC_WORD,
              "*** THE VERY FIRST TRANSFERRED WORD IS ITSELF A $4489 - the "
              "SECOND of the sector's pair. Under the rule R0476 repealed it "
              "was withheld, and this single assertion would have failed");
    }
    CHECK(marks_ram == marks_trk && marks_ram >= 2u,
          "*** and every sync mark the track carries in that span reached RAM, "
          "none filtered - which is what makes the buffer SEARCHABLE, the "
          "method RKM Devices Appendix C describes for trackdisk itself and "
          "the one Capricorn One uses");
    CHECK(m->chipset.dsk_overflows == 0u && m->chipset.dsk_underruns == 0u,
          "and C-F1/C-F2 stayed at zero with the gate in play");
}

int main(void)
{
    printf("=== R0476: a whole-track read with WORDSYNC ON ===\n");
    group_d_read_wordsync();
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    if (g_failures == 0) {
        printf("  [PASS] R0476 WORDSYNC track read: all %d checks\n", g_checks);
        return 0;
    }
    printf("  [FAIL] R0476 WORDSYNC track read: %d of %d checks failed\n", g_failures, g_checks);
    return 1;
}
