/*
 * am_memory.h
 *
 * Memory subsystem boundary. R0002 - Machine Skeleton established this
 * as an architectural placeholder; R0003 - CPU Reset Sequence gave it
 * an interim 1 KB backing store sized to the MC68000 exception vector
 * table, explicitly documented as a stand-in for the historical Amiga
 * address map "until later Releases".
 *
 * R0355 - Memory System: The Historical Map IS that later Release
 * (ADR-0016, Accepted subject to ratification). am_memory_t is now the
 * historical address map of the reference Amiga 500 OCS configuration:
 *
 *   - TWO STORAGE WINDOWS: 512 KB chip RAM at $000000-$07FFFF and the
 *     256 KB System ROM at $FC0000-$FFFFFF (AHRM Appendix D, node00D3,
 *     research record F-M1). The interim store and its range check are
 *     RETIRED - AM_MEMORY_INTERIM_SIZE has no successor alias.
 *     [R0565 (ADR-0016 Amendment A1, RATIFIED 2026-11-22; CC-46): the
 *     chip window is decoded through $1FFFFF - $080000-$1FFFFF repeats
 *     the 512 KB at address AND $7FFFF, class ARBITRATED, for the CPU
 *     and the untimed storage helpers alike; the reset overlay stays at
 *     $000000-$03FFFF. H-M2 ("no mirrors") is re-decided for that range
 *     only.]
 *   - DEVICE WINDOWS AS NAMED PLACEHOLDERS: the CIA pages, the custom
 *     chip register block, the RTC and auto-config spaces decode to
 *     their documented windows, read as $0000 and ignore writes until
 *     the milestone that owns each claims it (ADR-0016 H-M3).
 *   - EVERYTHING ELSE IS UNMAPPED: reads return $0000, writes are
 *     ignored, status AM_OK - the disclosed convention for space the
 *     hardware decodes to nothing (ADR-0016 H-M1).
 *   - RESOLUTION IS PER 16-BIT CYCLE (ADR-0016 U1): every cycle masks
 *     its address to the physical 24 address bits (A23-A1 plus UDS/LDS
 *     - research record F-M5) and resolves its own window, so a 32-bit
 *     access can legally straddle two windows, and $FFFFFE wraps its
 *     second word to $000000 exactly as the 24-bit bus does.
 *
 * Consequently THE RANGE CHECK IS GONE: no address a caller can form
 * is "out of range" any more - it is a window, or it is the UNMAPPED
 * convention. Tests that need an accessor to FAIL use the test-local
 * -Wl,--wrap fault-injection harness (tests/machine/memfault.h), which
 * nothing in src/machine knows exists (Manifest Sec 15.7).
 *
 * R0352 - Machine Timing: The Timed Bus Path wired the six accessors
 * to the machine's clock (ADR-0015, Decisions 2 and 3). That contract
 * is unchanged: memory has TWO access paths over ONE backing store.
 *
 *   - THE SIX ACCESSORS BELOW ARE THE CPU'S BUS-CYCLE PATH. With a bus
 *     attached, each obtains a grant from the Machine Bus for every
 *     16-bit bus cycle it performs, and machine time advances
 *     accordingly. With no bus attached - NULL, the zero-init value -
 *     no time passes, which is the bench posture every subsystem-alone
 *     test suite uses. R0451 (ADR-0024 A1): the path has a SEVENTH
 *     timed entry, am_memory_iack_cycle - the autovectored interrupt
 *     acknowledge, one CPU-space ESYNC word cycle with no window and no
 *     transfer, under the same bench posture. The six remain the CPU's
 *     path for every access that addresses memory.
 *   - THE am_memory_storage_* SEXTET IS THE UNTIMED HOST PATH. It
 *     NEVER consults the bus. Since R0355 it is no longer
 *     byte-identical to the bench accessors - see its own block
 *     comment below for the deliberate asymmetry and its Sec 24.2
 *     disclosure.
 *
 * TIMING CLASS (R0356, closing R0355's disclosed interim): every
 * 16-bit cycle carries its window's ADR-0016 Decision 3 access class
 * to the bus. Chip RAM and the custom-register window are ARBITRATED
 * (the H-3 even-slot contention, custom registers by inference H-M7);
 * ROM (H-4's convention), placeholder devices and unmapped space are
 * UNCONDITIONED - an immediate 2-CCK grant that still counts in
 * cpu_word_cycles (U5). The CIA pages were UNCONDITIONED "until the E
 * clock exists" (H-M4); since R0408 (ADR-0024) they are ESYNC, and since
 * R0451 (ADR-0024 A1) the autovectored acknowledge is an ESYNC cycle too,
 * reached outside the window table (am_memory_iack_cycle). R0455
 * corrected this paragraph, which still gave the R0356 state.
 *
 * THE CONST CONTRACT, stated rather than left as an idiom (ADR-0015
 * Decision 2, obligation (b)), RESTATED at R0406 (ADR-0022's own
 * Consequences; design Sec 9) when the CIA windows went live, and
 * REWRITTEN at R0416 (ADR-0031 Decision 9) because this release retires
 * the half of it that was a TYPE property. Both earlier statements are
 * kept below their update rather than deleted, the way R0326's
 * quarantine trail is kept, because the first is still exactly true of
 * every `const am_memory_t *` that remains:
 *
 *   `const am_memory_t *` promises THE STORAGE IS NOT MODIFIED. It has
 *   never promised that MACHINE TIME STANDS STILL, and it does not
 *   promise that a DEVICE WINDOW IS UNCHANGED BY A READ.
 *
 *   A CPU read is a machine event: it occupies a bus slot and costs
 *   colour clocks whether or not it changes a byte. C's
 *   const-qualification of a pointer MEMBER protects the pointer, not
 *   the pointee, so the bus reachable through a `const am_memory_t *`
 *   is fully usable while the storage arrays remain fully protected -
 *   and the chipset reached through the same idiom is too.
 *
 *   DEVICE WINDOWS MAY CARRY DOCUMENTED READ SIDE EFFECTS, and two of
 *   them were live from R0406: reading a CIA's ICR clears its DATA
 *   register and releases /IRQ, and reading TOD's MSB latches all three
 *   TOD bytes (node0142, node013C). Those are the hardware's own
 *   semantics, not a leak in this contract.
 *
 * WHAT R0416 CHANGES, exactly and once: THE SIX TIMED ACCESSORS BELOW
 * ARE NO LONGER SPLIT BY CONSTNESS. am_memory_read8/16/32 join the
 * three writes in taking `am_memory_t *`, because a timed READ can now
 * cause a STORAGE WRITE: the cycle it asks the bus for advances machine
 * time, machine time ticks the chipset, and the chipset's disk channel
 * writes a word into chip RAM at its own DMA slot (ADR-0031 D3/D9 -
 * the model's first memory-writing DMA channel). Three of the FOURTEEN
 * signatures ADR-0031 D9 enumerates are here; the storage view threaded
 * to the chipset is a fourth family of them.
 *
 * SO THE STORAGE PROMISE NOW HOLDS BY DISCIPLINE, NOT BY TYPE, and
 * saying which is the whole point of rewriting this block rather than
 * quietly deleting a `const`:
 *
 *   - No caller may hold a `const am_memory_t *` and perform a TIMED
 *     access through it. That is now a compile error, which is the
 *     strongest form the guarantee can still take.
 *   - `am_memory_storage_write*` is called from ONE participant
 *     translation unit, am_chipset.c, and from nowhere else in
 *     src/machine/. tests/check_bus_discipline.sh's FOURTH check
 *     enforces it (M-12: built, not promised).
 *   - THE UNTIMED READ TRIO KEEPS ITS `const` UNCHANGED -
 *     am_memory_storage_read8/16/32 never consult the bus, so no
 *     amount of reading through them can move machine time or a DMA
 *     channel. That is why the sextet's two halves are typed
 *     differently and why observation (Sec 15.7) still has a
 *     provably read-only path.
 *   - AND THE NEW VISIBILITY IS DECLARED: am_memory_read16 performs
 *     its bus cycle BEFORE its own storage read, so a disk word
 *     written inside that cycle IS VISIBLE to the outer access of the
 *     same address. Impossible while the view was const; defensible
 *     because on hardware the DMA slot precedes the granted cycle; and
 *     stated here so nobody has to discover it (ADR-0031 D9, M-13).
 *
 * R0103's conclusion is RETIRED BY NAME by the same decision - see this
 * repository's CMakeLists.txt, where that release recorded it.
 */
