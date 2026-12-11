/*
 * am_drive.c - DF0: the mechanism, the MFM encoder and the cyclic
 * decoder (R0462, ADR-0061 RATIFIED revision 8; Gate 1 specification
 * releases/R0462_Drive_And_Medium/specs/drive_and_medium.md).
 *
 * am_drive.h states what this module is and what it is not. What
 * follows is the mechanism, and every rule carries its source: an AHRM
 * node (Table 8-5 in node018F, the connector nodes 0110 and 01AA), an
 * RKRM: Devices Appendix C node (015B, 015C), or one of the named
 * hypotheses, interpretations and conventions ADR-0061's Register
 * carries. Nothing here is recalled knowledge.
 *
 * THE ONE-WAY ARROW (specification Sec 2 constraint 2): this file calls
 * no am_cia_* function and reads no am_chipset_t field. It reaches the
 * chip side through five named chipset entries and through nothing
 * else - am_chipset_disk_drive_pins, am_chipset_disk_write_state,
 * am_chipset_disk_output, am_chipset_disk_input and
 * am_chipset_disk_index - and no chipset or memory translation unit
 * reads an am_drive_t field in return. tests/machine/test_disk_drive.c
 * checks both directions, and this file is in
 * tests/check_bus_discipline.sh's participant lists because it is a
 * SCHEDULED participant in the bus's terminating chain - R0467 (ADR-0061
 * Amendment A1) changed it from a per-colour-clock one, which is a change
 * of WHEN it is entered and of nothing else. Those lists are unchanged:
 * am_drive.c is still called from enter_one_cck, just not on every clock.
 */
#include "aminds/am_drive.h"
#include "aminds/am_chipset.h"
#include <stddef.h>
#include <string.h>

/*
 * MFM's two halves of a word. node0194 and node015C give the identical
 * encoding table (1 -> 01, 0 -> 10 after a 0, 0 -> 00 after a 1), which
 * puts the DATA bits at the even positions and the CLOCK bits at the
 * odd ones.
 */
#define DATA_MASK16   0x5555u
#define CLOCK_MASK16  0xAAAAu
#define DATA_MASK32   0x55555555u

/* The words of a sector the DECODER actually reads: the two sync words
 * through the last data word. It is the extent the "wholly inside the
 * run" test uses (specification Sec 6, Gate 3 note); the sector's two
 * leading $AAAA words carry no decoded bit. */
#define SECTOR_DECODE_WORDS  542u

/* ------------------------------------------------------------------ *
 * SMALL TOTAL HELPERS
 * ------------------------------------------------------------------ */

/* G4: the ADF offset of one sector. cyl < 80 and sector < 11 hold by
 * construction at every caller (C-DM2 clamps the head, the synthesis
 * loop bounds the sector, and the decoder rejects sector >= 11), so the
 * result is always inside AM_DISK_MEDIUM_BYTES. */
static uint32_t medium_offset(uint8_t cyl, uint8_t side, uint8_t sector)
{
    uint32_t track = (uint32_t)(2u * (uint32_t)cyl + (uint32_t)side);

    return ((track * AM_DISK_MEDIUM_SECTORS) + (uint32_t)sector)
           * AM_DISK_MEDIUM_SECTOR_BYTES;
}

/* The track buffer as a ring of `trk_len` words (D5.3's cyclic scan). */
static uint16_t word_at(const am_drive_t *drive, uint32_t pos)
{
    return drive->trk[pos % (uint32_t)drive->trk_len];
}

/*
 * node015C's odd-then-even rule, as interpretation I-DM3 reads it: the
 * odd half is (b >> 1) & $55 per byte and the even half is b & $55, the
 * block's bytes in order. Writes n words: n/2 for the odd half, n/2 for
 * the even half. `n` is 4, 16 or 512 at every call.
 */
static void put_block(uint16_t *dst, const uint8_t *src, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i += 2u) {
        uint16_t odd_hi = (uint16_t)((src[i] >> 1) & 0x55u);
        uint16_t odd_lo = (uint16_t)((src[i + 1u] >> 1) & 0x55u);
        uint16_t even_hi = (uint16_t)(src[i] & 0x55u);
        uint16_t even_lo = (uint16_t)(src[i + 1u] & 0x55u);

        dst[i / 2u] = (uint16_t)((odd_hi << 8) | odd_lo);
        dst[(n / 2u) + (i / 2u)] = (uint16_t)((even_hi << 8) | even_lo);
    }
}

/*
 * G1's accumulator: the XOR of the big-endian longwords a run of
 * already odd/even-encoded words forms. The mask is applied because a
 * checksum is over the two HALVES - a clock bit belongs to neither, and
 * the decoder sees words that carry them.
 */
static uint32_t xor_longs(const uint16_t *w, unsigned nwords)
{
    uint32_t acc = 0u;
    unsigned i;

    for (i = 0u; (i + 1u) < nwords; i += 2u) {
        acc ^= ((((uint32_t)w[i] << 16) | (uint32_t)w[i + 1u]) & DATA_MASK32);
    }
    return acc;
}

/* One half of an encoded longword, read cyclically from the buffer. */
static uint32_t half_at(const am_drive_t *drive, uint32_t pos)
{
    return ((((uint32_t)word_at(drive, pos) << 16)
             | (uint32_t)word_at(drive, pos + 1u)) & DATA_MASK32);
}

/* The decoded longword: odd half shifted back up, even half beside it
 * (I-DM3 inverted). */
static uint32_t long_at(const am_drive_t *drive, uint32_t odd_pos, uint32_t even_pos)
{
    return (half_at(drive, odd_pos) << 1) | half_at(drive, even_pos);
}

/* ------------------------------------------------------------------ *
 * TRACK SYNTHESIS (D2)
 * ------------------------------------------------------------------ */

static uint16_t gap_words(const am_drive_t *drive)
{
    return (uint16_t)(drive->trk_len
                      - (uint16_t)(AM_DRIVE_SECTORS * AM_DRIVE_SECTOR_WORDS));
}

/*
 * node015B's per-sector organisation, in its own order, written as DATA
 * BITS ONLY - the clock pass below is what makes it legal MFM.
 *
 *   words 0-1    two bytes of 00 data ($AAAA each, all data bits 0)
 *   words 2-3    two bytes of A1* ($4489 each) - THE MARK, left exactly
 *                as it is, because it is "MFM encoded A1 WITHOUT a
 *                clock pulse" and that illegality is what makes it
 *                findable in the stream (node0195's "magic MFM sync
 *                mark value, $4489")
 *   words 4-7    the info longword: $FF, track, sector, sectors until
 *                end of write (G4)
 *   words 8-23   16 bytes of OS recovery info - ZERO (G4), and NOT
 *                persisted when read back (C-DM7, node00DE: "the
 *                trackdisk device does not interpret this data")
 *   words 24-27  the header checksum (G1)
 *   words 28-31  the data-area checksum (G1)
 *   words 32-543 the 512 data bytes
 *
 * THE CHECKSUMS ARE TAKEN BEFORE ANY CLOCK BIT EXISTS, which is not an
 * ordering convenience: G1 is the XOR of the odd and even HALVES, and a
 * clock bit is in neither half. The "sectors until end of write" byte
 * is 11 - sector, node015B's own first-ever-write numbering (its worked
 * example numbers sector 0 as 11, "this many more sectors with no
 * intervening gaps before I hit a gap").
 */
