/*
 * am_memory.c
 *
 * R0003 established the interim 1 KB store this file carried through
 * R0354. R0355 (ADR-0016, Accepted subject to ratification) retires it:
 * am_memory_t is now the HISTORICAL ADDRESS MAP of the reference A500 -
 * a per-cycle region decode over the 24-bit space (F-M5), chip RAM and
 * System ROM as storage, and the documented device windows as named
 * placeholders whose behaviour belongs to their own future milestones.
 *
 * R0352 (ADR-0015) made the six public accessors the CPU's TIMED
 * bus-cycle path when a bus is attached; that contract is unchanged
 * here - each 16-bit cycle still obtains its grant before its own
 * transfer. R0358 activates the ratified configuration's slow-RAM
 * window ($C00000-$C7FFFF, ADR-0016 D1/D7's "when configured"
 * provision). R0356 delivered ADR-0016 Decision 3's access class: each
 * cycle now carries its window's class to the bus (chip and the
 * custom-register window ARBITRATED; ROM, CIA, placeholder devices
 * and unmapped space UNCONDITIONED), closing R0355's disclosed
 * ARBITRATED-everywhere interim.
 *
 * R0406 (ADR-0022) claims the first two of those placeholders: with a
 * chipset attached, $BFE000-$BFEFFF and $BFD000-$BFDFFF decode to the
 * two 8520 register files, and a CIA-A PRA/DDRA write re-derives this
 * memory's own ROM overlay from the chip's port A bit 0 - discharging
 * ADR-0016 Decision 5's obligation. R0406 left those two rows
 * UNCONDITIONED at 2 CCK per access "where the hardware would cost up
 * to an E period more", and recorded the gap as a live Sec 24.3
 * fidelity debt.
 *
 * R0408 (ADR-0024) REPAYS THAT DEBT. Both CIA rows carry the third
 * access class, AM_BUS_ACCESS_ESYNC: a CIA-window cycle is a VPA
 * peripheral cycle that synchronizes to the 68000's E clock, so it
 * costs 5..9 CCK by the E phase it starts at and performs its transfer
 * at the E anchor rather than at the grant. Hypothesis H-M4 is
 * DISCHARGED. The window bounds and the DEVICE region kind are
 * unchanged; only the timing column moved.
 *
 * R0409 (ADR-0025) claims FOUR MORE, taking the $DFF000 window's claimed
 * set from four addresses to EIGHT: Agnus's DMACONR $002 / DMACON $096
 * through the same two chipset entry points, and the beam pair VPOSR
 * $004 / VHPOSR $006 through a THIRD one, am_chipset_beam_read, which
 * needs the master clock as well as the chipset - hence this file's new
 * const arrow, am_memory_attach_timing. The three-clause resolution
 * invariant below is UNCHANGED: R0409 adds addresses to clause (1) and
 * clause (2), not a fourth clause.
 *
 * R0407 (ADR-0023) claims FOUR ADDRESSES of the $DFF000 placeholder -
 * Paula's INTENA/INTENAR/INTREQ/INTREQR - and with them adds a SECOND
 * resolution level to the timed path (Decision 2). R0406 shipped "the
 * ONE byte-level resolution the whole timed path shares"; that
 * invariant is deliberately superseded here, because F-II2's SET/CLR
 * protocol cannot survive byte decomposition - a word write has to
 * reach Paula whole to know whether it is setting or clearing. The
 * replacement invariant, all three clauses, is written at the decode
 * site below. The window's own row is untouched: still DEVICE, still
 * ARBITRATED by inference H-M7 - which this Release promotes from an
 * unobservable inference to the live timing class of four responding
 * registers, the correctness campaign's "one to watch".
 *
 * R0411 (ADR-0027 Decision 4a) MOVES THE REGISTER MAP OUT OF THIS FILE,
 * and it is a DECLARED refactor rather than incidental plumbing: the
 * Copper addresses its MOVE destinations by register OFFSET, so the
 * same map had to be reachable that way, and one map in two spellings
 * is the defect R0396 found in the parity rule. The map now lives
 * behind am_chipset_custom_decode; this file keeps the window, the
 * direction resolution, the byte lanes and the beam's clock
 * precondition, and delegates the rest. Seven more addresses respond
 * through it, two of them in a THIRD direction category - the STROBE
 * class, which answers reads as well as writes (F-CP12).
 *
 * R0451 (ADR-0024 Amendment A1, ratified 2026-09-11) amends two
 * statements above without rewriting them. "The six public accessors"
 * are no longer the CPU's WHOLE timed path: a SEVENTH timed entry,
 * am_memory_iack_cycle, issues the autovectored interrupt acknowledge -
 * one CPU-space word cycle, timed, with no window resolution and no
 * storage transfer. And the two CIA rows are no longer ESYNC's only
 * members: the acknowledge is an ESYNC cycle too, reached OUTSIDE the
 * window table, because its class is fixed by the cycle's VPA
 * termination and not by its address (which the table would resolve to
 * ROM, UNCONDITIONED - the wrong class). The table itself is untouched:
 * CPU space is not a window (ADR-0016 D1/D2's one-line extension).
 */
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
/* R0406 (ADR-0022 D3): the chipset header is included HERE and nowhere
 * near am_memory.h - the same Alternative E3 discipline the bus header
 * already follows. am_chipset.h brings am_cia.h with it, which is the
 * whole reason this TU can reach a register file at all. */
#include "aminds/am_chipset.h"
/* R0409 (ADR-0025 D2): this TU stores a const pointer to the clock and
 * hands it to am_chipset_beam_read, so it needs the type am_memory.h
 * only forward-declares - the same Alternative E3 split am_chipset.c
 * already uses for exactly the same reason. */
#include "aminds/am_timing.h"
#include <stddef.h>
#include <string.h>

/*
 * The normative window table - ADR-0016 Decision 1, row for row, each
 * entry commented with the source row it transcribes (AHRM Appendix D,
 * node00D3, via F-M1; conventions marked). Ordered, non-overlapping,
 * covering the full 16 MB once the UNMAPPED default is counted: the
 * resolver falls through to UNMAPPED for any address no row claims,
 * which is itself ADR-0016's H-M1 posture for node00D3's "Reserved.
 * Do not use." space and for the $BF0000-$BFCFFF range the source
 * names not at all (D1 note c).
 */
typedef enum am_memory_region_kind {
    AM_MEMORY_REGION_CHIP,     /* storage: chip[]                                */
    AM_MEMORY_REGION_ROM,      /* storage: rom[]; read-only on the timed path    */
    AM_MEMORY_REGION_SLOW,     /* storage: slow[] (R0358, the ratified config)   */
    AM_MEMORY_REGION_DEVICE,   /* named placeholder: reads $0000, writes ignored */
    AM_MEMORY_REGION_UNMAPPED  /* H-M1: reads $0000, writes ignored              */
} am_memory_region_kind_t;

typedef struct region_row {
    uint32_t base;        /* first byte address, inclusive  */
    uint32_t limit;       /* last byte address, inclusive   */
    am_memory_region_kind_t kind;
    am_bus_access_class_t cls;   /* R0356: ADR-0016 D1's timing-class column */
} region_row_t;