#ifndef AMINDS_AM_MEMORY_H
#define AMINDS_AM_MEMORY_H

#include <stddef.h>
#include <stdint.h>
#include "aminds/am_status.h"

/*
 * The two storage windows of the reference A500 configuration
 * (ADR-0016 Decision 1; AHRM node00D3 via research record F-M1):
 * 512 KB chip RAM and the 256 KB System ROM at $FC0000. The sizes are
 * the source's, not tuning knobs. AM_MEMORY_INTERIM_SIZE (R0003) is
 * RETIRED with no compatibility alias - a caller still naming it is a
 * caller still assuming the interim model, and must be migrated, not
 * humoured.
 */
#define AM_MEMORY_CHIP_SIZE  (512u * 1024u)
#define AM_MEMORY_ROM_SIZE   (256u * 1024u)
#define AM_MEMORY_ROM_BASE   0xFC0000u

/*
 * The third storage window (R0358): 512 KB of A501 trapdoor slow RAM
 * at $C00000-$C7FFFF - the configuration Francesco ratified in
 * writing on 2026-08-24, activating the provision ADR-0016
 * Decision 1/7 already normed ("SLOW storage, ARBITRATED, when
 * configured"). ARBITRATED because it sits behind Agnus's arbitration
 * even though the custom chips cannot use it; invisible to them,
 * which is exactly why the ratification chose it over 1 MB of
 * contiguous chip RAM (a known portion of Kickstart-1.3-era software
 * assumes 512 KB chip and breaks otherwise - the recorded
 * motivation). $C80000-$D7FFFF stays UNMAPPED.
 */
#define AM_MEMORY_SLOW_SIZE  (512u * 1024u)
#define AM_MEMORY_SLOW_BASE  0xC00000u