static void synth_sector(am_drive_t *drive, uint16_t base, uint8_t sector)
{
    uint16_t *w = &drive->trk[base];
    const uint8_t *data;
    uint8_t info[4];
    uint8_t ck[4];
    uint32_t hck;
    uint32_t dck;

    data = &drive->medium->bytes[medium_offset(drive->cyl, drive->side, sector)];

    w[0] = 0u;
    w[1] = 0u;
    w[2] = (uint16_t)AM_DRIVE_SYNC_WORD;
    w[3] = (uint16_t)AM_DRIVE_SYNC_WORD;

    info[0] = 0xFFu;                                            /* "Amiga 1.0 format = $FF" */
    info[1] = (uint8_t)(2u * drive->cyl + drive->side);          /* G4: track = 2*cyl + side */
    info[2] = sector;
    info[3] = (uint8_t)(AM_DRIVE_SECTORS - sector);
    put_block(&w[4], info, 4u);

    memset(&w[8], 0, 16u * sizeof(uint16_t));                    /* the zero label */
    put_block(&w[32], data, AM_DRIVE_SECTOR_BYTES);

    hck = xor_longs(&w[4], 20u);       /* the five header longwords' halves */
    dck = xor_longs(&w[32], 512u);     /* the 128 data longwords' halves    */

    ck[0] = (uint8_t)(hck >> 24);
    ck[1] = (uint8_t)(hck >> 16);
    ck[2] = (uint8_t)(hck >> 8);
    ck[3] = (uint8_t)hck;
    put_block(&w[24], ck, 4u);

    ck[0] = (uint8_t)(dck >> 24);
    ck[1] = (uint8_t)(dck >> 16);
    ck[2] = (uint8_t)(dck >> 8);
    ck[3] = (uint8_t)dck;
    put_block(&w[28], ck, 4u);
}

static int is_sync_position(const am_drive_t *drive, uint16_t pos)
{
    uint16_t gap = gap_words(drive);
    uint16_t off;

    if (pos < gap) {
        return 0;
    }
    off = (uint16_t)((pos - gap) % AM_DRIVE_SECTOR_WORDS);
    return (off == 2u || off == 3u);
}

/*
 * G3, APPLIED TO THE WHOLE STREAM AND ACROSS THE WRAP (C-DM12): a clock
 * bit is 1 only between two 0 data bits. The previous data bit of word 0
 * is the LAST word of the track, which is what makes a rotating track
 * legal MFM at the seam a reader crosses once per revolution.
 *
 * ONE FORWARD PASS IS ENOUGH because the rule reads only DATA bits, and
 * this pass never changes one: masking a word already rewritten with its
 * clock bits gives back exactly the data bits it started with.
 *
 * THE TWO SYNC WORDS ARE SKIPPED, but their own bits still decide the
 * clock bit of the word that follows them. RECORDED DIFFERENCE (Gate 3
 * note in the specification, Sec 5): WinUAE restarts its pass at each
 * sector's info field with a zero previous word and so differs in that
 * one bit; vAmiga carries the real previous byte, as this does. G3's
 * statement - "across the whole stream" - is what decides it here, the
 * decoded DATA is identical either way, and the difference rides on G3's
 * existing Register row rather than being resolved silently.
 */
static void apply_clock_bits(am_drive_t *drive)
{
    uint16_t len = drive->trk_len;
    uint16_t i;

    for (i = 0u; i < len; i++) {
        uint16_t prev;
        uint16_t v;
        uint32_t lv;
        uint32_t nlv;

        if (is_sync_position(drive, i)) {
            continue;
        }
        prev = (uint16_t)(drive->trk[(i == 0u) ? (uint16_t)(len - 1u)
                                               : (uint16_t)(i - 1u)] & DATA_MASK16);
        v = (uint16_t)(drive->trk[i] & DATA_MASK16);
        lv = ((uint32_t)prev << 16) | (uint32_t)v;
        nlv = DATA_MASK32 & ~lv;
        drive->trk[i] = (uint16_t)(v | (uint16_t)(((nlv << 1) & (nlv >> 1))
                                                  & CLOCK_MASK16));
    }
}

/*
 * THE WHOLE TRACK (D2.3, layout G2a): a gap of $AAAA words, then the
 * eleven sectors with no gaps between them - node015B's "Nulls written
 * as a gap, then 11 or 22 sectors of data. No gaps written between
 * sectors." The gap's LENGTH is G2a's and no primary source states it.
 *
 * The buffer is zeroed first, which does two things at once: it gives
 * the gap its data bits (zero, so the clock pass makes every gap word
 * $AAAA) and it leaves the PAL tail - words 6,334 to 6,391, which are
 * never delivered - at a deterministic zero (D2.1).
 *
 * THE INDEX IS AT WORD 0, the start of the gap (D2.5). That is WinUAE's
 * choice; vAmiga places it at sector 0. It is carried with G2a.
 */
static void synth_track(am_drive_t *drive)
{
    uint16_t gap = gap_words(drive);
    uint8_t s;

    memset(drive->trk, 0, sizeof(drive->trk));
    for (s = 0u; s < AM_DRIVE_SECTORS; s++) {
        synth_sector(drive, (uint16_t)(gap + (uint16_t)s * AM_DRIVE_SECTOR_WORDS), s);
    }
    apply_clock_bits(drive);

    drive->trk_cyl = drive->cyl;
    drive->trk_side = drive->side;
    drive->trk_valid = 1u;
    drive->trk_dirty = 0u;
}

/* ------------------------------------------------------------------ *
 * THE DECODER (D5.3)
 * ------------------------------------------------------------------ */

/*
 * Is a `count`-word span starting at `start` WHOLLY INSIDE the closed
 * run, the test taken modulo the track length (D5.3)?
 *
 * The run is `wspan_len` words from `wspan_first`, and both the run and
 * the span may cross word 0. The second clause is the SEAM: a saturated
 * run covers the whole track, so "inside" alone would accept every
 * sector - including one whose words are half from the last revolution
 * and half from the one before. The seam is the edge after
 * `wspan_last`, and a span with that edge in its interior is refused.
 * For a run shorter than a revolution the clause is vacuous by
 * arithmetic (a span inside the run ends at or before `wspan_last`), so
 * it is written once and applies to both cases.
 */
static int span_inside_run(const am_drive_t *drive, uint32_t start, uint32_t count)
{
    uint32_t len = (uint32_t)drive->trk_len;
    uint32_t offset = (start + len - (uint32_t)drive->wspan_first) % len;
    uint32_t seam;

    /* An unsaturated run is a stretch of the ring starting at wspan_first, and the span must lie in it.
     * A saturated run (wspan_len == len) covers every position, so the linear offset says nothing about
     * a span: its words are all in the ring and the seam clause alone decides (R0531, ADR-0061 A2). */
    if ((uint32_t)drive->wspan_len < len && (offset + count) > (uint32_t)drive->wspan_len) {
        return 0;
    }
    seam = ((uint32_t)drive->wspan_last + len - start) % len;
    if ((seam + 1u) < count) {
        return 0;      /* the seam's edge falls inside the span */
    }
    return 1;
}

