/*
 * x1_crossing.c - R0529 Gate 0, experiment X1 (scratch; NOT a test, NOT tree code).
 *
 * Reproduces R-IC-SWAPTIME on the host with the existing drive model and
 * R0462's harness, by HASHES ONLY (FNV-1a 32 over each 512-byte sector of the
 * two synthetic media, track = cylinder 54, side 0, sectors 7 and 8 being the
 * pair of the R0525 sitting). The media are SYNTHETIC (R0462's seed pattern,
 * a salt per medium): no ADF and no ROM is read, and nothing here writes to the
 * repository's media or to /home/francesco/Amiga_*.
 *
 * Cases (each on a fresh machine, A = the outgoing diskette, B = the incoming):
 *   S0  control      : no swap, the guest writes sectors 7 and 8 of the track
 *   S1a/b/c          : the SWAP of the board (eject, insert, zero Amiga time)
 *                      while that write is in flight, at three offsets
 *   S2               : the swap at idle, the write armed AFTER it (trackdisk's
 *                      buffered track written once the diskette is the new one)
 *   S3               : the swap at idle, no write at all
 *   S4a/b/c          : the drive left EMPTY while the same write completes and
 *                      B inserted later (what the model already does, no change)
 *   S5               : DSKCHANGE / RDY as the guest reads them, across a swap
 *
 * Build: see run_x1.sh.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_cia.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_medium.h"
#include "mfm_sector_vectors.h"
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"

#define TRK_CYL 54u
#define SIDE    0u
#define S_FIRST 7u
#define S_LAST  8u

static am_disk_medium_t med_a, med_b, med_g;
static am_machine_t mh;       /* helper machine for synthesising words */
static am_machine_t mx;       /* the machine under test */
static uint16_t guest_words[2u * AM_DRIVE_SECTOR_WORDS];

static uint32_t fnv32(const uint8_t *p, unsigned n)
{
    uint32_t h = 2166136261u;
    unsigned i;
    for (i = 0u; i < n; i++) { h = (h ^ p[i]) * 16777619u; }
    return h;
}

static uint8_t *sec(am_disk_medium_t *m, unsigned s)
{
    return &m->bytes[((2u * TRK_CYL + SIDE) * AM_DRIVE_SECTORS + s) * AM_DRIVE_SECTOR_BYTES];
}

static void salt_medium(am_disk_medium_t *m, uint8_t salt)
{
    unsigned i;
    seed_medium(m);
    for (i = 0u; i < AM_DISK_MEDIUM_BYTES; i++) { m->bytes[i] = (uint8_t)(m->bytes[i] ^ salt); }
}

/* A pristine copy of each, for comparison after the run */
static am_disk_medium_t ref_a, ref_b, ref_g;

static void classify(const char *name, am_disk_medium_t *m)
{
    unsigned s;
    unsigned nA = 0, nG = 0, nB = 0;
    printf("    %-10s track-54 sectors 0..10 -> ", name);
    for (s = 0u; s < AM_DRIVE_SECTORS; s++) {
        uint32_t h = fnv32(sec(m, s), AM_DRIVE_SECTOR_BYTES);
        char c;
        if (h == fnv32(sec(&ref_g, s), AM_DRIVE_SECTOR_BYTES) && s >= S_FIRST && s <= S_LAST) { c = 'G'; nG++; }
        else if (h == fnv32(sec(&ref_a, s), AM_DRIVE_SECTOR_BYTES)) { c = 'a'; nA++; }
        else if (h == fnv32(sec(&ref_b, s), AM_DRIVE_SECTOR_BYTES)) { c = 'b'; nB++; }
        else { c = '?'; }
        putchar(c);
    }
    printf("   (G = the guest's write, a = outgoing's own, b = incoming's own; whole-image fnv32 %08x, generation %u)\n",
           fnv32(m->bytes, AM_DISK_MEDIUM_BYTES), (unsigned)m->generation);
    (void)nA; (void)nG; (void)nB;
}

/* the guest's two-sector MFM, synthesised by the drive's own encoder from a
 * medium whose sectors 7 and 8 carry the guest's data */
static void make_guest_words(void)
{
    unsigned i;
    unsigned gap = AM_DRIVE_TRACK_WORDS_PAL - AM_DRIVE_SECTORS * AM_DRIVE_SECTOR_WORDS;

    memcpy(&med_g, &med_a, sizeof(med_g));
    for (i = 0u; i < AM_DRIVE_SECTOR_BYTES; i++) {
        sec(&med_g, S_FIRST)[i] = (uint8_t)(0x5Au ^ (uint8_t)(i * 3u));
        sec(&med_g, S_LAST)[i]  = (uint8_t)(0xA5u ^ (uint8_t)(i * 7u));
    }
    memcpy(&ref_g, &med_g, sizeof(ref_g));
    (void)compose(&mh, &am_machine_profile_a500_pal);
    (void)am_machine_disk_insert(&mh, &med_g);
    seek(&mh, TRK_CYL, SIDE);
    for (i = 0u; i < 2u * AM_DRIVE_SECTOR_WORDS; i++) {
        guest_words[i] = mh.drive.trk[gap + S_FIRST * AM_DRIVE_SECTOR_WORDS + i];
    }
}