/*
 * Forward declaration ONLY (ADR-0015 Alternative E3): am_memory.h does
 * not include am_bus.h, and am_bus.h does not include am_memory.h, so
 * there is no cycle at type level. Only am_memory.c, which must call
 * the bus, includes the bus header.
 *
 * R0406 adds the chipset on exactly the same terms (ADR-0022 D3): a
 * forward declaration here, the header included only by am_memory.c,
 * and a ONE-WAY arrow - memory calls into the CIA, the CIA never calls
 * anything. That is what keeps Memory -> Chipset -> Memory impossible
 * at type level as well as at call level.
 *
 * R0410 AMENDS THE SENTENCE ABOVE, AND NARROWLY (ADR-0026's Amends
 * record, a Manifest Sec 24.2 controlled redefinition). Its TYPE-LEVEL
 * HALF IS STILL TRUE and is not touched: no header here includes
 * another's, and am_chipset.h gains `struct am_memory;` as a FORWARD
 * DECLARATION and never includes am_memory.h - the ADR-0015
 * Alternative E3 shape, kept deliberately. Only the CALL-LEVEL half
 * moves: the arrow is no longer one-way. Agnus's bitplane fetch reads
 * chip storage from inside the per-CCK tick, through a view THREADED as
 * a call argument, so the call chain now forms - and TERMINATES,
 * because the fetch uses the untimed storage sextet, which cannot
 * re-enter the bus. The claim is termination, not impossibility, and
 * tests/check_bus_discipline.sh's third check is what keeps it true.
 */
struct am_bus;
struct am_chipset;
/*
 * R0409 (ADR-0025 Decision 2) adds the THIRD on identical terms, and one
 * extra term of its own: the pointer is CONST-QUALIFIED. Memory reads
 * the clock to compose the beam registers and may never advance it
 * (ADR-0013 Decision 3(d) - initiation is not ownership), so the arrow
 * is one-way AND read-only.
 */
struct am_timing;

typedef struct am_memory {
    int initialized;
    /*
     * The Machine Bus this memory's timed path consults, or NULL.
     *
     * NULL - the zero-init value - IS the bench posture: no bus, no
     * timing. A composed machine has this set from am_machine_init
     * onward and never unset; there is no detach operation, because a
     * machine that lost its bus would be a machine outside historical
     * time with nothing to say so.
     *
     * Wiring, not state (ADR-0015 Decision 8): set once, survives
     * am_memory_reset, and excluded from cross-instance state
     * comparisons whose helpers assert its topology instead.
     */
    struct am_bus *bus;
    /*
     * The custom chipset this memory routes its two CIA windows to, and
     * since R0407 addresses of the custom-register window as well -
     * Paula's four, and Agnus's four since R0409 - or NULL (R0406
     * ADR-0022 D3; R0407 ADR-0023 D2; R0409 ADR-0025 D1).
     *
     * NULL - the zero-init value - IS the bench posture, stated rather
     * than defaulted: with no chipset attached, $BFD000-$BFDFFF,
     * $BFE000-$BFEFFF and all EIGHT claimed addresses inside
     * $DFF000-$DFFFFF fall back to the DEVICE placeholder exactly as
     * they did before their Release claimed them (reads $00/$0000,
     * writes ignored). A composed machine has this set from
     * am_machine_init onward and never unset, exactly like `bus`.
     *
     * The beam pair $DFF004/$DFF006 needs the clock below IN ADDITION
     * to this pointer; either one absent and the two addresses keep the
     * placeholder.
     *
     * Wiring, not state (ADR-0015 Decision 8): set once, survives
     * am_memory_reset, and excluded from cross-instance state
     * comparisons whose helpers assert its topology instead.
     */
    struct am_chipset *chipset;
    /*
     * The master clock this memory composes the BEAM registers from, or
     * NULL (R0409, ADR-0025 Decision 2).
     *
     * NULL - the zero-init value - IS the bench posture, on exactly the
     * terms `bus` and `chipset` above state: with no clock attached,
     * $DFF004 (VPOSR) and $DFF006 (VHPOSR) fall back to the DEVICE
     * placeholder. Both attachments are required for the beam, and the
     * MIXED STATE - chipset attached, clock NULL, so $DFF002 answers
     * live while $DFF004 does not - has no hardware analogue at all.
     * That is not a hole: it is exactly what the test suites'
     * `machine_wiring_is_sound` predicate exists to exclude, which is
     * why ADR-0025 states the wiring obligation by PREDICATE and why
     * the predicate asserts pointer IDENTITY (`memory.timing ==
     * &machine.timing`) rather than mere non-NULL. The hazard is not an
     * absent clock; it is a DIFFERENT one, diverging from the clock the
     * bus arbitrated on.
     *
     * CONST, and it is the whole point of Alternative F's rejection: the
     * clock could have been reached through `bus->timing` without a
     * third attach, and that is precisely the two-hop implicit path
     * Manifest Sec 16.3 prohibits. One explicit const arrow at the one
     * wiring site costs one pointer and keeps every edge visible.
     *
     * Wiring, not state (ADR-0015 Decision 8): set once, survives
     * am_memory_reset, and excluded from cross-instance state
     * comparisons whose helpers assert its topology instead.
     */
    const struct am_timing *timing;
    /*
     * The reset ROM overlay (R0357, ADR-0016 Decisions 4/5; AHRM
     * node0171 via F-M2): while non-zero, the six TIMED accessors -
     * with or without a bus attached - decode $000000-$03FFFF to the
     * ROM image (one image, no repetition - H-M6) and ignore writes
     * there; the STORAGE SEXTET IGNORES IT ALWAYS (U10), so seeding
     * and observation keep talking to the chip RAM underneath.
     *
     * Asserted by am_memory_reset (power-on IS a reset). R0406 changes
     * WHO ELSE writes it (ADR-0022 Decision 6, discharging ADR-0016
     * Decision 5's obligation): the effective OVL level is now DERIVED
     * from CIA-A port A bit 0's pin, and memory - the owner of this
     * field per ADR-0016 D4 - re-derives it after any CIA-A PRA/DDRA
     * write that comes through its own byte path and applies it to
     * ITSELF. The CIA never calls memory. The RESET instruction no
     * longer touches this field either: it latches a CPU-visible pulse
     * that the machine consumes by resetting the chipset and
     * re-applying the derived level. (R0406 wrote "by resetting both
     * CIAs"; R0407 replaced those two calls with the ONE chipset entry
     * point, so external reset reaches Paula's registers too and the
     * machine stops selecting chip internals from outside the boundary
     * - ADR-0023 D6, Manifest Sec 14.2.)
     *
     * am_memory_set_overlay remains public and callers may still use it
     * directly - the harnesses' `am_memory_set_overlay(mem, 0)` on a
     * chipset-less bench memory is the same DISCLOSED bypass it always
     * was, and the CPU-only bench posture (no machine, no chipset, so
     * RESET's peripheral half simply does not exist) is covered by the
     * same note.
     */
    int overlay;
    unsigned char chip[AM_MEMORY_CHIP_SIZE]; /* $000000-$07FFFF */
    unsigned char rom[AM_MEMORY_ROM_SIZE];   /* $FC0000-$FFFFFF; read-only
                                              * on the timed path - loaded
                                              * only by am_memory_load_rom */
    unsigned char slow[AM_MEMORY_SLOW_SIZE]; /* $C00000-$C7FFFF (R0358) */
} am_memory_t;