static const region_row_t k_window_table[] = {
    { 0x000000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED },       /* F-M1 rows 1-2: 512 KB chip repeated through $1FFFFF (ADR-0016 A1, CC-46) */
    /* [R0565 (ADR-0016 Amendment A1, RATIFIED 2026-11-22; CC-46): the
     * two lines that stood here read "$080000-$0FFFFF Extended chip:
     * deliberately undecoded on the A500 reference configuration
     * (ADR-0016 D1) -> UNMAPPED fall-through." H-M2 is re-decided for
     * $080000-$1FFFFF only: with 512 KB of chip RAM a CPU access there
     * (and an untimed storage access, A1.2 item 2) is chip RAM at
     * address AND $7FFFF - node00D3 names the range chip RAM's ("08 0000
     * - 0F FFFF 512K Extended chip RAM"; "10 0000 - 1F FFFF Reserved"),
     * both emulators repeat it, Toki's trainer runs from $0F0000. The
     * offset mask is resolve_cycle's, below; the reset overlay stays at
     * $000000-$03FFFF only (resolve_timed_cycle, H-M6; WinUAE's dissent
     * is R-CHIP-OVL).] */
    { 0x200000u, 0x9FFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: primary auto-config space (unclaimed placeholder) */
    { 0xBFD000u, 0xBFDFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ESYNC },         /* [R0584 (ADR-0016 A2): the two CIA windows REPEAT across $A00000-$BFFFFF by A13/A12 - cia_fold, applied on the fall-through of this table; the rows are unchanged] F-M1: 8520-B; full-page bound is a CONVENTION beyond the printed BFD000-BFDF00 (D1 note b); class ESYNC - H-M4 DISCHARGED, the E clock exists (R0408, ADR-0024 D1) */
    { 0xBFE000u, 0xBFEFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ESYNC },         /* F-M1: 8520-A; same bound convention (printed BFE001-BFEF01); class ESYNC, same discharge */
    { 0xC00000u, 0xC7FFFFu, AM_MEMORY_REGION_SLOW, AM_BUS_ACCESS_ARBITRATED },      /* F-M1: "Internal expansion (slow) memory (on some systems)" - CONFIGURED, per Francesco's written ratification of 2026-08-24, through ADR-0016 D1/D7's own "when configured" provision. ARBITRATED: behind Agnus even though the custom chips cannot use it. */
    /* $C80000-$D7FFFF: the rest of the slow window is NOT populated in
     * the ratified configuration -> UNMAPPED fall-through (R0358). */
    { 0xDC0000u, 0xDCFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: real time clock (absent; placeholder) */
    { 0xDF0000u, 0xDFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_ARBITRATED },     /* [R0591 (ADR-0016 A3, CC-52): the row now starts at $DF0000 - the registers REPEAT across the $DF bank by A8-A1, see custom_reg_for_cycle; was $DFF000] F-M1: custom chip registers (Custom Chipset milestone claims it); ARBITRATED by inference H-M7, NOT by F-M4 - node0005 addresses only chip/slow/ROM/fast (ADR-0016 C8) */
    { 0xE80000u, 0xE8FFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: auto-config space */
    { 0xE90000u, 0xEFFFFFu, AM_MEMORY_REGION_DEVICE, AM_BUS_ACCESS_UNCONDITIONED },  /* F-M1: secondary auto-config space */
    { 0xFC0000u, 0xFFFFFFu, AM_MEMORY_REGION_ROM, AM_BUS_ACCESS_UNCONDITIONED },     /* F-M1: 256K System ROM; class H-4's convention, settled by ADR-0016 */
};

/*
 * Resolution happens PER 16-BIT CYCLE, never per accessor call
 * (ADR-0016 U1): each cycle masks its own address to the physical
 * 24-bit bus (F-M5) and resolves it independently, so a 32-bit access
 * at $FFFFFE transfers its first word at ROM's last word and its
 * second at chip's first - the wrap a 24-bit bus performs. The
 * resolved window's extent is the array bound; the retired
 * in_range/wrap guards are not replaced (ADR-0016 C6).
 */
typedef struct resolved {
    am_memory_region_kind_t kind;
    uint32_t offset;      /* byte offset into the backing array (storage kinds only) */
    am_bus_access_class_t cls;   /* R0356: the window's ADR-0016 D1 timing class */
} resolved_t;

/*
 * R0584 (ADR-0016 Amendment A2, RATIFIED 2026-12-10, his Q2 "a: approvo, con la lettura (Recommended)" and Q3 "a: come oggi, due righe (Recommended)";
 * CC-49): with A23-A21 = 101 the CIA windows REPEAT across $A00000-$BFFFFF, selected by A13/A12 (node014B: "CIAA is selected when A12 is low, A13 high;
 * CIAB is selected when A12 is high, A13 low ... All other bits are don't cares"): (A13,A12) = (1,0) -> CIA-A's window, (0,1) -> CIA-B's. A13 = A12
 * is NOT folded: the two corners stay UNMAPPED (CC-49, R-CIA-CORNER-00, R-CIA-CORNER-11). Every other bit is a don't-care. The fold is the identity on the
 * two windows themselves ($BFD000 has (A13,A12) = (0,1), $BFE000 (1,0)), so the window table is unchanged: this is a step BEFORE the CIA decode and on the
 * fall-through of the table, never a table row.
 */
static uint32_t cia_fold(uint32_t masked)          /* masked = address & 0x00FFFFFFu */
{
    if ((masked & 0x00E00000u) == 0x00A00000u) {
        uint32_t sel = masked & 0x00003000u;        /* A13, A12 */

        if (sel == 0x00002000u) { return 0x00BFE000u | (masked & 0x00000FFFu); }
        if (sel == 0x00001000u) { return 0x00BFD000u | (masked & 0x00000FFFu); }
    }
    return masked;
}

/* R0584 (ADR-0016 A2): the fall-through of resolve_cycle, out of line and cold: the table loop above is the base's own text and stays inline; only an
 * access no row claims arrives here. Fold the CIA block, look the folded address up in the same table, else UNMAPPED. The folded address lands inside
 * $BFD000-$BFDFFF or $BFE000-$BFEFFF, so the row found is a DEVICE row and the CHIP row's offset mask (the loop above) cannot apply to it. Gate 3 (the
 * hit-path cost, record section 11b): the first form, the loop moved into a helper called twice, made resolve_cycle a real function and cost +3.4/+4.9 % on the host. */
static __attribute__((noinline, cold)) resolved_t resolve_fold(uint32_t masked)
{
    resolved_t r;
    uint32_t folded = cia_fold(masked);
    size_t i;

    if (folded != masked) {
        for (i = 0u; i < sizeof(k_window_table) / sizeof(k_window_table[0]); i++) {
            if (folded >= k_window_table[i].base && folded <= k_window_table[i].limit) {
                r.kind = k_window_table[i].kind;
                r.offset = folded - k_window_table[i].base;
                r.cls = k_window_table[i].cls;
                return r;
            }
        }
    }
    r.kind = AM_MEMORY_REGION_UNMAPPED;
    r.offset = 0u;
    r.cls = AM_BUS_ACCESS_UNCONDITIONED; /* H-M1's space never contends (ADR-0016 D1) */
    return r;
}

static resolved_t resolve_cycle(uint32_t address)
{
    resolved_t r;
    uint32_t masked = address & 0x00FFFFFFu;
    size_t i;

    for (i = 0u; i < sizeof(k_window_table) / sizeof(k_window_table[0]); i++) {
        if (masked >= k_window_table[i].base && masked <= k_window_table[i].limit) {
            r.kind = k_window_table[i].kind;
            r.offset = masked - k_window_table[i].base;
            /* R0565 (ADR-0016 A1, CC-46): the CHIP row spans $000000-$1FFFFF and
             * its 512 KB repeat - the offset is the address AND $7FFFF. One
             * masking expression, so the table stays the one spelling of the map. */
            if (r.kind == AM_MEMORY_REGION_CHIP) {
                r.offset &= (AM_MEMORY_CHIP_SIZE - 1u);
            }
            r.cls = k_window_table[i].cls;
            return r;
        }
    }
    return resolve_fold(masked);
}

/*
 * Resolution FOR THE TIMED PATH (R0357, ADR-0016 Decisions 4/5): the
 * reset overlay is a property of the decode the CPU sees, so it lives
 * here and ONLY here - the storage sextet keeps calling resolve_cycle
 * directly and never sees it (U10), which is what keeps seeding and
 * observation honest while the overlay hides the chip RAM from the
 * program. While asserted, $000000-$03FFFF IS the ROM image: same
 * offsets (window and image are both 256 KiB - one image, no
 * repetition, H-M6), ROM's own UNCONDITIONED class (the cycle is
 * physically a ROM access - D3 consistency), writes ignored by the
 * storage helpers' existing non-chip silence (F-M2). R0355's per-byte
 * rule is preserved by construction: every byte of a word transfer
 * arrives here with its own address, so the $03FFFF/$040000 seam
 * splits between image and chip exactly as the map's own seams do.
 */
static resolved_t resolve_timed_cycle(const am_memory_t *memory, uint32_t address)
{
    uint32_t masked = address & 0x00FFFFFFu;
    resolved_t r;

    if (memory->overlay && masked < 0x00040000u) {
        r.kind = AM_MEMORY_REGION_ROM;
        r.offset = masked;
        r.cls = AM_BUS_ACCESS_UNCONDITIONED;
        return r;
    }
    return resolve_cycle(address);
}

/*
 * THE CIA DECODE (R0406, ADR-0022 Decision 3) - which 8520, if any, a
 * single byte cycle selects, and which of its sixteen registers.
 *
 * Register select is A11-A8: "Address bits A11, A10, A9, and A8 are
 * used to specify which of the 16 internal registers you want to
 * access" (F-CC7; node0150 delegates the chip's RS3-RS0 pins to the
 * register map). Chip select is the byte LANE: CIA-A's DB7-DB0 are
 * wired to the 68000's D7-0 and answer at ODD addresses ("CIA-A
 * Address BFEr01 data bits 7-0", node014A), CIA-B's to D15-8 at EVEN
 * ones ("CIA-B Address BFDr00 data bits 15-8"). Every remaining address
 * bit inside a window is a documented DON'T-CARE - the partial decode,
 * modelled as documented.
 *
 * A byte at the WRONG parity for its window selects no chip at all and
 * falls back to the window's placeholder $00. That is ADR-0022 D3's
 * stated convention, identical to what CC-1 gives the undriven lane of
 * a word access - and it is the reason a word access needs no
 * word-level routing of its own: each of its two bytes resolves here
 * independently, so exactly one lane finds a chip.
 *
 * R0584 (ADR-0016 A2, CC-49): the windows repeat across $A00000-$BFFFFF by
 * A13/A12 (cia_fold, above): (1,0) -> CIA-A's window, (0,1) -> CIA-B's, every
 * other bit a don't-care (node014B); the corners A13 = A12 are not folded
 * (CC-49, R-CIA-CORNER-00/-11). The fold runs here, before the two window
 * compares, behind an early-out on A23-A21 != 101 (every CIA address has them).
 * The lane rule below is unchanged.
 *
 * A0's participation in the chip select rests on node014B's two printed
 * binary strings, read as a PAIRED LABEL TRANSPOSITION (ADR-0022 D3):
 * CIA-A's printed string encodes CIA-B's documented characteristics and
 * vice versa, and swapping the labels back makes every statement in the
 * node internally consistent. No other node mentions A0; node014A and
 * node012E corroborate the swapped reading, and the 68000 byte-lane
 * argument stands on its own (odd byte = /LDS = D7-0).
 *
 * Returns NULL when this cycle selects no CIA - including the BENCH
 * POSTURE, where no chipset is attached at all and the two windows keep
 * the DEVICE placeholder they have had since R0355.
 *
 * `memory` is const because reaching a device through a stored pointer
 * is not a modification of the storage, and the const contract restated
 * in am_memory.h covers it explicitly. R0416 (ADR-0031 D9) removes the
 * comparison this sentence used to draw - "the same idiom bus_cycle
 * already uses for `memory->bus`" - because bus_cycle is no longer a
 * const function: it hands the memory down as a WRITABLE storage view
 * for the disk channel. The idiom this helper uses is still the right
 * one and is still const; it simply no longer has bus_cycle for
 * company. The remaining const readers on this path - path_word_read,
 * timed_byte_read, custom_read_word, resolve_timed_cycle and this
 * function - are unchanged.
 *
 * R0561 (ADR-0022 Amendment A1 D4, RATIFIED 2026-11-15, his Q2 a): this
 * function RETURNS THE CIA'S INDEX - 0 for CIA-A, 1 for CIA-B, -1 where the
 * paragraph above says NULL - instead of a pointer into the chipset. The
 * 68000's accesses now reach the chip through am_chipset_cia_read /
 * am_chipset_cia_write, which pay the CIAs' deferred E ticks first, and an
 * index cannot name a CIA of another chipset: nothing outside am_chipset.c
 * holds a mutable CIA alias into the chipset for an access.
 */
static int cia_for_cycle(const am_memory_t *memory, uint32_t masked,
                         uint8_t *out_reg)
{
    if (memory->chipset == NULL) {
        return -1;
    }
    if ((masked & 0x00E00000u) != 0x00A00000u) { return -1; }   /* R0584 (ADR-0016 A2): every CIA address has A23-A21 = 101; one AND and compare for the two range compares below */
    masked = cia_fold(masked);
    if (masked >= 0x00BFE000u && masked <= 0x00BFEFFFu) {
        if ((masked & 1u) == 0u) {
            return -1; /* even byte in CIA-A's window: no chip is selected */
        }
        *out_reg = (uint8_t)((masked >> 8) & 0x0Fu);
        return 0;
    }
    if (masked >= 0x00BFD000u && masked <= 0x00BFDFFFu) {
        if ((masked & 1u) != 0u) {
            return -1; /* odd byte in CIA-B's window: no chip is selected */
        }
        *out_reg = (uint8_t)((masked >> 8) & 0x0Fu);
        return 1;
    }
    return -1;
}

/*
 * THE CUSTOM-REGISTER DECODE (R0407, ADR-0023 Decision 2) - and with it
 * the TIMED PATH'S RESOLUTION INVARIANT, restated in full because this
 * Release replaces the one R0406 shipped.
 *
 * THE THREE CLAUSES, IN ORDER:
 *
 *   (1) WORD-LEVEL for the $DFF000 window. The word accessors try this
 *       first, because F-II2's SET/CLR protocol cannot survive byte
 *       decomposition: a write must reach Paula whole to know whether
 *       its 1-bits are being set or cleared. This is the departure from
 *       R0406's single-level invariant, and ADR-0023 D2 is its
 *       authority.
 *   (2) BYTE-LEVEL for the $DFF000 window - the lane rule below. Needed
 *       separately because the byte accessors never pass through the
 *       word path, so clause (1) would not see them at all.
 *   (3) BYTE-LEVEL for the two CIA windows (R0406, cia_for_cycle,
 *       unchanged).
 *
 * ...and then storage. Clauses (2) and (3) cover disjoint addresses, so
 * their order between themselves is documentation rather than
 * behaviour; clause (1) genuinely precedes both.
 *
 * THE CLAIMED ADDRESSES ARE NO LONGER ENUMERATED HERE - R0411
 * (ADR-0027 Decision 4a), the release's one DECLARED refactor. Until
 * then this function carried the register map itself, a switch on forty
 * 24-bit addresses. The Copper's MOVE needs the SAME map keyed by
 * REGISTER OFFSET (IR1's DA8-1 field), and a second copy of it would be
 * the two-spelling defect R0396 found in the parity rule - so the map
 * moved behind the chipset boundary, where Manifest Sec 14.2 says the
 * chips' own knowledge belongs, and this function DELEGATES to
 * am_chipset_custom_decode. The edge runs ONE WAY, memory to chipset,
 * exactly as R0406 established for the CIAs.
 *
 * WHAT STAYED, because each piece of it is genuinely memory's:
 *
 *   THE WINDOW. $DFF000-$DFF1FF and no other address reaches the map -
 *   the same set the forty explicit cases matched, since every offset
 *   outside them decodes to CLASS_NONE. H-M2's no-mirrors stance is
 *   untouched: $DFF200 and above are not this window's offsets and are
 *   not asked about.
 *   [R0591 (ADR-0016 A3, CC-52, RATIFIED by Francesco 2026-12-14): THIS
 *   PARAGRAPH IS SUPERSEDED for the $DF bank. A CPU access with
 *   A23-A16 = $DF - $DF0000-$DFFFFF - reaches the map at the register
 *   offset (address AND $1FE): the 512-byte register page repeats across
 *   the 64 KB bank (128 pages), $DFF200-$DFFFFF included; $DE0000-$DEFFFF,
 *   $C80000-$D7FFFF and $D80000-$DDFFFF keep H-M2 (row R-CUST-MIRROR-RANGE).
 *   A convention, not a reading of the manual (R-CUST-MIRROR-HW).]
 *
 *   THE DIRECTION. A read of a write-only address, or a write to a
 *   read-only one, is NOT a register access at all: it falls through to
 *   the window's own placeholder ($0000 read, write ignored). That is
 *   H-M2's placeholder stance applied to direction exactly as it
 *   already applies to address, and it is why this helper takes
 *   `is_write`. R0411 adds the one exception the sources put there: the
 *   STROBE class answers BOTH directions (F-CP12 - the manual's own
 *   startup code strobes COPJMP1 with a READ).
 *
 *   THE CLOCK PRECONDITION. VPOSR and VHPOSR are composed from the
 *   clock, so a memory with a chipset but no clock must resolve them to
 *   the placeholder - the decode's whole share of ADR-0025 D2. That
 *   guard cannot move to the chipset without the chipset storing a
 *   clock pointer, which ADR-0025 Alternative B forbids. The resulting
 *   mixed wiring state has no hardware analogue and is what the suites'
 *   machine_wiring_is_sound predicate exists to exclude.
 *
 * $DFF02A VPOSW and $DFF02C VHPOSW are unclaimed deliberately and not
 * by omission (ADR-0025 D4): writing the beam counters would let a
 * memory access move Master Machine Time backwards. $DFF08C COPINS is
 * unclaimed on the same terms (ADR-0027 D1) - node002A calls it a dummy
 * address the Copper GENERATES. All three keep the placeholder in both
 * directions, and the table that says so is one file away.
 *
 * `masked` is taken to the WORD CONTAINING it, so an odd byte address
 * resolves to its register's low lane. The word accessors additionally
 * require their own address to be even before consulting clause (1) -
 * a word cycle at an odd address is an Address Error on real hardware,
 * and letting A0 be masked away silently would answer a question that
 * was never asked (Manifest Sec 7.2).
 *
 * SEMANTICS LIVE IN THE CHIPSET (Sec 14.2): this function decodes and
 * nothing else. The SET/CLR protocol, the stored widths, the level
 * derivation and now the strobe's own effect are the chips' own -
 * R0406's decode-here/behave-there precedent, applied unchanged.
 *
 * Returns 0 for the BENCH POSTURE too, where no chipset is attached and
 * the whole window keeps the DEVICE placeholder it has had since R0355.
 */
static int custom_reg_for_cycle(const am_memory_t *memory, uint32_t masked,
                                int is_write, uint8_t *out_reg, uint8_t *out_class)
{
    uint8_t reg = 0u;
    uint8_t cls = (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE;

    if (memory->chipset == NULL) {
        return 0;
    }
    if ((masked & 0x00FF0000u) != 0x00DF0000u) {   /* R0591 (ADR-0016 A3, CC-52): A23-A16 = $DF, the 64 KB bank; was (masked & $FFFE00) != $DFF000 */
        return 0;
    }
    /* The lookup's only failure mode is a NULL out pointer, and both
     * are locals here - so the class it writes is the whole answer. */
    (void)am_chipset_custom_decode((uint16_t)(masked & 0x000001FEu), &reg, &cls);
    switch (cls) {
    case AM_CHIPSET_CUSTOM_CLASS_READ:
        if (is_write) {
            return 0;
        }
        break;
    case AM_CHIPSET_CUSTOM_CLASS_WRITE:
        if (!is_write) {
            return 0;
        }
        break;
    case AM_CHIPSET_CUSTOM_CLASS_BEAM:
        if (is_write || memory->timing == NULL) {
            return 0;   /* ADR-0025 D2: the beam needs the clock as well */
        }
        break;
    case AM_CHIPSET_CUSTOM_CLASS_STROBE:
        break;          /* ANY access - ADR-0027 D1, F-CP12 */
    case AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE:
        /* R0565 (ADR-0040 A1 G1): VPOSW, WORD WRITES only, and only with the
         * bus (the route) and the clock (the flop's owner) attached; the
         * bench posture and every read keep the window's placeholder. */
        if (!is_write || memory->bus == NULL || memory->timing == NULL) {
            return 0;
        }
        break;
    case AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT:
        /*
         * R0416 (ADR-0031 D6): READS ONLY, exactly like CLASS_READ -
         * both members of the class, DSKBYTR $01A and, since R0429,
         * CLXDAT $00E, are read-only addresses in node0060's direction
         * column, and a WRITE to either falls to the window's
         * placeholder like any other wrong-direction access. What makes
         * this its own class is not the direction but the ENTRY POINT:
         * the read changes the chip, so it cannot go to
         * am_chipset_custom_read, whose const contract is deliberately
         * kept (see custom_read_word below).
         */
        if (is_write) {
            return 0;
        }
        break;
    default:
        return 0;       /* every unclaimed offset stays placeholder (H-M2) */
    }
    *out_reg = reg;
    *out_class = cls;
    return 1;
}

/*
 * R0409 (ADR-0025 D2): which of the three chipset entry points a
 * resolved select belongs to, and the dispatch itself.
 *
 * The beam pair is a STATED DEPARTURE from ADR-0023 D2's single
 * custom-read function - that one cannot carry the clock without the
 * chipset storing a pointer to it, and no pointer may enter
 * am_chipset_t. So the decode produces one select space and this
 * function routes it, which keeps the three-clause invariant above
 * intact: there is still exactly one decode, not two.
 *
 * The status is discarded on the same structural argument as everywhere
 * else in this file: custom_reg_for_cycle only ever produces a
 * matching-direction select on an attached, initialized chipset, and for
 * a beam select it has already established the clock is attached too.
 * Were it ever to fail, `word` stays $0000 - the window's own
 * placeholder - so no invented datum can reach the program.
 */
static uint16_t custom_read_word(const am_memory_t *memory, uint8_t reg, uint8_t cls)
{
    uint16_t word = 0x0000u;

    if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_BEAM) {
        (void)am_chipset_beam_read(memory->chipset, memory->timing, reg, &word);
    } else if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_STROBE) {
        /*
         * R0411 (ADR-0027 Decision 1) - A DECLARED SIDE EFFECT ON THE
         * CONST READ PATH, on the precedent this file already documents
         * two functions below: a CIA read clears ICR or latches TOD
         * through the same `const am_memory_t *`. The strobe has its
         * own non-const entry point precisely so that
         * am_chipset_custom_read's const contract stays intact, and
         * `memory->chipset` is a non-const pointer, so nothing is
         * laundered here.
         *
         * The read itself returns the window's placeholder $0000 -
         * COPJMP has no readable value - and `word` already holds it.
         * The manual's own startup code is this exact access:
         * `MOVE.W COPJMP1(a1),d0` (node0056, F-CP12).
         */
        (void)am_chipset_custom_strobe(memory->chipset, reg);
    } else if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT) {
        /*
         * R0416 (ADR-0031 Decision 6) - A DECLARED SIDE EFFECT ON THE
         * CONST READ PATH, and the SECOND kind of it this function
         * carries. The strobe above returns the window's placeholder
         * because a strobe has no value; DSKBYTR has BOTH - a composed
         * word of node0193's five fields AND the clearing of DSKBYT
         * "when the DSKBYTR register is read". It is the first register
         * in this model with both.
         *
         * THE CLASS HAS TWO MEMBERS SINCE R0429 (ADR-0039 D2) and this
         * dispatch needed no line to take the second: CLXDAT $00E, "This
         * address reads (and clears) the collision detection register"
         * (node0026), arrives through the same class and the same entry
         * point. The route is class-driven, which is exactly what makes
         * a second member free.
         *
         * The route is the strobe's exactly: a dedicated non-const
         * chipset entry point, called from here, so that
         * am_chipset_custom_read's own `const am_chipset_t *` contract
         * (ADR-0023 D2) stays intact rather than being widened for one
         * register. `memory->chipset` is a non-const pointer, so
         * nothing is laundered - the same idiom this file already uses
         * two functions below for a CIA read that clears ICR or latches
         * TOD (node0142, node013C).
         *
         * The status is discarded on the same structural argument as
         * every other dispatch here: custom_reg_for_cycle only ever
         * produces a matching-direction select on an attached,
         * initialized chipset. Were it ever to fail, `word` stays
         * $0000 - the window's own placeholder - so no invented datum
         * can reach the program.
         */
        /* R0555 (ADR-0085 D2.2, D2.8, RATIFIED 2026-11-09): collision bits enter CLXDAT at the read - the bus merges Denise's
         * accumulators up to den_serial - 2 immediately before the read effect, through the read path's bus (the precedent of
         * am_bus_drive_sense_bits below); a no-op with no bus attached. No function pointer enters the chipset or the bus (F4). */
        if (reg == (uint8_t)AM_CHIPSET_CUSTOM_CLXDAT && memory->bus != NULL) {
            am_bus_clx_read_sync(memory->bus);
        }
        (void)am_chipset_custom_read_effect(memory->chipset, reg, &word);
    } else {
        (void)am_chipset_custom_read(memory->chipset, reg, &word);
    }
    return word;
}

static uint8_t storage_byte_read(const am_memory_t *memory, resolved_t r)
{
    if (r.kind == AM_MEMORY_REGION_CHIP) {
        return memory->chip[r.offset];
    }
    if (r.kind == AM_MEMORY_REGION_ROM) {
        return memory->rom[r.offset];
    }
    if (r.kind == AM_MEMORY_REGION_SLOW) {
        return memory->slow[r.offset];
    }
    return 0x00u;
}

/* R0517: the process-wide write tap (am_memory.h) */
static void (*g_write_tap)(void *ctx, int kind, uint32_t offset, uint8_t value);
static void *g_write_tap_ctx;

void am_memory_set_write_tap(void (*tap)(void *ctx, int kind, uint32_t offset, uint8_t value), void *ctx)
{
    g_write_tap = tap;
    g_write_tap_ctx = ctx;
}

static void storage_byte_write(am_memory_t *memory, resolved_t r, uint8_t value)
{
    if (r.kind == AM_MEMORY_REGION_CHIP) {
        memory->chip[r.offset] = value;
    } else if (r.kind == AM_MEMORY_REGION_SLOW) {
        memory->slow[r.offset] = value;
    } else {
        return;
    }
    if (g_write_tap != NULL) {
        g_write_tap(g_write_tap_ctx, (int)r.kind, r.offset, value);
    }
}

/*
 * One byte of a TIMED cycle, after its grant: a CIA register when this
 * address selects one, the resolved window's storage otherwise. Both
 * am_memory_read8 and path_word_read compose from this, which is what
 * makes convention CC-1 fall out of the existing per-byte resolution
 * instead of needing word-level routing (ADR-0022 D3).
 *
 * WHY THE STATUS IS DISCARDED, stated rather than left to the reader:
 * am_cia_read rejects only a NULL/uninitialized instance or a register
 * select above 15, and neither is reachable from here - `reg` is masked
 * to four bits by cia_for_cycle, and an attached chipset's two
 * instances are always initialized (am_machine_init is the only wiring
 * site and initializes the chipset first; am_cia_reset re-initializes
 * rather than clearing). Were it ever to fail, `value` stays $00 - the
 * window's own placeholder and the same byte an unselected lane
 * returns - so no invented datum can reach the program.
 */
static uint8_t timed_byte_read(const am_memory_t *memory, uint32_t address)
{
    uint8_t reg = 0u;
    uint8_t cls = 0u;
    int cia;            /* R0561: the CIA's index (cia_for_cycle), not a pointer */
    uint8_t value = 0x00u;
    uint16_t word = 0x0000u;

    /*
     * R0407, clause (2): the LANE RULE (ADR-0023 D2), which is the byte
     * model this project already reasons with (ADR-0022 D3) and not a
     * new convention - a 16-bit register drives both lanes and the 68000
     * latches the addressed one, so the even byte is D15-8 and the odd
     * byte D7-0. `move.b $DFF01D,D0` reads INTENAR's low byte.
     *
     * R0409 (ADR-0025 D1) gives the rule a PRIMARY-SOURCE CONSUMER
     * rather than only a derivation: node02D3's sprite_move.asm, in
     * Commodore's own example code, reads `MOVE.B VHPOSR(a0),d6` - a
     * byte read at the EVEN address to get V7-V0, which is exactly what
     * this line does. The four addresses this release adds obey it
     * unchanged, and the dispatch to the beam's own entry point happens
     * inside custom_read_word.
     *
     * The status is discarded for the same structural reason
     * am_cia_read's is: custom_reg_for_cycle only ever produces a
     * matching-direction select on an attached chipset, and an attached
     * chipset is always initialized (am_machine_init is the one wiring
     * site). Were it ever to fail, `word` stays $0000 and the byte
     * returned is the window's own placeholder - no invented datum can
     * reach the program.
     */
    if (custom_reg_for_cycle(memory, address & 0x00FFFFFFu, 0, &reg, &cls)) {
        /* R0411: a BYTE read of $088 or $089 strobes ONCE - the same
         * select through the word mask above, and one call to reach
         * it (ADR-0027 D1's determinate counts). */
        word = custom_read_word(memory, reg, cls);
        return ((address & 1u) == 0u) ? (uint8_t)(word >> 8)
                                      : (uint8_t)(word & 0x00FFu);
    }
    /* R0406, clause (3). */
    cia = cia_for_cycle(memory, address & 0x00FFFFFFu, &reg);
    if (cia >= 0) {
        /*
         * R0452 (ADR-0055 D3): the disk sense lines are refreshed from
         * CIA-B's SEL0* pin IMMEDIATELY BEFORE every guest read of CIA-A
         * PRA, and here only - this is the one byte read every CPU access
         * to a CIA composes from, so no write, DDR change, PBON underflow
         * or RESET can reach the program stale (C-1). Memory -> Chipset is
         * the ratified direction for this function family (the OVL clause
         * below; am_chipset_custom_strobe).
         *
         * The status is discarded for the structural reason am_cia_read's
         * is, stated above: an attached chipset is always initialized
         * (am_machine_init is the one wiring site), and a NULL chipset
         * cannot reach this line (cia_for_cycle returns NULL without one).
         * Were it ever to fail, CIA-A keeps its previous - pulled-up or
         * last-derived - wiring, never an invented one.
         */
        if (cia == 0 && reg == AM_CIA_REG_PRA) {
            /*
             * R0462 (ADR-0061 D3.6): the VALUE comes from the drive,
             * through the bus that owns the wire - so this function gains
             * no `bus->drive` dereference and no am_drive_t field read,
             * and the chipset keeps doing the one thing that is its own,
             * applying SEL0*. With no drive attached the bus returns the
             * ratified $38 and nothing here behaves differently.
             */
            (void)am_chipset_disk_sense(memory->chipset,
                                        am_bus_drive_sense_bits(memory->bus));
        }
        /*
         * R0561 (ADR-0022 Amendment A1 D4, O2): through the chipset, which
         * pays the deferred E ticks and then calls am_cia_read. The status
         * is discarded for the structural reason stated above: the index is
         * 0 or 1 (cia_for_cycle), the chipset is attached and initialized,
         * `reg` is masked to four bits. Were it ever to fail, `value` stays
         * $00, the window's placeholder.
         */
        (void)am_chipset_cia_read(memory->chipset, (unsigned)cia, reg, &value);
        return value;
    }
    return storage_byte_read(memory, resolve_timed_cycle(memory, address));
}

/*
 * The write half, and the OVL wire's one and only application point
 * (R0406, ADR-0022 Decision 6; ADR-0016 Decision 5 discharged).
 *
 * THE ARROW IS ONE-WAY: the CIA never calls memory. am_cia_write leaves
 * its observable side effects in the chip, and memory - the caller, and
 * the owner of `overlay` per ADR-0016 D4 - re-derives the effective OVL
 * level from CIA-A port A bit 0 after any PRA or DDRA write and applies
 * it to ITSELF. No Memory -> Chipset -> Memory cycle, no back-pointer
 * inside am_chipset_t, no memcmp breakage.
 *
 * "Effective OVL" is the PIN, not the latch: node0131's "when you READ
 * a PR register, you read the actual current state of the I/O pins ...
 * regardless of whether you have set them to be inputs or outputs",
 * which at reset (DDRA = 0) is the passive pull-up - overlay asserted,
 * by sourced construction (node0153) rather than by convention.
 * Kickstart's DDRA := $03 / PRA bit 0 := 0 is the historically faithful
 * unmapping mechanism, and it works here for the hardware's own reason.
 *
 * The two statuses below carry the same structural argument as
 * timed_byte_read's, and are treated differently only because their
 * consequences differ. am_cia_write cannot fail for a masked register
 * on an attached chipset's instance; if it somehow did, no write
 * happened, so re-deriving OVL from an unchanged chip would be
 * meaningless and the early return declines to do it.
 * am_memory_set_overlay cannot fail on a memory the public accessor has
 * already validated as initialized - it has no other failure mode.
 */
static void timed_byte_write(am_memory_t *memory, uint32_t address, uint8_t value)
{
    uint8_t reg = 0u;
    uint8_t cls = 0u;
    int cia;            /* R0561: the CIA's index (cia_for_cycle), not a pointer */

    /*
     * R0407, clause (2)'s write half - CONVENTION CC-7 (ADR-0023 D2): a
     * BYTE write to a claimed custom register is IGNORED. This is the
     * genuine silence of the two the ADR distinguishes - no cached node
     * states what a byte write to a custom register does - so the
     * deterministic choice is to do nothing, and the discharge trigger
     * is documented OCS bus behaviour.
     *
     * Stated here rather than left to fall through: the READ-only
     * addresses reach the same silence by direction mismatch and the
     * window's placeholder, and the DEVICE placeholder would swallow the
     * write-only ones as well. R0409's DMACON $DFF096 joins the clause
     * with no change of its own - CC-7 was written for the family, not
     * for two specific addresses. The clause exists so CC-7 is a decision a
     * reader can find, not an accident of what happens to be
     * downstream (Manifest Sec 7.2).
     */
    if (custom_reg_for_cycle(memory, address & 0x00FFFFFFu, 1, &reg, &cls)) {
        if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_STROBE) {
            /*
             * R0411 (ADR-0027 Decision 1): CC-7 DOES NOT REACH THE
             * STROBE CLASS, and the reason is the convention's own.
             * CC-7 exists because nothing states what HALF a 16-bit
             * register's written word means, so the deterministic
             * answer is to do nothing. A strobe holds no value: there
             * is no half of one to write, and the sources say the
             * address responds to ANY access (F-CP12). So a byte write
             * to $088 or $089 strobes once, and every register that
             * DOES hold a value keeps CC-7 unchanged.
             */
            (void)am_chipset_custom_strobe(memory->chipset, reg);
        }
        return;
    }
    /* R0406, clause (3). */
    cia = cia_for_cycle(memory, address & 0x00FFFFFFu, &reg);
    if (cia >= 0) {
        /*
         * R0561 (ADR-0022 Amendment A1 D4, O3): through the chipset, which
         * pays the deferred E ticks, calls am_cia_write, re-arms the horizon
         * and returns am_cia_write's status unchanged - so this early return
         * keeps its meaning, and the two follow-ups below still run AFTER
         * the write, as before.
         */
        if (am_chipset_cia_write(memory->chipset, (unsigned)cia, reg, value) != AM_OK) {
            return; /* no write happened: nothing to re-derive */
        }
        if (cia == 0
                && (reg == AM_CIA_REG_PRA || reg == AM_CIA_REG_DDRA)) {
            (void)am_memory_set_overlay(memory,
                                        am_cia_port_a_pin(&memory->chipset->cia_a, 0u));
        }
        /*
         * R0467 (ADR-0061 Amendment A1) - HOOK SITE A, the drive's pin
         * event. A CIA-B PRB or DDRB write is one of the three paths that
         * can move DF0's five pins, and since R0467 the drive is told at
         * the event instead of sampling every colour clock.
         *
         * AFTER THE WRITE, NEVER BEFORE: the drive must see the levels
         * the write produced, which is what keeps C-DM11 and C-DM13
         * identical - SEL0* and PB7 (or PB0) moving in one write latch
         * the motor (or step) on the value after it.
         *
         * ONLY ON A SUCCESSFUL WRITE: the early return above already
         * means "no write happened: nothing to re-derive", and that is as
         * true of the pins as it is of the overlay.
         *
         * THROUGH THE BUS, exactly as the sense lines cross one function
         * away (am_bus_drive_sense_bits): this file gains no `bus->drive`
         * dereference and reads no am_drive_t field, so D3.6's and D4.4's
         * one-way arrows are untouched. The status is discarded in the
         * shape this clause already uses for am_memory_set_overlay, and
         * for the same structural reason: on a composed machine the entry
         * is total, and on a bench bus with no drive it returns AM_OK.
         *
         * [R0570 (ADR-0091 D4.7, review B2-1; RATIFIED by Francesco
         * 2026-11-24), amended where it lives: in a build with
         * AM_EXT_DRIVES the entry is total EXCEPT for the merged word's
         * refusal (an attached drive whose boundary is below the current
         * colour clock), and that refusal is not lost here: the entry sets
         * the merged word to the next colour clock, whose match refuses
         * within one colour clock, out of enter_one_cck.]
         */
        if (cia == 1
                && (reg == AM_CIA_REG_PRB || reg == AM_CIA_REG_DDRB)) {
            (void)am_bus_drive_pins_event(memory->bus);
        }
#ifdef AM_EXT_DRIVES
        /*
         * R0570 (ADR-0091 D4.6, his D-PBON (b), "b: confermo la convenzione
         * (Recommended)"; spec 5.5b.3) - R-XD-PBON'S ALARM. A SEL3* edge
         * made by CIA-B timer A alone is NOT a drive event, by declared
         * convention; every successful CIA-B CRA write with PBON set is
         * counted (the bus counts it only while DF3 is attached), through
         * the bus, so this file reads no bus field. One test per CIA-B CRA
         * write; nothing per colour clock.
         * [R0561's rebase, 2026-12-07: `cia` is cia_for_cycle's INDEX since
         * ADR-0022 A1 D4, so CIA-B is `cia == 1`, as the two clauses above
         * spell it; R0570's pointer compare would not compile against it.]
         */
        if (cia == 1 && reg == AM_CIA_REG_CRA
                && (value & AM_CIA_CR_PBON) != 0u) {
            am_bus_drive_cra_pbon(memory->bus);
        }
#endif
        return;
    }
    storage_byte_write(memory, resolve_timed_cycle(memory, address), value);
}