/*
 * One candidate sector, its sync pair at `sync`. Returns 1 when 512
 * bytes were applied, 0 otherwise; `*out_valid` says whether the sector
 * was well formed, so the caller can count C-DM8's invalid ones.
 *
 * WHAT IS CHECKED, and every one of them has a trackdisk error code
 * behind it (node00FA, which is why a syntactically valid word stream
 * was not enough - R0449's negative result): the format byte $FF
 * (TDERR_BadSecID, 23), the track number against the BUFFER'S identity
 * and not the head's position (23 again), the sector number's range,
 * and both G1 checksums (TDERR_BadHdrSum 24, TDERR_BadSecSum 25).
 *
 * WHAT IS NOT PERSISTED: the label (C-DM7) and the "sectors until end of
 * write" byte, which node015B says changes at every rewrite of the
 * track and which an ADF has nowhere to hold.
 */
/* R0517: the process-wide medium write tap (am_drive.h) */
static void (*g_drive_tap)(void *ctx, uint32_t medium_offset, const uint8_t *bytes, uint32_t len);
static void *g_drive_tap_ctx;

void am_drive_set_write_tap(void (*tap)(void *ctx, uint32_t medium_offset, const uint8_t *bytes, uint32_t len), void *ctx)
{
    g_drive_tap = tap;
    g_drive_tap_ctx = ctx;
}

/* R0521 (ADR-0069 D3): the process-wide track-write tap (am_drive.h) */
static void (*g_track_tap)(void *ctx, uint16_t word, uint16_t value);
static void *g_track_tap_ctx;

void am_drive_set_track_tap(void (*tap)(void *ctx, uint16_t word, uint16_t value), void *ctx)
{
    g_track_tap = tap;
    g_track_tap_ctx = ctx;
}

#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D6.3; spec 8.3, 9.2) - THE UNIT TAPS, process-wide like the
 * two above. A unit tap receives every drive's events with the drive's own
 * `unit`; the unit-less taps keep receiving DF0's (unit 0's) only. The two
 * helpers are the ONE call site of each pair, in the places the unit-less
 * calls stand in the default build (tests/check_hash_coverage.sh (4)).
 */
static void (*g_drive_tap_unit)(void *ctx, unsigned unit, uint32_t medium_offset, const uint8_t *bytes, uint32_t len);
static void *g_drive_tap_unit_ctx;
static void (*g_track_tap_unit)(void *ctx, unsigned unit, uint16_t word, uint16_t value);
static void *g_track_tap_unit_ctx;

void am_drive_set_write_tap_unit(void (*tap)(void *ctx, unsigned unit, uint32_t medium_offset, const uint8_t *bytes, uint32_t len), void *ctx)
{
    g_drive_tap_unit = tap;
    g_drive_tap_unit_ctx = ctx;
}

void am_drive_set_track_tap_unit(void (*tap)(void *ctx, unsigned unit, uint16_t word, uint16_t value), void *ctx)
{
    g_track_tap_unit = tap;
    g_track_tap_unit_ctx = ctx;
}

static void sector_taps(const am_drive_t *drive, uint32_t offset, const uint8_t *bytes)
{
    if (g_drive_tap != NULL && drive->unit == 0u) {
        g_drive_tap(g_drive_tap_ctx, offset, bytes, 512u);
    }
    if (g_drive_tap_unit != NULL) {
        g_drive_tap_unit(g_drive_tap_unit_ctx, (unsigned)drive->unit, offset, bytes, 512u);
    }
}

static void track_taps(const am_drive_t *drive, uint16_t value)
{
    if (g_track_tap != NULL && drive->unit == 0u) {
        g_track_tap(g_track_tap_ctx, drive->word, value);   /* R0521 (ADR-0069 D3) */
    }
    if (g_track_tap_unit != NULL) {
        g_track_tap_unit(g_track_tap_unit_ctx, (unsigned)drive->unit, drive->word, value);   /* R0570 (ADR-0091 D6.3) */
    }
}

/* A unit's own pins, in CIA-B PRB's positions: PB0-PB2, PB7 and its select (DF0: $8F, unchanged; DF1-DF3: $97/$A7/$C7). */
static uint8_t unit_pin_mask(const am_drive_t *drive)
{
    return (uint8_t)(((unsigned)AM_DRIVE_PIN_MASK & ~(unsigned)AM_DRIVE_PIN_SEL0) | (unsigned)drive->sel_pin);
}
#endif

static int decode_sector(am_drive_t *drive, uint32_t sync, int *out_valid)
{
    uint32_t info;
    uint32_t hck;
    uint32_t dck;
    uint32_t stored_hck;
    uint32_t stored_dck;
    uint32_t j;
    uint8_t sector;
    uint8_t *dst;
    int changed = 0;

    *out_valid = 0;

    info = long_at(drive, sync + 2u, sync + 4u);
    sector = (uint8_t)((info >> 8) & 0xFFu);
    if (((info >> 24) & 0xFFu) != 0xFFu
            || ((info >> 16) & 0xFFu) != (uint32_t)(2u * drive->trk_cyl + drive->trk_side)
            || sector >= AM_DRIVE_SECTORS) {
        return 0;
    }

    hck = 0u;
    for (j = 0u; j < 10u; j++) {
        hck ^= half_at(drive, sync + 2u + 2u * j);
    }
    stored_hck = long_at(drive, sync + 22u, sync + 24u);
    if (stored_hck != hck) {
        return 0;
    }

    dck = 0u;
    for (j = 0u; j < 256u; j++) {
        dck ^= half_at(drive, sync + 30u + 2u * j);
    }
    stored_dck = long_at(drive, sync + 26u, sync + 28u);
    if (stored_dck != dck) {
        return 0;
    }

    *out_valid = 1;
    dst = &drive->medium->bytes[medium_offset(drive->trk_cyl, drive->trk_side, sector)];
    for (j = 0u; j < 128u; j++) {
        uint32_t value = long_at(drive, sync + 30u + 2u * j, sync + 286u + 2u * j);
        uint8_t bytes[4];
        unsigned k;

        bytes[0] = (uint8_t)(value >> 24);
        bytes[1] = (uint8_t)(value >> 16);
        bytes[2] = (uint8_t)(value >> 8);
        bytes[3] = (uint8_t)value;
        for (k = 0u; k < 4u; k++) {
            if (dst[4u * j + k] != bytes[k]) {
                dst[4u * j + k] = bytes[k];
                changed = 1;
            }
        }
    }
#ifdef AM_EXT_DRIVES
    if (changed) {
        sector_taps(drive, medium_offset(drive->trk_cyl, drive->trk_side, sector), dst);   /* R0570 (ADR-0091 D6.3) */
    }
#else
    if (changed && g_drive_tap != NULL) {
        g_drive_tap(g_drive_tap_ctx, medium_offset(drive->trk_cyl, drive->trk_side, sector), dst, 512u);
    }
#endif
    return changed;
}