/*
 * R0517 (ADR-0063 D2 (e), D5): THE WRITE TAP - one process-wide observer of
 * every chip- and slow-RAM byte store, installed by am_line_attach for the
 * barrier's hash. `kind` is the am_memory_region_kind_t value (chip or slow),
 * `offset` the byte offset within that array. NULL removes it. Process-wide,
 * not a field: the board image asserts sizeof(am_machine_t).
 */
void am_memory_set_write_tap(void (*tap)(void *ctx, int kind, uint32_t offset, uint8_t value), void *ctx);

/*
 * Initializes memory to a deterministic default state (all storage
 * bytes 0, no bus attached, no ROM image loaded, overlay OFF - the
 * overlay belongs to RESET, not to construction; see am_memory_reset).
 *
 * SIZE NOTE (ADR-0016 B2/C10; R0358): am_memory_t is now ~1.25 MB
 * (chip + ROM + slow). Host tests
 * keep stack instances (default host stack 8 MiB; the build guards
 * frame growth with -Wframe-larger-than). On the bare-metal target the
 * 16 KiB stack in link.ld means machine instances live in static
 * storage or .bss ONLY - never on a target stack.
 */
am_status_t am_memory_init(am_memory_t *memory);

/*
 * Resets memory to its defined reset state. Idempotent.
 *
 * Preserves the storage contents (RAM contents survive a CPU reset on
 * real hardware, and the ROM's contents are the ROM's) and the bus
 * attachment (wiring survives reset - ADR-0015 Decision 9).
 *
 * ASSERTS THE RESET OVERLAY (R0357, ADR-0016 Decision 4): power-on is
 * a reset, and at reset the hardware makes the System ROM respond at
 * $000000 until software dismisses it - so a composed am_machine_reset
 * performs the historical sequence with no extra step, and the CPU's
 * vector fetches at $0/$4 read the ROM image through the timed path.
 */
am_status_t am_memory_reset(am_memory_t *memory);

