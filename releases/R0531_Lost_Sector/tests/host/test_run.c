/*
 * R0531 T-RUN (ADR-0061 Amendment A2, specs/lost_sector.md section 3): the real layout of a guest track write, through the machine.
 *
 * A saturated 6,815-word write is assembled in guest memory exactly as trackdisk lays it (a leading gap of 832 words of $AAAA, eleven
 * sectors in physical order each followed by its two gap words, one trailing word, the tail overrunning the gap: the last sector's sync sits
 * at stream offset 6,272) and armed through the DMA path as tests/machine/test_disk_drive.c does (arm_dma, seed_rotation). The sectors' words
 * are not hand-encoded: they are the drive's OWN synthesis of a diskette whose track holds the content to be written (the read path), so
 * the write and the read of the model are tied to each other and to nothing else.
 *   cases 0..10  once per physical sector as the LAST in the stream (the stream is rotated): all eleven applied, `generation` +11,
 *                bad_sectors 0, the medium equal to the sectors sent. Against CTL-UNFIXED the last sector of every one is refused (+10).
 *   case 11      the last sector crosses word 0.
 *   case 12      a stream with a sector straddling the seam: that sector neither applied nor counted (P5 at machine level).
 *   case 13      6,333 words, eleven sectors: all applied, unsaturated (P8's analogue).
 * The medium B the machine starts from is the harness's synthetic image; content A is B's track with every byte xor $5A, so every sector
 * change is visible. Built twice from this one source: against the new machine's library and, with -DR0531_TREE_REFERENCE, against the
 * Reference's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_cia.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_medium.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"

/* the harness's CHECK takes a fixed message; this suite wants formatted ones (the harness's own inline functions keep theirs) */
#undef CHECK
#define CHECK(cond, ...) do { g_checks++; if (cond) { printf("  [PASS] "); } else { g_failures++; printf("  [FAIL] "); } printf(__VA_ARGS__); printf("\n"); } while (0)

#ifdef R0531_TREE_REFERENCE
#define TREE "Frozen Reference"
#else
#define TREE "new machine"
#endif

#define SEC_WORDS   542u     /* sync .. last data word */
#define SEC_STRIDE  544u     /* + the two gap words */
#define GAP0        832u
#define TRK_CYL     1u
#define TRK_SIDE    1u

static am_disk_medium_t g_med_b;
static uint16_t g_sec[11][SEC_WORDS];
static uint16_t g_stream[16000];
static unsigned g_stream_len;
static uint8_t g_expect_bytes[AM_DISK_MEDIUM_BYTES];
static uint16_t g_cap_first, g_cap_len;       /* the run's fields, read when DSKBLK fires: the decode that ends the run zeroes wspan_len */

static uint32_t trk_base(void) { return (2u * TRK_CYL + TRK_SIDE) * AM_DRIVE_SECTORS * AM_DRIVE_SECTOR_BYTES; }
static uint8_t a_byte(unsigned s, unsigned i) { return (uint8_t)(medium_byte(TRK_CYL, TRK_SIDE, s, i) ^ 0x5Au); }

static void harvest_sectors(void)
{
    am_machine_t *m = &g_machine;
    unsigned s, i, bad = 0;
    seed_medium(&g_medium);
    for (s = 0; s < 11; s++) for (i = 0; i < 512; i++) g_medium.bytes[trk_base() + s * 512u + i] = a_byte(s, i);
    CHECK(compose(m, &am_machine_profile_a500_pal), "[%s] a PAL machine to synthesise content A", TREE);
    CHECK(am_machine_disk_insert(m, &g_medium) == AM_OK, "content A is in");
    seek(m, TRK_CYL, TRK_SIDE);
    CHECK(m->drive.trk_cyl == TRK_CYL && m->drive.trk_side == TRK_SIDE, "the head is on cylinder 1, side 1");
    for (s = 0; s < 11; s++) {
        for (i = 0; i < SEC_WORDS; i++) g_sec[s][i] = m->drive.trk[352u + s * SEC_STRIDE + i];
        if (g_sec[s][0] != 0x4489u || g_sec[s][1] != 0x4489u) bad++;
    }
    CHECK(bad == 0, "all eleven synthesised sectors begin with the sync pair at 352 + 544*s");
}