/*
 * DECODE THE CLOSED RUN INTO THE MEDIUM (D5.2, D5.3).
 *
 * It runs on the BUFFER'S identity, `trk_cyl`/`trk_side`, and never on
 * the head's current position: a guest that writes a track and steps
 * away before the run ends still has its words applied to the track it
 * wrote.
 *
 * THE SCAN IS CYCLIC, so a sector spanning the track's last word and its
 * first is found (attempt 3's A3-C2). A sync PAIR is required, and a
 * pair preceded by a third sync word is skipped, so a longer run of
 * sync words yields one candidate rather than two overlapping ones.
 */
static void decode_run(am_drive_t *drive)
{
    uint32_t len = (uint32_t)drive->trk_len;
    uint32_t i;

    drive->trk_dirty = 0u;
    if (drive->medium == NULL || drive->wspan_len == 0u) {
        return;
    }
    for (i = 0u; i < len; i++) {
        int valid = 0;

        if (word_at(drive, i) != (uint16_t)AM_DRIVE_SYNC_WORD
                || word_at(drive, i + 1u) != (uint16_t)AM_DRIVE_SYNC_WORD) {
            continue;
        }
        if (word_at(drive, i + len - 1u) == (uint16_t)AM_DRIVE_SYNC_WORD) {
            continue;
        }
        if (!span_inside_run(drive, i, SECTOR_DECODE_WORDS)) {
            continue;   /* not wholly written by this run: neither applied nor counted */
        }
        if (decode_sector(drive, i, &valid) != 0) {
            /* D1.1/D5.3: the counter moves only when a byte really
             * changes, so a guest rewriting identical content leaves
             * R0463's mark alone. */
            if (drive->medium->generation < 0xFFFFFFFFu) {
                drive->medium->generation++;
            }
        }
        if (!valid && drive->bad_sectors < 0xFFFFFFFFu) {
            drive->bad_sectors++;   /* C-DM8, disclosed */
        }
    }
}

/*
 * A RUN ENDS (D5.2), and every end decodes. The list of what ends one is
 * the ADR's: a boundary that presents nothing while the controller still
 * reports writing, "not writing" at a boundary, SEL0* going high, the
 * motor going off, eject, the three reset entries, and any
 * re-synthesis. That breadth is the point - it is what makes
 * writes-quiet impossible to leave false with nothing armed
 * (alternative E).
 */
static void end_run(am_drive_t *drive)
{
    if (drive->recording == 0u) {
        return;
    }
    drive->recording = 0u;
    decode_run(drive);
    drive->wspan_len = 0u;
}

/* ------------------------------------------------------------------ *
 * THE WORD BOUNDARY (D4.1)
 * ------------------------------------------------------------------ */

/*
 * FOUR FALLIBLE OPERATIONS, all of them chipset boundary entries, and
 * each status is returned as it stands rather than swallowed:
 * am_chipset_disk_write_state, then either am_chipset_disk_output or
 * am_chipset_disk_input, then am_chipset_disk_index. All four fail only
 * on a NULL or uninitialized chipset, which enter_one_cck has already
 * ticked successfully - so on a composed machine none of them can fail,
 * and the propagation exists for the bench caller that passes a bare
 * chipset.
 */
#ifdef AM_EXT_DRIVES
/* R0570 (ADR-0091 D5.2): `deliver` 0 suppresses the read word and the index, nothing else */
static am_status_t word_boundary(am_drive_t *drive, struct am_chipset *chipset,
                                 uint64_t now, int deliver)
#else
static am_status_t word_boundary(am_drive_t *drive, struct am_chipset *chipset,
                                 uint64_t now)
#endif
{
    am_status_t status;
    int writing = 0;
    int pending = 0;
    int present = 0;
    uint16_t out_word = 0u;

    if (drive->trk_valid == 0u
            || drive->trk_cyl != drive->cyl
            || drive->trk_side != drive->side) {
        end_run(drive);          /* D5.2: decode BEFORE any re-synthesis */
        synth_track(drive);
    }

    status = am_chipset_disk_write_state(chipset, &writing, &pending);
    if (status != AM_OK) {
        return status;
    }

    if (writing) {
        /*
         * THE WRITE BRANCH. The controller owns the clock and DSKBLK
         * (ADR-0031 A1); the drive only STORES, and only here - selected,
         * spinning and loaded. A write armed with DF0 deselected, stopped,
         * empty or ejected mid-write still completes, and its words are
         * simply not recorded anywhere.
         */
        status = am_chipset_disk_output(chipset, &out_word, &present);
        if (status != AM_OK) {
            return status;
        }
        if (present) {
            drive->trk[drive->word] = out_word;
#ifdef AM_EXT_DRIVES
            track_taps(drive, out_word);   /* R0570 (ADR-0091 D6.3): DF0's to the unit-less tap, every unit's to the unit tap */
#else
            if (g_track_tap != NULL) {
                g_track_tap(g_track_tap_ctx, drive->word, out_word);   /* R0521 (ADR-0069 D3) */
            }
#endif
            drive->trk_dirty = 1u;
            if (drive->recording == 0u) {
                drive->recording = 1u;
                drive->wspan_first = drive->word;
                drive->wspan_len = 1u;
            } else if (drive->wspan_len < drive->trk_len) {
                drive->wspan_len++;      /* saturates at one revolution (D5.1) */
            }
            drive->wspan_last = drive->word;
            drive->last_write_cck = now;
        } else {
            /*
             * NOTHING PRESENTED WHILE THE GATE IS ON: a C-F2 gap, a shut
             * DMACON gate, or the boundaries after a re-arm before its new
             * start - usual, not rare (A1 item 6). The run ends, so the
             * words already written reach the medium at once instead of
             * waiting for the transfer to finish.
             *
             * THE POSITIONS PASSED OVER KEEP THEIR OLD CONTENT, which is a
             * disclosure rather than a claim about a real drive: no source
             * says what a drive records while its write gate is on and no
             * data arrives.
             */
            end_run(drive);
        }
    } else {
        /*
         * THE READ BRANCH, and NO READ CALL IS EVER MADE WHILE THE
         * CONTROLLER WRITES (attempt 2's C-5): a writing head delivers no
         * read data. node01AA: "A selected drive will put out read data on
         * this line."
         */
        end_run(drive);
#ifdef AM_EXT_DRIVES
        if (deliver) {   /* R0570 (ADR-0091 D5.2): the lowest-numbered serving drive alone delivers */
            status = am_chipset_disk_input(chipset, drive->trk[drive->word]);
            if (status != AM_OK) {
                return status;
            }
        }
#else
        status = am_chipset_disk_input(chipset, drive->trk[drive->word]);
        if (status != AM_OK) {
            return status;
        }
#endif
    }

#ifdef AM_EXT_DRIVES
    if (!deliver) {
        return AM_OK;   /* R0570 (ADR-0091 D5.2): nor its index pulse - the one delivery left below */
    }
#endif
    if (drive->word == 0u) {
        /*
         * THE INDEX (I-DM4): word 0 is the start of the gap, and the pulse
         * happens only in the state this whole block requires - selected,
         * motor on, diskette present. node01AA reads "once for each
         * revolution of its motor", which would pulse with no disk; the
         * index needs the disk, and that reading is the interpretation.
         *
         * CIA-B's PORTS/EXTER block inside am_chipset_tick has ALREADY RUN
         * this colour clock, so EXTER is seen ONE CCK LATER. Disclosed.
         */
        status = am_chipset_disk_index(chipset);
        if (status != AM_OK) {
            return status;
        }
    }
    return AM_OK;
}