/*
 * Attaches a Machine Bus, turning the six accessors below into the
 * CPU's timed bus-cycle path (ADR-0015 Decision 2) - and, since R0451
 * (ADR-0024 A1), the seventh timed entry after them too:
 * am_memory_iack_cycle, the interrupt acknowledge.
 *
 * ALL WIRING IS PERFORMED BY am_machine_init, AND BY NOTHING ELSE
 * (ADR-0015 Decision 1) - am_machine_init is the one component that
 * already sees every subsystem, so making it the only wiring site is
 * what keeps the dependency graph acyclic and inspectable.
 *
 * Params: memory - must be initialized. bus - must be non-NULL;
 *         detaching is not an operation this model has.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_attach_bus(am_memory_t *memory, struct am_bus *bus);

/*
 * Attaches the custom chipset, turning the two CIA windows from DEVICE
 * placeholders into the real 8520 register files (R0406, ADR-0022
 * Decision 3). The decode this creates:
 *
 *   - $BFE000-$BFEFFF, ODD byte  -> CIA-A, register = A11-A8
 *   - $BFD000-$BFDFFF, EVEN byte -> CIA-B, register = A11-A8
 *   - a byte at the WRONG parity for its window selects no chip and
 *     resolves to the placeholder $00 - the same convention CC-1 gives
 *     the undriven lane of a word access, stated rather than invented
 *   - every other address bit inside a window is a documented
 *     don't-care (F-CC7 / node014B's partial decode)
 *   - [R0584 (ADR-0016 Amendment A2, RATIFIED 2026-12-10; CC-49): the two
 *     windows REPEAT across $A00000-$BFFFFF - with A23-A21 = 101, A13/A12 =
 *     (1,0) selects CIA-A's window and (0,1) CIA-B's, every other bit a
 *     don't-care (node014B); A13 = A12 is not folded and stays unmapped]
 *
 * The window bounds, their DEVICE class and their UNCONDITIONED timing
 * are untouched: E-synchronized access timing is deliberately NOT
 * modelled yet (ADR-0022 D7), which is a live, disclosed fidelity debt
 * from this Release forward - CIA-polling code runs measurably fast in
 * machine time until the E-sync release repays it (Sec 24.3).
 *
 * R0407 (ADR-0023 D2) attaches PAULA's interrupt registers on exactly
 * the same terms, through the same pointer and the same bench posture:
 *
 *   - $DFF01C INTENAR and $DFF01E INTREQR, READ only
 *   - $DFF09A INTENA  and $DFF09C INTREQ,  WRITE only
 *   - a word access resolves these BEFORE any byte composition, because
 *     the SET/CLR protocol must reach Paula whole; a byte READ takes the
 *     addressed lane and a byte WRITE is ignored (CC-7)
 *   - an access in the wrong direction, and every other address in the
 *     window, keeps the DEVICE placeholder (H-M2 applied to direction)
 *
 * That window's own row is unchanged - still DEVICE, still ARBITRATED
 * by inference H-M7, which those four live registers made an OBSERVABLE
 * hypothesis for the first time (R0409 takes them to eight, and makes
 * three of the eight compose their VALUE from the granted CCK).
 *
 * ALL WIRING IS PERFORMED BY am_machine_init, AND BY NOTHING ELSE
 * (ADR-0015 Decision 1), which is also what guarantees the attached
 * chipset is already initialized: it is initialized on the line above
 * its attachment.
 *
 * Params: memory - must be initialized. chipset - must be non-NULL;
 *         detaching is not an operation this model has.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_attach_chipset(am_memory_t *memory,
                                     struct am_chipset *chipset);

/*
 * Attaches the master clock, turning $DFF004 (VPOSR) and $DFF006
 * (VHPOSR) from DEVICE placeholders into the LIVE BEAM (R0409, ADR-0025
 * Decision 2). The decode this creates, on top of the chipset's:
 *
 *   - $DFF004 VPOSR and $DFF006 VHPOSR, READ only, and only when BOTH
 *     this pointer and `chipset` are attached - either one absent and
 *     the two addresses keep the window's placeholder
 *   - the values are composed by am_chipset_beam_read from hpos/vpos at
 *     the CCK the transfer happens on, and nothing is stored anywhere:
 *     the clock is the ONE owner of the counters (Manifest Sec 15.6)
 *   - $DFF02A VPOSW and $DFF02C VHPOSW are DELIBERATELY NOT CLAIMED
 *     (Decision 4): the counters are Master Machine Time's own, and a
 *     device-window write that rewrote them would let a memory access
 *     move machine time BACKWARDS. Trigger: A REAL CONSUMER - R0431
 *     narrowed it (ADR-0025 D4 as amended by ADR-0040 D4): the
 *     interlace work arrived and needed neither register, because the
 *     field mechanism never writes the counters.
 *     [R0565 (ADR-0025 Amendment A1 = ADR-0040 Amendment A1, RATIFIED
 *     2026-11-22): VPOSW's BIT 15 IS CLAIMED - the frame flop is not a
 *     counter. A word write with the bus and the clock attached sets
 *     LOF to bit 15 (class BEAM_WRITE, routed to am_bus_field_flop_write);
 *     V8 and VHPOSW stay unclaimed, for the reason above.]
 *
 * The window's own row is untouched - still DEVICE, still ARBITRATED by
 * inference H-M7, which the beam registers make consequential in a new
 * way: VHPOSR is the first register in this codebase whose VALUE depends
 * on WHEN the cycle is granted. The emergent, historically faithful
 * consequence is that a CPU-visible beam read always lands on an even
 * hpos, because "the 68000 uses only the even-numbered memory access
 * cycles" (F-AG3) - with ONE exception since R0496 (ADR-0036 A2,
 * convention C-BL22): an ODD slot the blitter RELEASED under the
 * nasty-off rule is CPU-eligible, so a beam read granted there returns
 * an ODD hpos. Demonstrated, not inferred: standing on $40 inside a
 * BLTPRI = 0 blit, a VHPOSR read is granted after three colour clocks
 * and reads $43. Without a blit running the sentence above stands
 * unchanged.
 *
 * ALL WIRING IS PERFORMED BY am_machine_init, AND BY NOTHING ELSE
 * (ADR-0015 Decision 1).
 *
 * Params: memory - must be initialized. timing - must be non-NULL;
 *         detaching is not an operation this model has.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_attach_timing(am_memory_t *memory,
                                    const struct am_timing *timing);

/*
 * Loads a System ROM image. Host-level and untimed: this models
 * inserting the ROM chip, not a bus transaction, and it is the ONLY
 * way to place bytes in the ROM window - the timed path ignores ROM
 * writes (H-M5) and the storage path rejects them (see the sextet).
 *
 * size > AM_MEMORY_ROM_SIZE is REJECTED, never truncated (ADR-0016
 * C7): a truncated ROM is a fabricated ROM. Copies `size` bytes to the
 * start of the window and zero-fills the remainder; size 0 (data may
 * then be NULL) clears the window.
 *
 * Params: memory - must be initialized. data - image bytes, non-NULL
 *         when size > 0. size - byte count, at most AM_MEMORY_ROM_SIZE.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_load_rom(am_memory_t *memory,
                               const unsigned char *data, uint32_t size);

/*
 * Sets or clears the reset ROM overlay (R0357 - see the field's own
 * doc comment above for the complete semantics and the disclosed
 * CIAA bypass). Any non-zero `active` stores 1.
 *
 * Params: memory - must be initialized.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_set_overlay(am_memory_t *memory, int active);

/*
 * THE SIX ACCESSORS BELOW ARE THE CPU'S BUS-CYCLE PATH (ADR-0015
 * Decision 3), decoding through the historical map (ADR-0016) - for
 * every access that addresses memory. R0451 (ADR-0024 A1) adds a
 * SEVENTH timed entry after them, am_memory_iack_cycle, for the one
 * CPU-space cycle the A500 issues; it decodes nothing and moves no data,
 * and its own contract follows the six. For each of the six:
 *
 *   - Validation is NULL/initialized ONLY, completed before the first
 *     bus cycle. The range check is RETIRED: every 32-bit address is
 *     accepted, masked per cycle to the physical 24 bits (F-M5), and
 *     resolved against the normative window table. A rejected call
 *     still advances no machine time - but the only rejections left on
 *     this path are host-API misuse (NULL, uninitialized), not
 *     addresses.
 *   - Byte and word accesses are ONE bus cycle. A 32-bit access is TWO
 *     bus cycles, LOW ADDRESS (the high-order word) FIRST, each
 *     obtaining its own grant and performing its own 16-bit transfer
 *     at that grant, and EACH masked and resolved independently
 *     (ADR-0016 U1) - at $FFFFFE the second word wraps to $000000.
 *     The layout is transcribed from the M68000 User's Manual
 *     Section 2; two grants rather than one deliberately declines to
 *     invent atomicity the hardware does not have.
 *   - If a bus cycle cannot be granted, the accessor propagates that
 *     status immediately and performs NO storage transfer for that
 *     cycle. For a 32-bit access whose SECOND cycle fails, the first
 *     word has already been transferred - the honest consequence of
 *     each cycle transferring at its own grant.
 *   - WHAT A CYCLE DOES depends on its resolved window: chip RAM
 *     transfers storage; ROM transfers storage on reads and SILENTLY
 *     IGNORES writes with AM_OK (H-M5 - hardware raises no exception
 *     for a ROM write, and neither does this path); DEVICE and
 *     UNMAPPED windows read $0000 per word ($00 per byte) and ignore
 *     writes with AM_OK (H-M3/H-M1).
 *
 * With no bus attached the decode and conventions above are identical;
 * only the grants (and machine time) disappear - the bench posture.
 *
 * No odd-address (alignment) check is performed: the Address Error
 * exception remains a documented, deliberately deferred gap (R0003's
 * "Known Architectural Gaps", unchanged by this release).
 */