static void put_word(uint16_t w) { g_stream[g_stream_len++] = w; }
static void put_sector(unsigned s, int with_gap)
{
    unsigned i;
    for (i = 0; i < SEC_WORDS; i++) put_word(g_sec[s][i]);
    if (with_gap) { put_word(0xAAAAu); put_word(0xAAAAu); }
}

/* Write g_stream through the DMA path to a machine holding content B on the track. */
static void do_write(uint16_t phase)
{
    am_machine_t *m = &g_machine;
    unsigned w;
    uint64_t spent;
    seed_medium(&g_med_b);
    memcpy(g_expect_bytes, g_med_b.bytes, sizeof g_expect_bytes);
    CHECK(compose(m, &am_machine_profile_a500_pal), "[%s] a PAL machine", TREE);
    CHECK(am_machine_disk_insert(m, &g_med_b) == AM_OK, "content B is in");
    seek(m, TRK_CYL, TRK_SIDE);
    for (w = 0; w < g_stream_len; w++) (void)am_memory_storage_write16(&m->memory, READ_BUFFER + w * 2u, g_stream[w]);
    arm_dma(m, READ_BUFFER, (uint16_t)g_stream_len, 1);
    seed_rotation(m, phase);
    spent = run_until_dskblk(m, (uint64_t)g_stream_len * AM_DRIVE_WORD_CCK + 100000u);
    g_cap_first = m->drive.wspan_first; g_cap_len = m->drive.wspan_len;
    CHECK(spent != 0u, "the write of %u words completes", g_stream_len);
    (void)elapse(m, 3u * AM_DRIVE_WORD_CCK);
    if (m->drive.recording != 0u) { prb(m, PRB_IDLE); (void)elapse(m, 8u); }   /* D5.2: deselecting ends the run */
    CHECK(m->drive.recording == 0u && m->drive.trk_dirty == 0u, "the run ended and was decoded");
}

static void expect_sectors_from_a(unsigned mask)
{
    unsigned s, i;
    for (s = 0; s < 11; s++) if (mask & (1u << s))
        for (i = 0; i < 512; i++) g_expect_bytes[trk_base() + s * 512u + i] = a_byte(s, i);
}

static void case_saturated(unsigned k, uint16_t phase, int want_cross)
{
    am_machine_t *m = &g_machine;
    unsigned j, last_sector;
    uint32_t sync_pos;
    char name[96];

    g_stream_len = 0;
    for (j = 0; j < GAP0; j++) put_word(0xAAAAu);
    for (j = 0; j < 11; j++) put_sector((k + j) % 11u, j != 10u);
    put_word(0xAAAAu);
    last_sector = (k + 10u) % 11u;
    snprintf(name, sizeof name, "[%s] sector %u last in the stream (phase %u)", TREE, last_sector, (unsigned)phase);
    CHECK(g_stream_len == 6815u, "%s: the stream is 6,815 words (is %u)", name, g_stream_len);
    do_write(phase);
    CHECK(g_cap_len == m->drive.trk_len, "%s: the run is saturated (wspan_len %u)", name, (unsigned)g_cap_len);
    sync_pos = ((uint32_t)g_cap_first + GAP0 + 10u * SEC_STRIDE) % m->drive.trk_len;
    CHECK(m->drive.trk[sync_pos] == 0x4489u && m->drive.trk[(sync_pos + 1u) % m->drive.trk_len] == 0x4489u,
          "%s: the last sector's sync pair is where the layout puts it (ring position %u)", name, (unsigned)sync_pos);
    if (want_cross) CHECK(sync_pos + SEC_WORDS > m->drive.trk_len, "%s: the last sector CROSSES word 0 (sync at %u)", name, (unsigned)sync_pos);
    CHECK(g_med_b.generation == 11u, "%s: ALL ELEVEN sectors applied, generation %u (the unfixed code gives 10)", name, g_med_b.generation);
    CHECK(m->drive.bad_sectors == 0u, "%s: bad_sectors %u", name, m->drive.bad_sectors);
    expect_sectors_from_a(0x7FFu);
    CHECK(memcmp(g_med_b.bytes, g_expect_bytes, sizeof g_expect_bytes) == 0, "%s: the medium equals the sectors sent (and nothing else changed)", name);
}