static void fresh(void)
{
    unsigned i;
    memcpy(&med_a, &ref_a, sizeof(med_a));
    memcpy(&med_b, &ref_b, sizeof(med_b));
    (void)compose(&mx, &am_machine_profile_a500_pal);
    (void)am_machine_disk_insert(&mx, &med_a);
    seek(&mx, TRK_CYL, SIDE);
    for (i = 0u; i < 2u * AM_DRIVE_SECTOR_WORDS; i++) {
        (void)am_memory_storage_write16(&mx.memory, READ_BUFFER + i * 2u, guest_words[i]);
    }
}

static void arm_write(void)
{
    unsigned gap = AM_DRIVE_TRACK_WORDS_PAL - AM_DRIVE_SECTORS * AM_DRIVE_SECTOR_WORDS;
    arm_dma(&mx, READ_BUFFER, (uint16_t)(2u * AM_DRIVE_SECTOR_WORDS), 1);
    seed_rotation(&mx, (uint16_t)(gap + S_FIRST * AM_DRIVE_SECTOR_WORDS));
}

static void finish(uint64_t words)
{
    (void)run_until_dskblk(&mx, (words + 8u) * AM_DRIVE_WORD_CCK);
    (void)elapse(&mx, 4u * AM_DRIVE_WORD_CCK);
}

static void zero_time_swap(void)
{
    /* the board's swap: eject, [write-through, load: no machine time], insert */
    (void)am_machine_disk_eject(&mx);
    (void)am_machine_disk_insert(&mx, &med_b);
}

int main(void)
{
    unsigned nwords[3] = { 1u, 700u, 100u };
    const char *nname[3] = { "eject 1 word into the write", "eject 700 words in (sector 7 complete)", "eject 100 words in (inside sector 7)" };
    unsigned k;

    salt_medium(&ref_a, 0x00u);
    salt_medium(&ref_b, 0x3Cu);
    memcpy(&med_a, &ref_a, sizeof(med_a));
    make_guest_words();
    printf("X1: R-IC-SWAPTIME on the host. Synthetic media; hashes only.\n");
    printf("    track 54 = cylinder %u side %u; the guest writes sectors %u and %u (%u MFM words).\n",
           TRK_CYL, SIDE, S_FIRST, S_LAST, 2u * AM_DRIVE_SECTOR_WORDS);

    printf("\nS0 control: no swap\n");
    fresh(); arm_write(); finish(2u * AM_DRIVE_SECTOR_WORDS);
    classify("A (out)", &med_a); classify("B (in)", &med_b);

    for (k = 0u; k < 3u; k++) {
        printf("\nS1%c today's swap, in flight: %s, insert B at once (zero Amiga time)\n", 'a' + (char)k, nname[k]);
        fresh(); arm_write(); (void)elapse(&mx, nwords[k] * AM_DRIVE_WORD_CCK);
        zero_time_swap();
        finish(2u * AM_DRIVE_SECTOR_WORDS);
        classify("A (out)", &med_a); classify("B (in)", &med_b);
    }

    printf("\nS2 swap at idle, then the guest's buffered track is written (the dirty-buffer case)\n");
    fresh(); zero_time_swap(); arm_write(); finish(2u * AM_DRIVE_SECTOR_WORDS);
    classify("A (out)", &med_a); classify("B (in)", &med_b);

    printf("\nS3 swap at idle, no guest write\n");
    fresh(); zero_time_swap(); (void)elapse(&mx, 5000u);
    classify("A (out)", &med_a); classify("B (in)", &med_b);

    for (k = 0u; k < 3u; k++) {
        printf("\nS4%c the drive left EMPTY (no model change): %s, the write completes into the empty drive, B inserted afterwards\n", 'a' + (char)k, nname[k]);
        fresh(); arm_write(); (void)elapse(&mx, nwords[k] * AM_DRIVE_WORD_CCK);
        (void)am_machine_disk_eject(&mx);
        finish(2u * AM_DRIVE_SECTOR_WORDS);
        printf("    DSKBLK raised with the drive empty: %s\n", (mx.chipset.intreq & INT_DSKBLK) ? "yes" : "NO");
        (void)elapse(&mx, 20u * 70944u);   /* ~20 fields empty */
        (void)am_machine_disk_insert(&mx, &med_b);
        (void)elapse(&mx, 4000u);
        classify("A (out)", &med_a); classify("B (in)", &med_b);
    }

    printf("\nS5 what the guest reads on PA5..PA2 (RDY TK0 WPRO CHNG; 0 = asserted), motor on, DF0 selected\n");
    fresh(); (void)elapse(&mx, 1000u);
    printf("    diskette in, after seek's steps : %X  (CHNG bit %u)\n", sense(&mx), sense(&mx) & 1u);
    (void)am_machine_disk_eject(&mx); (void)elapse(&mx, 1000u);
    printf("    ejected                           : %X  (CHNG bit %u, RDY bit %u)\n", sense(&mx), sense(&mx) & 1u, (sense(&mx) >> 3) & 1u);
    (void)am_machine_disk_insert(&mx, &med_b); (void)elapse(&mx, 1000u);
    printf("    inserted, no step yet             : %X  (CHNG bit %u)\n", sense(&mx), sense(&mx) & 1u);
    df0_step(&mx, PRB_ON_SIDE0, 1); (void)elapse(&mx, 1000u);
    printf("    after one step pulse              : %X  (CHNG bit %u)\n", sense(&mx), sense(&mx) & 1u);
    printf("\nX1 done\n");
    return 0;
}