/*
 * Reads a 32-bit big-endian value (MC68000 byte order: most
 * significant byte at the lowest address) starting at address.
 *
 * Params: memory - must be initialized.
 *         address - any 32-bit address; each word cycle masks it to
 *                   24 bits and resolves its own window (ADR-0016).
 *         out_value - receives the value on AM_OK. Unmodified otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL pointer),
 *          AM_ERROR_NOT_INITIALIZED, or a propagated bus status.
 */
am_status_t am_memory_read32(am_memory_t *memory, uint32_t address,
                              uint32_t *out_value);

/*
 * Writes a 32-bit big-endian value at address. Exists so callers
 * outside this module (tests, and real store instructions) can place
 * values into memory without reaching into the storage arrays
 * directly, per the Manifest's State Ownership Principle (Sec 15.6).
 *
 * Same masking, resolution and per-window conventions as
 * am_memory_read32; writes into ROM/DEVICE/UNMAPPED windows are
 * silently ignored (AM_OK) per H-M5/H-M3/H-M1.
 */
am_status_t am_memory_write32(am_memory_t *memory, uint32_t address,
                               uint32_t value);

/*
 * Reads a 16-bit big-endian value (MC68000 byte order) at address.
 * Introduced in R0004 - CPU Instruction Cycle: MC68000 opcode fetch is
 * always word-sized.
 *
 * Params: memory - must be initialized.
 *         address - any 32-bit address; masked to 24 bits, one cycle.
 *         out_value - receives the value on AM_OK. Unmodified otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL pointer),
 *          AM_ERROR_NOT_INITIALIZED, or a propagated bus status.
 */