/*
 * 16-bit big-endian storage transfers. EACH BYTE resolves its own
 * masked address: a word access never indexes past its window's array,
 * because the second byte is not "offset + 1" - it is its own address,
 * masked and decoded like any other (the same per-address rule U1
 * applies between the two words of a 32-bit access). For every aligned
 * access, and for every unaligned access interior to a window, this is
 * byte-identical to composing p[0]/p[1]; at a window's last byte it is
 * the DEFINED continuation of the deferred odd-address gap (R0003) -
 * real hardware cannot issue a word transfer at an odd address at all
 * (Address Error), so no historical behaviour is being invented here,
 * only an out-of-bounds index being kept impossible.
 */
/* `timed` selects the resolver: the timed path honours the overlay,
 * the storage path never does (R0357, U10). */
/*
 * R0406: the TIMED branch composes from timed_byte_read/write, so a word
 * access in a CIA window resolves each of its two bytes independently
 * and gets convention CC-1 by composition - the selected chip's lane
 * carries the register, the undriven lane reads the window's
 * placeholder $00 (ADR-0022 D3). A 32-bit access is two such word
 * cycles touching the register twice, which is what the hardware does
 * and is faithful rather than conventional.
 *
 * The two bytes are sequenced through named locals rather than composed
 * in one expression: a CIA read can carry a documented side effect (ICR
 * clear, TOD latch - node0142/013C), and C leaves the evaluation order
 * of two calls in one expression unspecified. The UNTIMED branch keeps
 * its original shape, and reaches no device: the storage sextet refuses
 * device windows before it ever calls here (ADR-0016 U6).
 *
 * R0407: both functions now try CLAUSE (1) - word-level $DFF000 - first,
 * and only fall to that composition when it does not match. Nothing
 * about the CIA windows changes; they are not clause (1)'s addresses,
 * and CC-1 still falls out of per-byte resolution exactly as before.
 */