/* ------------------------------------------------------------------ *
 * THE ENTRIES
 * ------------------------------------------------------------------ */

am_status_t am_drive_init(am_drive_t *drive)
{
    if (drive == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(drive, 0, sizeof(*drive));
    /*
     * POWER-UP (D3.2). The change latch is SET - node01AA: the latch "is
     * set when the drive is first powered on, or whenever there is no
     * diskette in the drive" - the head is at cylinder 0 (C-DM6), the
     * motor is off, and there is no diskette: a medium is inserted AFTER
     * am_machine_init, never before.
     *
     * `prev_pins` is the RESET PIN LEVEL, not zero: a reset CIA-B has
     * DDRB = 0 (node0153), so all five lines read their pull-ups. Seeding
     * zero instead would make the drive's first tick see five falling
     * edges that never happened.
     *
     * `trk_len` is the PAL figure, the reference machine's
     * (am_machine_init's own profile). am_bus_drive_attach replaces it
     * with the composed machine's.
     */
    drive->chng = 1u;
    drive->prev_pins = (uint8_t)AM_DRIVE_PINS_AT_RESET;
    drive->trk_len = (uint16_t)AM_DRIVE_TRACK_WORDS_PAL;
#ifdef AM_EXT_DRIVES
    drive->sel_pin = (uint8_t)AM_DRIVE_PIN_SEL0;   /* R0570 (ADR-0091 D4.2): DF0, unit 0, the internal drive */
    drive->external = 0u;
    drive->unit = 0u;
#endif
    /*
     * DISARMED, and it must be written EXPLICITLY (R0467, I-1): the
     * memset above makes every field zero, and zero is a perfectly good
     * colour clock. UINT64_MAX is the sentinel precisely because
     * zero-initialisation cannot produce it, so a drive that reached the
     * bus without this line would arm at master clock 0 with its motor
     * off. `rot_hold` is left at the memset's zero: the first boundary
     * after a motor-on falls on the motor-on tick itself.
     */
    drive->next_boundary_cck = UINT64_MAX;
    return AM_OK;
}

#ifdef AM_EXT_DRIVES
am_status_t am_drive_init_unit(am_drive_t *drive, unsigned unit)
{
    am_status_t status;

    if (drive == NULL || unit > 3u) {
        return AM_ERROR_INVALID_ARGUMENT;   /* refused before the drive is touched */
    }
    status = am_drive_init(drive);
    if (status != AM_OK) {
        return status;
    }
    if (unit != 0u) {
        /* R0570 (ADR-0091 D4.2, spec 3.2): DF(unit) on SEL(unit)*, PB(3 + unit) - node0117/Table 8-5 - an external drive,
         * its pins at their reset level ($87 | its select): a reset CIA-B has DDRB = 0, every line at its pull-up (node0153) */
        drive->sel_pin = (uint8_t)(AM_DRIVE_PIN_SEL0 << unit);
        drive->external = 1u;
        drive->unit = (uint8_t)unit;
        drive->prev_pins = unit_pin_mask(drive);
    }
    return AM_OK;
}
#endif

am_status_t am_drive_reset(am_drive_t *drive)
{
    if (drive == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * am_machine_reset: THE POWER-UP POSTURE, except that the diskette
     * stays in the drive (D1.6 - a reset does not eject) and the track
     * length stays the machine's. (R0521, ADR-0069 D4: so does its
     * identity, `medium_id`, which this entry does not touch.)
     *
     * A DIRTY TRACK IS DECODED FIRST, so a reset in the middle of a write
     * loses nothing the guest had already put on the disk.
     *
     * `last_write_cck` GOES TO ZERO here and is KEPT by the RESET
     * instruction, and the asymmetry is the clock's: am_timing_reset
     * rewinds machine time, so a kept stamp would lie in the future.
     */
    end_run(drive);
    drive->chng = 1u;
    drive->motor = 0u;
    drive->cyl = 0u;
    drive->side = 0u;
#ifdef AM_EXT_DRIVES
    drive->prev_pins = unit_pin_mask(drive);   /* R0570: the unit's reset level ($8F for DF0, unchanged) */
#else
    drive->prev_pins = (uint8_t)AM_DRIVE_PINS_AT_RESET;
#endif
    drive->rot_hold = 0u;
    drive->word = 0u;
    drive->trk_valid = 0u;
    drive->trk_dirty = 0u;
    drive->trk_cyl = 0u;
    drive->trk_side = 0u;
    drive->wspan_first = 0u;
    drive->wspan_len = 0u;
    drive->wspan_last = 0u;
    drive->recording = 0u;
    drive->last_write_cck = 0u;
    drive->bad_sectors = 0u;
    /*
     * DISARMED with the motor (I-1). am_machine_reset restores the whole
     * power-up posture - `prev_pins` to $8F included - in the same call
     * that rewinds the master clock, which is why this entry needs no
     * event and no `now`: the armed-at-an-old-CCK hazard cannot arise.
     */
    drive->next_boundary_cck = UINT64_MAX;
    return AM_OK;
}

am_status_t am_drive_dresb(am_drive_t *drive, uint64_t now)
{
    if (drive == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * THE RESET INSTRUCTION (DRESB-), and ONLY THE MOTOR GOES OFF:
     * "External disk drives should respond to DRESB- by shutting off
     * their motor flip-flops" (node01AA), "All drive motors turn off
     * after system reset" (Table 8-5). The change latch, the head, the
     * rotation position, the stamp and the bad-sector count are KEPT -
     * a reset moves no head and ejects no diskette (R0521, ADR-0069 D4:
     * nor the diskette's identity, `medium_id`).
     *
     * THE PINS ARE KEPT TOO, deliberately: CIA-B's own reset makes DDRB 0,
     * so SEL0* reads high at the next tick. If it was low that is a
     * genuine rising edge, which ends the run - and the run was already
     * decoded here, so the second decode finds nothing and does nothing.
     * Seeding the reset level instead would SUPPRESS that edge.
     *
     * C-DM14, DISCLOSED: the sources say a drive also write-protects
     * itself at reset. The model has no such inhibit, and a write armed
     * after RESET is stored.
     */
    end_run(drive);
    /*
     * THE PHASE IS CAPTURED AND THE SCHEDULE DISARMED (R0467). D3.2's
     * "the rotation is kept" becomes "the phase is kept", which is the
     * same physical statement about a stopped disk: the surface does not
     * rewind when the motor stops, so the grid must resume where it left
     * off. THIS IS WHY THE ENTRY TAKES THE CLOCK (A1.2 item 7) - the
     * capture is next_boundary_cck - (now + 1), and `now + 1` is the
     * colour clock at which the per-CCK model's drive would first have
     * seen the reset. The difference is in 0..111 by I-2, so the uint8_t
     * cannot truncate.
     *
     * GUARDED ON THE MOTOR, because with it already off the schedule is
     * already disarmed and the subtraction would compute
     * UINT64_MAX - (now + 1) and truncate that into `rot_hold`.
     */
    if (drive->motor != 0u) {
        drive->rot_hold = (uint8_t)(drive->next_boundary_cck - (now + 1u));
        drive->next_boundary_cck = UINT64_MAX;
    }
    drive->motor = 0u;
    return AM_OK;
}

am_status_t am_drive_flush(am_drive_t *drive)
{
    if (drive == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    end_run(drive);   /* a machine shut down with a pending track loses nothing */
    return AM_OK;
}

am_status_t am_drive_pins_event(am_drive_t *drive, struct am_chipset *chipset,
                                uint64_t now)
{
    uint8_t pins;
    uint8_t prev;
    int sel0_now;
    int sel0_prev;
    int motor_was_on;

    if (drive == NULL || chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (drive->trk_len != (uint16_t)AM_DRIVE_TRACK_WORDS_PAL
            && drive->trk_len != (uint16_t)AM_DRIVE_TRACK_WORDS_NTSC) {
        /*
         * The one field whose zero value cannot survive am_drive_init, so
         * it is what "this drive was never initialized" means here. Stated
         * rather than defaulted: a drive silently given a PAL track on a
         * NTSC machine would drop one word per revolution for ever.
         */
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * THE PINS, SAMPLED AT THE EVENT (D3.3 as A1.2 item 4 replaces it) -
     * the same named chipset query as before, called at each discrete
     * event that can move the pins instead of on every colour clock.
     *
     * NO EDGE CAN BE LOST, and the argument is now a CLOSURE rather than
     * a timing one. PB0-PB3 move only through a CIA-B PRB write, a CIA-B
     * DDRB write and the CIA reset at a RESET instruction: `prb` and
     * `ddrb` are written only inside am_cia.c, `port_b_input` is the
     * constant $FF with no setter, am_cia_write has one caller in src/
     * and am_cia_reset one enclosing function, and PBON reaches only PB6
     * and PB7 (node0135: "PB6 for timer A and PB7 for timer B. This
     * function overrides the DDRB control bit").
     * tests/check_drive_event_closure.sh guards every clause of that,
     * because a future second writer of `prb` would be silent, plausible
     * and wrong.
     *
     * THE ESYNC ARGUMENT IS RETIRED, NOT CONTRADICTED. D3.3 used to argue
     * that no step pulse is missed because a CIA write is an ESYNC cycle
     * of at least 5 CCK (ADR-0024 D2), so two edges cannot fall inside
     * one colour clock. That was true and remains true; under this rule
     * it is simply no longer load-bearing, because each event is seen ON
     * ITS OWN, IN ORDER, however close together the events fall.
     */
    pins = am_chipset_disk_drive_pins(chipset);
    prev = drive->prev_pins;
#ifdef AM_EXT_DRIVES
    sel0_now = ((pins & drive->sel_pin) == 0u);   /* R0570 (ADR-0091 D4.2): the drive's OWN select */
    sel0_prev = ((prev & drive->sel_pin) == 0u);
#else
    sel0_now = ((pins & AM_DRIVE_PIN_SEL0) == 0u);
    sel0_prev = ((prev & AM_DRIVE_PIN_SEL0) == 0u);
#endif
    motor_was_on = (drive->motor != 0u);

    /*
     * THE MOTOR LATCH takes MTRXD* AT SEL0*'s FALLING EDGE, and nowhere
     * else: "Each drive will latch the motor signal at the time its
     * select signal turns on ... The drive will 'remember' the state of
     * its motor when it is not selected" (Table 8-5). node01AA describes
     * the same D flip-flop, clocked by "the off-to-on (high-to-low)
     * transition of its SELxB- signal".
     *
     * C-DM11: when SEL0* and PB7 change in the SAME PRB write, the latch
     * takes the value AFTER the write - which is what judging the event
     * on the levels it produced gives for free, exactly as sampling once
     * after the write did.
     *
     * [R0584 (ADR-0061 Amendment A4, RATIFIED 2026-12-10, his Q1 "a: ratifico
     * A4 (Recommended)"; C-DM11'): C-DM11 is AMENDED, not withdrawn. At SEL0*'s
     * falling edge the latch takes the motor ON if MTR* (PB7) was LOW in the
     * pin state of the PREVIOUS event OR is LOW in the new one, and OFF only if
     * HIGH in both; "previous" means the previous event's pin level, `prev`
     * below (the level the last am_drive_pins_event left: a PRB or DDRB write,
     * the CIA reset). The one case that changes is the select write that raises
     * MTR* after it was low (Crazy Cars II's $7F then $F3); "high before, low
     * after" and the standard motor-on and motor-off sequences latch as before.
     * CONV-DT1's "PB7 may NOT be taken from prev_pins" (next paragraph) is
     * about the CURRENT level of PB7, still read live from `pins`; the OR adds
     * a second reading, of the stored level it had at the previous event (A4.3 (b)).]
     *
     * PB7 IS READ LIVE HERE, from `pins`, and this is the one asymmetry
     * in the model (CONV-DT1). SEL0* and the other PB0-PB3 lines may be
     * taken from `prev_pins` between events, because the closure above
     * makes `prev_pins` their live level; PB7 may NOT, because PBON can
     * move it with no event at all. This is the only place PB7 is
     * consumed, and it is consumed at a SEL0* falling edge - which is
     * always one of the three events, where the live level is here.
     */
    if (!sel0_prev && sel0_now) {
        drive->motor = (uint8_t)((((pins & AM_DRIVE_PIN_MOTOR) == 0u) || ((prev & AM_DRIVE_PIN_MOTOR) == 0u)) ? 1u : 0u);
    }

    /*
     * A STEP ON PB0's FALLING EDGE WHILE SELECTED (C-DM3). Table 8-5:
     * "This signal must always be used as a quick pulse (high,
     * momentarily low, then high)". C-DM13: SEL0* and PB0 falling in one
     * write step the drive, because the step is judged on the pins after
     * the write exactly as the motor latch is.
     */
    if (sel0_now && (prev & AM_DRIVE_PIN_STEP) != 0u
            && (pins & AM_DRIVE_PIN_STEP) == 0u) {
        if ((pins & AM_DRIVE_PIN_DIREC) == 0u) {
            /* "Zero implies seek towards the center spindle" (Table 8-5).
             * C-DM2 clamps at 79: no source says what a drive does when
             * asked to step past its last cylinder. */
            if (drive->cyl < (uint8_t)AM_DRIVE_CYL_MAX) {
                drive->cyl++;
            }
        } else if (drive->cyl > 0u) {
            /* "Software must not attempt to step outwards when this
             * signal is active ... All new drives must refuse to step
             * outward in this condition" (Table 8-5) - so the step is
             * REFUSED at cylinder 0 rather than wrapped or clamped
             * silently. */
            drive->cyl--;
        }
        /*
         * I-DM1: the step RESETS THE CHANGE LATCH when a diskette is
         * present - "It remains low until a disk is inserted AND a step
         * pulse is received" (Table 8-5) - and a step REFUSED at cylinder
         * 0 still counts, because Table 8-5 says "a step pulse" and it is
         * the section that defines CHNG* itself. node0110's "when drive
         * is selected and the head stepped" leans the other way; the
         * disagreement is the interpretation, and it carries a hardware
         * trigger.
         */
        if (drive->medium != NULL) {
            drive->chng = 0u;
        }
    }

    /* "The system drives this signal to all disk drives -- low for side
     * 1, high for side 0" (node01AA). This assumes PB2 reaches SIDEB*
     * without inversion, which is a Register row. */
    drive->side = (uint8_t)(((pins & AM_DRIVE_PIN_SIDE) == 0u) ? 1u : 0u);
#ifdef AM_EXT_DRIVES
    drive->prev_pins = (uint8_t)(pins & unit_pin_mask(drive));   /* R0570: DF0's $8F unchanged */
#else
    drive->prev_pins = (uint8_t)(pins & AM_DRIVE_PIN_MASK);
#endif

    /* D5.2's two pin-driven run ends. Both are real events on the wire:
     * a deselected drive stops recording what the bus presents, and a
     * stopped motor writes nothing further. */
    if (sel0_prev && !sel0_now) {
        end_run(drive);
    }
    if (motor_was_on && drive->motor == 0u) {
        end_run(drive);
    }

    /*
     * THE SCHEDULE (A1.2 item 5), with t = now + 1 - the colour clock at
     * which the per-CCK model's drive would first have seen this event.
     * `t` is the right anchor because the write lands AFTER
     * am_bus_cpu_cycle has elapsed the whole ESYNC duration, so
     * enter_one_cck has ALREADY COMPLETED for colour clock `now`; and at
     * the RESET clause the next enter_one_cck is likewise at now + 1.
     *
     * ONLY THE TWO MOTOR TRANSITIONS MOVE IT. A SEL0* fall with the motor
     * already on and PB7 still low re-takes the same value and rotation
     * never stopped, so the schedule is left alone - which is what keeps
     * the word grid exact across a deselect and reselect.
     *
     * WHY THIS IS EXACT. Under the per-CCK model a boundary fell at the
     * tick whose entry phase was 0, so with a phase r frozen at motor-on
     * tick m the first boundary was at m + ((112 - r) mod 112); that is
     * precisely m + rot_hold, because rot_hold is re-derived at each
     * disarm as next_boundary_cck - t and is therefore already the
     * remaining distance to the next boundary. A boundary due at t is
     * also correctly SUPPRESSED when this event stops the motor, because
     * the disarm below happens before that enter_one_cck runs.
     */
    if (!motor_was_on && drive->motor != 0u) {
        drive->next_boundary_cck = (now + 1u) + (uint64_t)drive->rot_hold;
    } else if (motor_was_on && drive->motor == 0u) {
        drive->rot_hold = (uint8_t)(drive->next_boundary_cck - (now + 1u));
        drive->next_boundary_cck = UINT64_MAX;
    }
    return AM_OK;
}

#ifdef AM_EXT_DRIVES
am_status_t am_drive_word_boundary(am_drive_t *drive, struct am_chipset *chipset,
                                   uint64_t now)
{
    return am_drive_word_boundary_ex(drive, chipset, now, 1, -1);   /* R0570 (ADR-0091 D5.2, spec 4.4) */
}

am_status_t am_drive_word_boundary_ex(am_drive_t *drive, struct am_chipset *chipset,
                                      uint64_t now, int deliver, int live_sel)
#else
am_status_t am_drive_word_boundary(am_drive_t *drive, struct am_chipset *chipset,
                                   uint64_t now)
#endif
{
    if (drive == NULL || chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (drive->trk_len != (uint16_t)AM_DRIVE_TRACK_WORDS_PAL
            && drive->trk_len != (uint16_t)AM_DRIVE_TRACK_WORDS_NTSC) {
        return AM_ERROR_NOT_INITIALIZED;   /* never initialized - as above */
    }
    /*
     * I-1 ENFORCED (Gate 2, condition C3), and this guard is the reason
     * the invariant is a property of the code rather than a promise.
     * UINT64_MAX is a sentinel zero-initialisation cannot produce, so a
     * zero-filled drive that reached the bus without am_drive_init would
     * hold 0 here with its motor off and match the compare at master
     * clock 0 - a disk spinning with its motor off, silently and for
     * ever. The per-CCK model failed loudly on every tick; this refuses
     * just as loudly, and the bus does not discard the status.
     */
    if (drive->motor == 0u) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * The contract is checkable, so it is checked rather than assumed
     * (§7.2): this entry may be called only at the clock it named.
     */
    if (now != drive->next_boundary_cck) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    /*
     * THE WORK IS GATED, THE ROTATION IS NOT - I-DM5, exactly as the
     * per-CCK tick's own `if` was: a deselected, stopped or empty drive
     * delivers no words, so a read armed on one waits, but the disk keeps
     * turning ("The drive will 'remember' the state of its motor when it
     * is not selected", Table 8-5).
     *
     * SEL0* COMES FROM `prev_pins` (CONV-DT1), which is exact rather than
     * a shortcut: by the closure argument no path can move PB0-PB3
     * without raising an event, so between two events `prev_pins` IS the
     * live level of those four pins. No PB7 is read here.
     */
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D4.6, his D-PBON (b); spec 5.5b.2): DF3's select read
     * LIVE by the bus. Deselected at its own boundary (a SEL3* rise made by
     * timer A, which is not a drive event by convention), the written run
     * ends HERE, first, as a select rise ends it in the pins event - so a
     * deselect and reselect inside one write make two runs, never one run
     * with an unwritten gap that decode_run would treat as written. The gate
     * is the default build's below with the drive's own select (CONV-DT1 as
     * amended: PB0-PB5 from prev_pins) or the bus's live one, and the
     * delivery decision of the bus (D5).
     */
    if (live_sel == 0) {
        end_run(drive);
    }
    if (((live_sel < 0) ? ((drive->prev_pins & drive->sel_pin) == 0u) : (live_sel != 0))
            && drive->medium != NULL) {
        am_status_t status = word_boundary(drive, chipset, now, deliver);

        if (status != AM_OK) {
            return status;   /* the schedule is not advanced on a failure, as below */
        }
    }
#else
    if ((drive->prev_pins & AM_DRIVE_PIN_SEL0) == 0u && drive->medium != NULL) {
        am_status_t status = word_boundary(drive, chipset, now);

        if (status != AM_OK) {
            /*
             * The schedule is NOT advanced on a failure, which is what
             * the per-CCK model did too: it returned before its own
             * rotation step, so a faulting boundary left the position
             * exactly where it was.
             */
            return status;
        }
    }
#endif

    /*
     * AFTER the work, never before: the store, the read and the index all
     * refer to the word THIS boundary delivers. This is the one
     * observable difference from the per-CCK model - `word` now changes
     * 111 colour clocks earlier - and every DELIVERED VALUE is identical.
     */
    drive->word = (uint16_t)((drive->word + 1u) % drive->trk_len);
    drive->next_boundary_cck += (uint64_t)AM_DRIVE_WORD_CCK;
    return AM_OK;
}

uint8_t am_drive_sense_bits(const am_drive_t *drive)
{
    uint8_t value = (uint8_t)AM_DRIVE_SENSE_MASK;   /* every line undriven */

    if (drive == NULL) {
        return value;
    }
    /* CHNG* (PA2), Table 8-5: low while the change latch is set. */
    if (drive->chng != 0u) {
        value = (uint8_t)(value & (uint8_t)~(uint8_t)AM_DRIVE_SENSE_CHNG);
    }
    /* TK0* (PA4): "The drive will pull this line low when the disk heads
     * are positioned over track zero" (Table 8-5). C-DK1 RETIRED - the
     * model has a head now. */
    if (drive->cyl == 0u) {
        value = (uint8_t)(value & (uint8_t)~(uint8_t)AM_DRIVE_SENSE_TK0);
    }
    /* RDY* (PA5): "If motor on, indicates disk installed and up to
     * speed" (node0110 pin 1). Spin-up is instant (C-DM5). With the
     * motor OFF the line is the identification channel this model does
     * not have - C-DK2, extended to cover the with-diskette case too. */
    if (drive->motor != 0u && drive->medium != NULL) {
        value = (uint8_t)(value & (uint8_t)~(uint8_t)AM_DRIVE_SENSE_RDY);
    }
#ifdef AM_EXT_DRIVES
    /* R0570 (ADR-0091 D4.3 [INF]; spec 4.3): an external Amiga-standard drive answers the identification with its motor
     * latch OFF - $FFFF FFFF after node0111's inversion ("The serial input data is active low and must therefore be
     * inverted"), i.e. RDY* low on all 32 iterations of node01AB's sequence, whatever the shift position. DF0: C-DK2. */
    if (drive->external != 0u && drive->motor == 0u) {
        value = (uint8_t)(value & (uint8_t)~(uint8_t)AM_DRIVE_SENSE_RDY);
    }
#endif
    /* WPRO* (PA3) stays high: the medium is writable (ADR-0059 D5), and
     * the "write-protect flip-flops" the reset nodes describe are an
     * internal inhibit rather than this line (I-DM2). */
    return value;
}

am_status_t am_drive_set_video_standard(am_drive_t *drive,
                                        am_timing_standard_t standard)
{
    if (drive == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (standard == AM_TIMING_STANDARD_PAL) {
        drive->trk_len = (uint16_t)AM_DRIVE_TRACK_WORDS_PAL;
        return AM_OK;
    }
    if (standard == AM_TIMING_STANDARD_NTSC) {
        drive->trk_len = (uint16_t)AM_DRIVE_TRACK_WORDS_NTSC;
        return AM_OK;
    }
    /* Validated as am_bus_cpu_cycle validates its class: a value outside
     * the enumeration is rejected, never defaulted or clamped. */
    return AM_ERROR_INVALID_ARGUMENT;
}

am_status_t am_drive_insert(am_drive_t *drive, am_disk_medium_t *medium)
{
    if (drive == NULL || medium == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * REFUSED OVER A PRESENT MEDIUM (D6): a swap is always eject -> load
     * -> insert, so that the outgoing diskette's pending track is decoded
     * into the image the caller is about to write back.
     */
    if (drive->medium != NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    drive->medium = medium;
    drive->trk_valid = 0u;   /* invalidate only; synthesis is a boundary's */
    /* R0521 (ADR-0069 D4): the medium's identity, FNV-1a 64 over its bytes
     * (the barrier's house hash: offset basis 0xcbf29ce484222325, prime
     * 0x100000001b3 - the same function as am_line_fnv1a64, written here
     * because the drive sits below the machine layer). */
    {
        uint64_t h = 0xcbf29ce484222325ull;
        uint32_t i;
        for (i = 0u; i < (uint32_t)AM_DISK_MEDIUM_BYTES; i++) {
            h ^= medium->bytes[i];
            h *= 0x100000001b3ull;
        }
        drive->medium_id = h;
    }
    /* `chng` STAYS SET until a step: "It remains low until a disk is
     * inserted AND a step pulse is received" (Table 8-5). */
    return AM_OK;
}

am_status_t am_drive_eject(am_drive_t *drive)
{
    if (drive == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (drive->medium == NULL) {
        return AM_OK;        /* ejecting nothing is not an error */
    }
    end_run(drive);          /* decode into the diskette being removed */
    drive->medium = NULL;
    drive->medium_id = 0u;   /* R0521 (ADR-0069 D4) */
    drive->chng = 1u;        /* "goes low whenever a disk is removed" */
    drive->trk_valid = 0u;
    /* `last_write_cck` is KEPT, so a caller writing back an ejected image
     * can still see when the guest last wrote (D5.4). */
    return AM_OK;
}

#ifdef AM_EXT_DRIVES
/* R0572 (ADR-0091 A1.1; spec 6.2): the light's read - the motor latch (am_drive.h motor) and the kept stamp, nothing written */
am_status_t am_drive_light(const am_drive_t *drive, uint8_t *out_motor, uint64_t *out_last_write_cck)
{
    if (drive == NULL || out_motor == NULL || out_last_write_cck == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_motor = (uint8_t)(drive->motor != 0u);
    *out_last_write_cck = drive->last_write_cck;
    return AM_OK;
}
#endif

am_status_t am_drive_writes_quiet(const am_drive_t *drive, int controller_pending,
                                  int *out_quiet, uint64_t *out_last_write_cck,
                                  uint32_t *out_generation)
{
    if (drive == NULL || out_quiet == NULL || out_last_write_cck == NULL
            || out_generation == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_last_write_cck = drive->last_write_cck;
    if (drive->medium == NULL) {
        /*
         * WITH NO MEDIUM (A3-C6): quiet, and `*out_generation` is 0 -
         * which carries no meaning of its own, because the caller owns
         * the ejected am_disk_medium_t and reads its generation directly.
         * The stamp is still the drive's kept field.
         */
        *out_quiet = 1;
        *out_generation = 0u;
        return AM_OK;
    }
    *out_generation = drive->medium->generation;
    /*
     * QUIET MEANS EVERY DECODABLE GUEST WRITE IS IN `bytes`: the
     * controller reports nothing pending (its own predicate - armed in
     * the write direction, or a word still presented; read words in the
     * FIFO are never pending) AND the track buffer is not dirty.
     */
    *out_quiet = (controller_pending == 0 && drive->trk_dirty == 0u) ? 1 : 0;
    return AM_OK;
}