am_status_t am_memory_read16(am_memory_t *memory, uint32_t address,
                              uint16_t *out_value);

/*
 * Writes a 16-bit big-endian value at address (State Ownership,
 * Manifest Sec 15.6). Same masking, resolution and per-window
 * conventions as am_memory_read16.
 */
am_status_t am_memory_write16(am_memory_t *memory, uint32_t address,
                               uint16_t value);

/*
 * Reads an 8-bit value at address. Introduced in R0027 - CPU Move: the
 * project's first byte-granular memory access. A single byte has no
 * endianness of its own, so there is no byte-order composition - a
 * direct storage read behind the resolver.
 *
 * Params: memory - must be initialized.
 *         address - any 32-bit address; masked to 24 bits, one cycle.
 *         out_value - receives the value on AM_OK. Unmodified otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL pointer),
 *          AM_ERROR_NOT_INITIALIZED, or a propagated bus status.
 */
am_status_t am_memory_read8(am_memory_t *memory, uint32_t address,
                             uint8_t *out_value);

/*
 * Writes an 8-bit value at address. R0309's MOVEP.W/.L handlers are
 * the first CPU handlers to call this directly, for MOVEP's genuinely
 * byte-interleaved transfer. Same masking, resolution and per-window
 * conventions as am_memory_read8.
 */
am_status_t am_memory_write8(am_memory_t *memory, uint32_t address,
                              uint8_t value);

/*
 * THE SEVENTH TIMED ENTRY: THE AUTOVECTORED INTERRUPT-ACKNOWLEDGE BUS
 * CYCLE (R0451, ADR-0024 Amendment A1, RATIFIED 2026-09-11).
 *
 * At an autovectored interrupt entry the MC68000 runs ONE word-strobed
 * read cycle in CPU space: it "places the level of the interrupt being
 * acknowledged on address bits A3-A1 and drives all other address lines
 * high" (M68000 User's Manual p. 5-10; Sec 3.1). On the A500 that cycle
 * is terminated by VPA, so it completes as an M6800 read cycle
 * synchronised to the E clock (UM Appendix B, p. B-4, Figure B-6). This
 * function issues exactly that one cycle, and nothing else:
 *
 *   - ADDRESS $FFFFF0 | level << 1: A23-A4 high, A3-A1 the level. Bit 0
 *     is 0 by representation - the 68000 has no A0 pin (Sec 3.1), the
 *     cycle is word-strobed, and every word cycle in this model is
 *     carried by its even word address (A1.2.1).
 *   - CLASS AM_BUS_ACCESS_ESYNC, fixed by the cycle's TERMINATION (VPA,
 *     research record F-IA7) and not by its address. That is why it does
 *     NOT go through the window table: $FFFFFx lies in ADR-0016's System
 *     ROM row, and resolving it would make it a 2-CCK UNCONDITIONED ROM
 *     read - silently the wrong class. CPU space is not a window
 *     (ADR-0016 D1/D2, as extended by A1).
 *   - NO WINDOW RESOLUTION AND NO STORAGE TRANSFER. The vector number is
 *     generated internally (UM p. 5-10), so ADR-0024 D4's transfer at the
 *     anchor is vacuous for this cycle. What it contributes is its
 *     duration - 5..9 CCK by the E phase it starts at, ADR-0024 D2's
 *     cost function unchanged - and the instant it ends.
 *
 * It is issued through the same internal timed path the six accessors
 * above use, so it counts in the bus's cpu_word_cycles, composes ON TOP
 * of the entry's documented total exactly as a CIA access composes on
 * top of an instruction's (ADR-0024 D4: the machine charges 20 + dur CCK
 * plus any chip-bus slot wait, the manual's 40 + L), and the bus trace
 * records it like any cycle: e_wait = its full duration, cck at the
 * anchor (A1.2.8 - the pair (address $FFFFFx, class ESYNC) identifies it,
 * and no memory access can produce that pair under ADR-0016's map). It
 * cannot select a CIA: A23-A21 are 111, not 101 (AHRM node014B), so it
 * has no device side effect.
 *
 * VALIDATION, all of it complete BEFORE machine time moves - the
 * accessors' contract, plus one argument:
 *   - memory NULL: AM_ERROR_INVALID_ARGUMENT;
 *   - memory not initialized: AM_ERROR_NOT_INITIALIZED;
 *   - level outside 1..7: AM_ERROR_INVALID_ARGUMENT. Rejected, never
 *     masked or clamped - ADR-0016 D3's posture for an access class.
 *     Three request lines encode 1..7; level 0 is "no interrupt request"
 *     and is never acknowledged.
 * With no bus attached it is a no-op returning AM_OK - the bench posture
 * every accessor above has. A bus failure is returned unchanged.
 *
 * ONE LEGITIMATE CALLER: am_cpu_request_autovector_interrupt, which
 * performs it at the entry's START, before the vector read (convention
 * C-IA1, placement P0, ADR-0024 A1.2.4). tests/check_bus_discipline.sh
 * forbids it in the participant translation units and confines every
 * call in src/machine/ to am_cpu.c.
 *
 * Params: memory - must be initialized.
 *         level - the interrupt level being acknowledged, 1..7.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL memory or a level
 *          outside 1..7), AM_ERROR_NOT_INITIALIZED, or a propagated bus
 *          status.
 */