static uint16_t path_word_read(const am_memory_t *memory, uint32_t address, int timed)
{
    uint8_t high_byte;
    uint8_t low_byte;
    uint8_t reg = 0u;
    uint8_t cls = 0u;

    /*
     * R0407, CLAUSE (1) - the word-level resolution, first (ADR-0023
     * D2). Only for an EVEN address: a word cycle at an odd address is
     * an Address Error on real hardware and never reaches here from the
     * CPU, so it is left to the per-byte lane composition below rather
     * than silently answered as if A0 had not been asked about.
     */
    if (timed && (address & 1u) == 0u
            && custom_reg_for_cycle(memory, address & 0x00FFFFFFu, 0, &reg, &cls)) {
        return custom_read_word(memory, reg, cls);
    }

    if (timed) {
        high_byte = timed_byte_read(memory, address);
        low_byte = timed_byte_read(memory, address + 1u);
    } else {
        high_byte = storage_byte_read(memory, resolve_cycle(address));
        low_byte = storage_byte_read(memory, resolve_cycle(address + 1u));
    }
    return (uint16_t)(((uint16_t)high_byte << 8) | (uint16_t)low_byte);
}

static void path_word_write(am_memory_t *memory, uint32_t address, uint16_t value,
                            int timed)
{
    uint8_t reg = 0u;
    uint8_t cls = 0u;

    /*
     * R0407, CLAUSE (1)'s write half - THE REASON THE CLAUSE EXISTS AT
     * ALL. F-II2's SET/CLR protocol reads bit 15 of the WRITTEN WORD to
     * decide whether the 1-bits are set or cleared; split into two byte
     * writes, the low half would arrive with no idea which it was.
     * am_chipset_custom_write therefore receives the whole word, and the
     * masks and the derivation happen behind that boundary.
     *
     * A 32-bit write at $DFF09A is two of these cycles - INTENA then
     * INTREQ - which is what the hardware does, and is faithful rather
     * than conventional (ADR-0023 D2's note; the acceptance suite
     * asserts it).
     *
     * The status is discarded on the same structural argument as the
     * read's: the select and its direction both come from
     * custom_reg_for_cycle, and an attached chipset is initialized.
     */
    if (timed && (address & 1u) == 0u
            && custom_reg_for_cycle(memory, address & 0x00FFFFFFu, 1, &reg, &cls)) {
        /*
         * R0565 (ADR-0040 Amendment A1 G1, RATIFIED 2026-11-22): VPOSW's bit
         * 15 writes the frame flop, in the colour clock of this transfer -
         * memory -> bus -> clock (the bus owns the clock's only non-const
         * pointer, ADR-0015 E3; R0467's am_bus_drive_pins_event route). The
         * status is discarded on the structural argument above: the class
         * is admitted only with the bus and the clock attached.
         */
        if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE) {
            (void)am_bus_field_flop_write(memory->bus, (int)((value >> 15) & 1u));
            return;
        }
        /*
         * R0411 (ADR-0027 Decision 4a): the dispatch goes through the
         * OFFSET entry point, which is the same one the Copper's MOVE
         * uses - one write path for both writers, so a strobe address
         * behaves identically whichever of them addressed it. The
         * direction has already been resolved above; `cls` is consulted
         * by nothing here, because the dispatch reads the same table.
         *
         * A 32-bit write at $DFF088 is two of these cycles - COPJMP1
         * then COPJMP2, two strobes - exactly as one at $DFF09A is
         * INTENA then INTREQ. The hardware's own shape, not a
         * convention.
         */
        (void)am_chipset_custom_write_offset(memory->chipset,
                                             (uint16_t)(address & 0x000001FEu), value);
        return;
    }

    if (timed) {
        timed_byte_write(memory, address, (uint8_t)(value >> 8));
        timed_byte_write(memory, address + 1u, (uint8_t)(value & 0xFFu));
        return;
    }
    storage_byte_write(memory, resolve_cycle(address), (uint8_t)(value >> 8));
    storage_byte_write(memory, resolve_cycle(address + 1u), (uint8_t)(value & 0xFFu));
}