static void case_seam_straddle(void)
{
    am_machine_t *m = &g_machine;
    unsigned j;
    g_stream_len = 0;
    for (j = 0; j < 11; j++) put_sector(j, 1);                     /* positions 0 .. 5983 */
    for (j = 0; j < 350u; j++) put_word(0xAAAAu);                  /* 5984 .. 6333: the run is exactly one revolution so far */
    for (j = 0; j < 200u; j++) put_word(g_sec[5][j]);              /* then the first 200 words of sector 5 again: they overwrite positions 0 .. 199 */
    do_write(0u);
    CHECK(g_cap_len == m->drive.trk_len, "[%s] seam stream: saturated (wspan_len %u)", TREE, (unsigned)g_cap_len);
    /* the span at the run's start now has the seam inside it: sync and header of sector 5 (newest), data of sector 0 (older) */
    CHECK(m->drive.bad_sectors == 0u, "[%s] seam stream: the sector straddling the seam is NEITHER APPLIED NOR COUNTED (bad_sectors %u)", TREE, m->drive.bad_sectors);
    CHECK(g_med_b.generation == 10u, "[%s] seam stream: sectors 1..10 applied, sector 0 (its start overwritten) and the straddling span not: generation %u", TREE, g_med_b.generation);
    expect_sectors_from_a(0x7FEu);
    CHECK(memcmp(g_med_b.bytes, g_expect_bytes, sizeof g_expect_bytes) == 0, "[%s] seam stream: sector 0 keeps content B, sectors 1..10 are A's", TREE);
}

static void case_unsaturated(void)
{
    am_machine_t *m = &g_machine;
    unsigned j;
    g_stream_len = 0;
    for (j = 0; j < 351u; j++) put_word(0xAAAAu);
    for (j = 0; j < 11; j++) put_sector(j, j != 10u);
    CHECK(g_stream_len == 6333u, "[%s] unsaturated stream is 6,333 words (is %u)", TREE, g_stream_len);
    do_write(0u);
    CHECK(g_cap_len == 6333u && g_cap_len < m->drive.trk_len, "[%s] unsaturated: wspan_len %u of %u", TREE, (unsigned)g_cap_len, (unsigned)m->drive.trk_len);
    CHECK(g_med_b.generation == 11u, "[%s] unsaturated 6,333-word stream: all eleven applied, generation %u", TREE, g_med_b.generation);
    CHECK(m->drive.bad_sectors == 0u, "[%s] unsaturated: bad_sectors %u", TREE, m->drive.bad_sectors);
    expect_sectors_from_a(0x7FFu);
    CHECK(memcmp(g_med_b.bytes, g_expect_bytes, sizeof g_expect_bytes) == 0, "[%s] unsaturated: the medium equals the sectors sent", TREE);
}

int main(void)
{
    unsigned k;
    printf("R0531 T-RUN (%s): the real layout of a guest track write\n", TREE);
    harvest_sectors();
    for (k = 0; k < 11; k++) case_saturated(k, 0u, 0);
    case_saturated(3u, 5900u, 1);
    case_seam_straddle();
    case_unsaturated();
    printf("R0531 T-RUN (%s): %d checks, %d failure(s)\n", TREE, g_checks, g_failures);
    return g_failures ? 1 : 0;
}