am_status_t am_memory_iack_cycle(am_memory_t *memory, uint8_t level);

/*
 * The untimed storage path (ADR-0015 Decision 3): six functions that
 * NEVER consult the bus, whether one is attached or not. They exist
 * because three real callers must reach storage WITHOUT asking for a
 * bus slot:
 *
 *   - DMA participants, when they exist: the arbiter that scheduled a
 *     participant has already granted its slot, so re-requesting one
 *     would charge the same cycle twice;
 *   - composed-machine test seeding: preparing a machine's memory is
 *     not something the machine's clock should measure;
 *   - observation (Manifest Sec 15.7): reading state to check it must
 *     not change the state being checked.
 *
 * It is also the structural half of ADR-0015 Alternative E3: a path
 * that cannot re-enter the bus is what makes Memory -> Bus -> Chipset
 * -> Memory TERMINATE. R0410 is what changed that word from
 * "impossible" (ADR-0026's Amends record): until then no chipset
 * participant had a reason to reach storage and the chain could not
 * form at all; Agnus's bitplane fetch gives it one, and the chain is
 * safe because its last edge lands HERE, in a path with no way back to
 * the bus. `am_cpu.c` contains ZERO calls to this sextet - every CPU
 * access is a timed one - and the participant translation units
 * (am_chipset.c, am_cia.c) call NOTHING ELSE: no timed accessor, no
 * am_bus_* function. Both facts are enforced by
 * tests/check_bus_discipline.sh rather than by convention, the second
 * of them added by R0410 on the day the property became breakable.
 *
 * THE FIRST REAL DMA PARTICIPANT ARRIVED AT R0410, and it is what this
 * sextet's first bullet below was built for: "DMA participants, when
 * they exist". The fetch is OVERLAY-BLIND for the reason U10 gives -
 * the overlay is a PROCESSOR-address-space decode property, and Agnus
 * fetches physical chip RAM - and re-entrancy is safe by argument
 * rather than by luck: am_memory_storage_read16 is const on
 * am_memory_t, touches `initialized` and the storage arrays only, and
 * ADR-0015 D2's ordering (validation before the first bus cycle, grant
 * before transfer) means a nested fetch can never observe a partial
 * accessor.
 *
 * SINCE R0355 THIS SEXTET IS A HOST API WITH THE MAP UNDERNEATH, AND
 * IS DELIBERATELY NOT BYTE-IDENTICAL TO THE TIMED PATH'S CONVENTIONS
 * (ADR-0016 Decision 2, condition U6). Controlled redefinition under
 * Manifest Sec 24.2, disclosed per ADR-0016 U8 - this block amends
 * ADR-0015 Decision 3's original "byte-identical to the bench
 * behaviour" description:
 *
 *   - CHIP window: reads and writes are raw storage transfers.
 *   - ROM window: reads are raw storage; a WRITE returns
 *     AM_ERROR_INVALID_ARGUMENT and stores nothing. ROM is loaded by
 *     am_memory_load_rom alone; a seed aimed at ROM is a mistake in
 *     the test, and hiding it would prove nothing.
 *   - DEVICE / UNMAPPED windows: ANY access returns
 *     AM_ERROR_INVALID_ARGUMENT (no distinct enum member - this doc
 *     states the meaning). Where the TIMED path keeps hardware's
 *     silence (reads $0000, writes vanish, AM_OK), the HOST path
 *     reports, because its callers are seeding and observing tests: a
 *     silently discarded seed is a test that proves nothing. The
 *     asymmetry between the two paths is the point, not an accident.
 *
 * Same 24-bit masking and per-cycle window resolution as the timed
 * path; a 32-bit call whose two words resolve to different kinds
 * fails whole-call (nothing stored) unless BOTH words land in windows
 * this path accepts.
 */
am_status_t am_memory_storage_read8(const am_memory_t *memory, uint32_t address,
                                     uint8_t *out_value);
am_status_t am_memory_storage_read16(const am_memory_t *memory, uint32_t address,
                                      uint16_t *out_value);
am_status_t am_memory_storage_read32(const am_memory_t *memory, uint32_t address,
                                      uint32_t *out_value);

/*
 * R0425 (ADR-0035): the OPCODE / prefetch value read. It resolves through
 * the TIMED resolver (so it honours the ROM overlay, unlike the storage
 * sextet - R0357/U10) but performs NO bus cycle: the fetch-ahead's own
 * bus/slot placement is issued separately at the instruction tail. This
 * is what the prefetch model consumes an opcode word with - overlay-
 * correct, zero bus cost. Used only for the CPU's own opcode consume;
 * ordinary operand reads keep am_memory_read16.
 */
am_status_t am_memory_prefetch_read16(const am_memory_t *memory, uint32_t address,
                                      uint16_t *out_value);
am_status_t am_memory_storage_write8(am_memory_t *memory, uint32_t address,
                                      uint8_t value);
am_status_t am_memory_storage_write16(am_memory_t *memory, uint32_t address,
                                       uint16_t value);
am_status_t am_memory_storage_write32(am_memory_t *memory, uint32_t address,
                                       uint32_t value);

#endif /* AMINDS_AM_MEMORY_H */