/*
 * The timed bus cycle - unchanged from R0352 (ADR-0015): consult the
 * attached bus once per 16-bit cycle, BEFORE that cycle's own storage
 * transfer; no bus attached is the bench posture. The cycle's address
 * is the MASKED address, so the future trace hook sees what the
 * hardware put on its pins (ADR-0016 C6).
 */
static am_status_t bus_cycle(am_memory_t *memory, uint32_t masked_address,
                             int is_write, am_bus_width_t width,
                             am_bus_access_class_t cls)
{
    if (memory->bus == NULL) {
        return AM_OK;
    }
    /*
     * R0410 (ADR-0026 Decision 4): MEMORY PASSES ITSELF as the storage
     * view. That is the whole of the threading on this side, and it is
     * what closes the Memory -> Bus -> Chipset -> Memory chain - which
     * now FORMS on every bitplane fetch and TERMINATES, because the
     * chipset reaches storage through the untimed sextet, which cannot
     * re-enter the bus. No pointer is stored anywhere for it: the view
     * travels as an argument and nothing keeps it.
     *
     * R0416 (ADR-0031 D9) RETIRES THIS BLOCK'S OWN CLOSING SENTENCE,
     * which read: "The parameter is const all the way down and no cast
     * is needed at any of the four const call sites, because the fetch
     * only ever READS - am_memory_storage_read16 is itself const on
     * am_memory_t." It was true while every participant only read chip
     * RAM. The disk controller WRITES it, so the parameter is non-const
     * all the way down instead - and still no cast is needed anywhere,
     * because the fold went to the SIGNATURES rather than to a
     * laundering cast at one call site. What replaces the type-level
     * guarantee is a guarded discipline: am_memory_storage_write* is
     * permitted in am_chipset.c alone, and
     * tests/check_bus_discipline.sh's FOURTH check is what makes that a
     * guard rather than a promise.
     */
    return am_bus_cpu_cycle(memory->bus, masked_address, is_write, width, cls,
                            memory);
}

am_status_t am_memory_init(am_memory_t *memory)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(memory, 0, sizeof(*memory));
    memory->initialized = 1;
    return AM_OK;
}

am_status_t am_memory_reset(am_memory_t *memory)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * Deliberately does not clear storage: on real hardware RAM
     * contents survive a reset, and the ROM's contents are the ROM's.
     * The bus attachment survives too (ADR-0015 Decision 9: wiring is
     * identity, not state).
     */
    memory->overlay = 1; /* R0357 (ADR-0016 D4): power-on is a reset, and at
                          * reset the ROM responds at $000000 (node0171) */
    return AM_OK;
}

am_status_t am_memory_set_overlay(am_memory_t *memory, int active)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    memory->overlay = active ? 1 : 0;
    return AM_OK;
}

am_status_t am_memory_attach_bus(am_memory_t *memory, struct am_bus *bus)
{
    if (memory == NULL || bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    memory->bus = bus;
    return AM_OK;
}

am_status_t am_memory_attach_chipset(am_memory_t *memory, struct am_chipset *chipset)
{
    if (memory == NULL || chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    memory->chipset = chipset;
    return AM_OK;
}

/* R0409 (ADR-0025 D2): the third attach, in the shape of the two above
 * verbatim - ADR-0022 D3's own pattern, which is itself ADR-0015's.
 * Nothing is validated about the clock beyond non-NULL for the same
 * reason nothing is validated about the bus or the chipset: the one
 * wiring site initializes every subsystem before wiring any of them. */
am_status_t am_memory_attach_timing(am_memory_t *memory,
                                    const struct am_timing *timing)
{
    if (memory == NULL || timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    memory->timing = timing;
    return AM_OK;
}

am_status_t am_memory_load_rom(am_memory_t *memory,
                               const unsigned char *data, uint32_t size)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (size > AM_MEMORY_ROM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT; /* rejected, never truncated (ADR-0016 C7) */
    }
    if (data == NULL && size != 0u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(memory->rom, 0, sizeof(memory->rom));
    if (size != 0u) {
        memcpy(memory->rom, data, size);
    }
    return AM_OK;
}

/* ------------------------------------------------------------------ */
/* The six timed accessors - the CPU's bus-cycle path (ADR-0015),      */
/* decoding through the historical map (ADR-0016). Validation is       */
/* complete before any bus cycle: NULL/uninitialised are the only host */
/* errors on this path - the range check is RETIRED (ADR-0016 D1), and */
/* what used to be out-of-range is now a mapped window or the H-M1     */
/* convention.                                                         */
/*                                                                     */
/* R0451 (ADR-0024 A1): the CPU's timed path has a SEVENTH entry after */
/* the six, am_memory_iack_cycle - the interrupt acknowledge, timed,   */
/* windowless, moving no data - and it adds a THIRD host error: a      */
/* level outside 1..7, rejected before any bus cycle like the other    */
/* two. For the six below, NULL/uninitialised remain the only ones.    */
/* ------------------------------------------------------------------ */

am_status_t am_memory_read32(am_memory_t *memory, uint32_t address,
                              uint32_t *out_value)
{
    am_status_t status;
    uint16_t high;
    uint16_t low;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* Two word cycles, low address (high-order word) first, each
     * masked and resolved INDEPENDENTLY (ADR-0016 U1) - the $FFFFFE
     * case wraps its second word to $000000. */
    status = bus_cycle(memory, address & 0x00FFFFFFu, 0, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    high = path_word_read(memory, address, 1);

    status = bus_cycle(memory, (address + 2u) & 0x00FFFFFFu, 0, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address + 2u).cls);
    if (status != AM_OK) {
        return status;
    }
    low = path_word_read(memory, address + 2u, 1);

    *out_value = ((uint32_t)high << 16) | (uint32_t)low;
    return AM_OK;
}

am_status_t am_memory_write32(am_memory_t *memory, uint32_t address,
                               uint32_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 1, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    path_word_write(memory, address, (uint16_t)((value >> 16) & 0xFFFFu), 1);

    status = bus_cycle(memory, (address + 2u) & 0x00FFFFFFu, 1, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address + 2u).cls);
    if (status != AM_OK) {
        return status; /* first word already transferred at its own grant -
                        * the per-cycle model's honest partial-write case,
                        * exactly as R0352 documented it */
    }
    path_word_write(memory, address + 2u, (uint16_t)(value & 0xFFFFu), 1);
    return AM_OK;
}

am_status_t am_memory_read16(am_memory_t *memory, uint32_t address,
                              uint16_t *out_value)
{
    am_status_t status;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* One cycle, one grant, one class - the class is the window the
     * CYCLE ADDRESS resolves to; R0355's per-byte seam composition
     * does not split a cycle's class (R0356, disclosed). */
    status = bus_cycle(memory, address & 0x00FFFFFFu, 0, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    *out_value = path_word_read(memory, address, 1);
    return AM_OK;
}

am_status_t am_memory_write16(am_memory_t *memory, uint32_t address,
                               uint16_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 1, AM_BUS_WIDTH_WORD,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    path_word_write(memory, address, value, 1);
    return AM_OK;
}

am_status_t am_memory_read8(am_memory_t *memory, uint32_t address,
                             uint8_t *out_value)
{
    am_status_t status;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 0, AM_BUS_WIDTH_BYTE,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    /* R0406: a CIA register when this address selects one, storage
     * otherwise. R0407 CORRECTS THE REST OF THIS SENTENCE, which used to
     * read "the ONE byte-level resolution the whole timed path shares
     * (ADR-0022 D3)": it is now the BYTE-LEVEL resolution - clauses (2)
     * and (3) of the three-clause invariant at custom_reg_for_cycle -
     * and the word accessors resolve $DFF000 at word level BEFORE
     * composing from it (ADR-0023 D2, which supersedes R0406's single
     * level deliberately and says so). */
    *out_value = timed_byte_read(memory, address);
    return AM_OK;
}

am_status_t am_memory_write8(am_memory_t *memory, uint32_t address,
                              uint8_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = bus_cycle(memory, address & 0x00FFFFFFu, 1, AM_BUS_WIDTH_BYTE,
                       resolve_timed_cycle(memory, address).cls);
    if (status != AM_OK) {
        return status;
    }
    /* R0406: and the write half, which is also where the OVL wire is
     * re-derived after a CIA-A PRA/DDRA write (ADR-0022 D6). */
    timed_byte_write(memory, address, value);
    return AM_OK;
}

/*
 * R0451 (ADR-0024 Amendment A1, A1.2.2) - THE AUTOVECTORED INTERRUPT
 * ACKNOWLEDGE, the one CPU-space cycle the A500 issues, and the seventh
 * entry to the timed path. The whole contract is am_memory.h's; what
 * this body has to get right is short:
 *
 *   - VALIDATION FIRST, the accessors' order (am_memory_load_rom's
 *     shape: NULL, then initialization, then the argument), all of it
 *     before bus_cycle can move machine time. A level outside 1..7 is
 *     REJECTED, never masked or clamped (ADR-0016 D3's posture): masking
 *     8 to 0 or 255 to 7 would acknowledge a level no request line
 *     carried.
 *   - ONE bus_cycle, and nothing around it. The address is the one the
 *     CPU drives (UM p. 5-10: level on A3-A1, every other line high),
 *     already inside the 24-bit bus, so there is nothing to mask; the
 *     class is ESYNC because the cycle is VPA-terminated (F-IA7), which
 *     is why resolve_timed_cycle is NOT consulted - it would answer ROM,
 *     UNCONDITIONED, 2 CCK, the wrong class. is_write is 0 (a read
 *     cycle) and the width WORD (both strobes, UM Figure 5-11's note).
 *   - NO TRANSFER after it: the vector number is generated internally.
 *     So neither path_word_read nor any storage helper follows, and the
 *     bus-absent no-op is bus_cycle's own.
 */
am_status_t am_memory_iack_cycle(am_memory_t *memory, uint8_t level)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (level < 1u || level > 7u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return bus_cycle(memory, 0x00FFFFF0u | ((uint32_t)level << 1), 0,
                     AM_BUS_WIDTH_WORD, AM_BUS_ACCESS_ESYNC);
}

/* ------------------------------------------------------------------ */
/* The storage sextet - the untimed path (ADR-0015 Decision 3), now a  */
/* HOST API with the map underneath (ADR-0016 U6): it resolves through */
/* the same table, but on a non-storage target it does NOT silently    */
/* succeed - a silently discarded seed is a test that proves nothing.  */
/* ROM is writable ONLY through am_memory_load_rom; a storage write    */
/* into the ROM window is a seeding mistake and is reported.           */
/* ------------------------------------------------------------------ */

static int storage_readable(am_memory_region_kind_t k)
{
    return k == AM_MEMORY_REGION_CHIP || k == AM_MEMORY_REGION_ROM
        || k == AM_MEMORY_REGION_SLOW;
}

/* RAM the host path may seed: chip and slow - ROM only through
 * am_memory_load_rom (R0358 keeps R0355's asymmetry intact). */
static int storage_writable(am_memory_region_kind_t k)
{
    return k == AM_MEMORY_REGION_CHIP || k == AM_MEMORY_REGION_SLOW;
}

am_status_t am_memory_storage_read32(const am_memory_t *memory, uint32_t address,
                                      uint32_t *out_value)
{
    resolved_t r_high;
    resolved_t r_low;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r_high = resolve_cycle(address);
    r_low = resolve_cycle(address + 2u);
    if (!storage_readable(r_high.kind) || !storage_readable(r_low.kind)) {
        return AM_ERROR_INVALID_ARGUMENT; /* host API: non-storage read reported (ADR-0016 U6) */
    }
    *out_value = ((uint32_t)path_word_read(memory, address, 0) << 16)
               | (uint32_t)path_word_read(memory, address + 2u, 0);
    return AM_OK;
}

am_status_t am_memory_storage_write32(am_memory_t *memory, uint32_t address,
                                       uint32_t value)
{
    resolved_t r_high;
    resolved_t r_low;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r_high = resolve_cycle(address);
    r_low = resolve_cycle(address + 2u);
    if (!storage_writable(r_high.kind) || !storage_writable(r_low.kind)) {
        return AM_ERROR_INVALID_ARGUMENT; /* seeding outside RAM is a mistake, reported (R0358: chip or slow) */
    }
    path_word_write(memory, address, (uint16_t)((value >> 16) & 0xFFFFu), 0);
    path_word_write(memory, address + 2u, (uint16_t)(value & 0xFFFFu), 0);
    return AM_OK;
}

am_status_t am_memory_storage_read16(const am_memory_t *memory, uint32_t address,
                                      uint16_t *out_value)
{
    resolved_t r;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_readable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * R0586's return to Gate 3 (docs/gate3_record.txt section 30): an EVEN address takes both bytes from the window just resolved,
     * instead of resolving each byte again. The same two bytes path_word_read(..., 0) composes, by the table's own shape: every storage
     * row ends at an odd limit ($1FFFFF, $C7FFFF, $FFFFFF), so address + 1 is in the same row, and its offset is r.offset + 1 (the chip
     * row's AND $7FFFF cannot wrap an even offset's + 1; resolve_fold never answers a storage kind). The odd case keeps the per-byte
     * resolution, which is what a window's last byte needs. The CPU's queue peeks this function's status once per held word.
     */
    if ((address & 1u) == 0u) {
        resolved_t r_low = r;

        r_low.offset += 1u;
        *out_value = (uint16_t)(((uint16_t)storage_byte_read(memory, r) << 8) | (uint16_t)storage_byte_read(memory, r_low));
        return AM_OK;
    }
    *out_value = path_word_read(memory, address, 0);
    return AM_OK;
}

am_status_t am_memory_prefetch_read16(const am_memory_t *memory, uint32_t address,
                                      uint16_t *out_value)
{
    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0425 (ADR-0035): the opcode/prefetch value. TIMED resolver, so the
     * ROM overlay is honoured (the storage sextet's timed=0 does NOT
     * honour it - R0357/U10 - which is why the opcode consume cannot use
     * am_memory_storage_read16), but with NO bus_cycle: the fetch-ahead's
     * bus/slot cost is placed separately at the instruction tail. Mirrors
     * am_memory_read16's own value read (path_word_read(...,1)) minus the
     * charge.
     */
    /*
     * R0586's return to Gate 3 (docs/gate3_record.txt section 30): an EVEN address that the timed resolver maps to storage (chip, slow,
     * ROM, the overlay's ROM) takes both bytes from that one resolution. path_word_read(..., 1) would give the same two bytes: its
     * custom-register clause and each timed byte's custom and CIA clauses select only $DFF000-$DFF1FF and $A00000-$BFFFFF (A23-A21 = 101)
     * [R0591 (ADR-0016 A3): the register clauses now select the whole bank $DF0000-$DFFFFF; the premise is unchanged - the bank is a DEVICE row],
     * which no storage row and not the overlay ($000000-$03FFFF) contain, so it falls to storage_byte_read(resolve_timed_cycle(...)) for
     * both bytes; address + 1 stays in the same row (odd limits) and on the same side of the overlay test (an even address below $40000
     * plus one is below it), at r.offset + 1. Every other address keeps the composed path. Each word the CPU's queue holds is read here.
     */
    if ((address & 1u) == 0u) {
        resolved_t r = resolve_timed_cycle(memory, address);

        if (storage_readable(r.kind)) {
            resolved_t r_low = r;

            r_low.offset += 1u;
            *out_value = (uint16_t)(((uint16_t)storage_byte_read(memory, r) << 8) | (uint16_t)storage_byte_read(memory, r_low));
            return AM_OK;
        }
    }
    *out_value = path_word_read(memory, address, 1);
    return AM_OK;
}

am_status_t am_memory_storage_write16(am_memory_t *memory, uint32_t address,
                                       uint16_t value)
{
    resolved_t r;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_writable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    path_word_write(memory, address, value, 0);
    return AM_OK;
}

am_status_t am_memory_storage_read8(const am_memory_t *memory, uint32_t address,
                                     uint8_t *out_value)
{
    resolved_t r;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_readable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_value = storage_byte_read(memory, r);
    return AM_OK;
}

am_status_t am_memory_storage_write8(am_memory_t *memory, uint32_t address,
                                      uint8_t value)
{
    resolved_t r;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    r = resolve_cycle(address);
    if (!storage_writable(r.kind)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    storage_byte_write(memory, r, value);
    return AM_OK;
}
