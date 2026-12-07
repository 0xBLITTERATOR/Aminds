/*
 * am_chipset.h
 *
 * Custom chipset subsystem boundary. R0002 - Machine Skeleton
 * established this as an architectural placeholder ONLY: it owned no
 * Agnus/Denise/Paula state and defined no OCS behavior.
 *
 * R0406 - CIA Implementation is the first Release of the Custom Chipset
 * milestone to put real device state behind that boundary: the two 8520
 * CIAs (ADR-0022). Agnus, Denise and Paula are still absent.
 *
 * R0407 - Interrupt Integration (ADR-0023) puts the first slice of PAULA
 * behind it: INTENA and INTREQ, the derived IPL level, and the PORTS/
 * EXTER wiring that connects the two CIAs' /IRQ lines to them. Agnus and
 * Denise are still absent, and so is every other Paula register.
 *
 * R0409 - Agnus Skeleton (ADR-0025) puts the first slice of AGNUS behind
 * it, and it is a SKELETON deliberately: Agnus proper is the beam and
 * the DMA arbiter, and the arbiter's clients - bitplanes, Copper,
 * blitter, sprites, audio, disk - do not exist yet. What can honestly be
 * claimed today is the beam made readable (VPOSR/VHPOSR, which READ the
 * master clock's own counters and store nothing), the DMA control
 * register with its documented SET/CLR protocol (gating nothing yet, and
 * saying so), and VERTB - the first custom-chip hardware interrupt
 * source - latched at the frame wrap. Denise is still absent.
 *
 * R0410 - Bitplane DMA (ADR-0026) gives DMACON its first subject: the
 * bitplane fetch engine. Twenty-five more Agnus registers arrive
 * (BPLCON0, the six 18-bit pointers, the two modulos, DDFSTRT/DDFSTOP,
 * DIWSTRT/DIWSTOP and the six BPLxDAT landing latches), the per-CCK
 * tick learns to read chip storage through a THREADED view, and the
 * bus's denial loop acquires its first real competitor. There is still
 * no Denise: the observables are the arbiter, the registers and the
 * latches, not pixels.
 *
 * R0411 - The Copper (ADR-0027) adds the machine's FIRST
 * GUEST-PROGRAMMABLE agent: a three-instruction processor whose lists
 * live in chip RAM, whose MOVEs drive the register classes above, and
 * whose WAIT/SKIP compare R0409's beam counters. Seven more addresses
 * (COPCON, the two 18-bit location-register pairs, the two jump
 * strobes), eight more scalars, and a SECOND real competitor in the
 * bus's denial loop - the Copper shares the 68000's own even slot class
 * (F-CP11) and outranks it (F-CP8).
 *
 * R0412 - Sprite DMA (ADR-0028) adds the machine's FIRST FIXED-GRID DMA
 * client: the eight sprite channels, two ODD slots each in the frozen
 * $15-$33 region (sprite n at $15+4n and $17+4n, ADR-0030 - slots the CPU and the
 * Copper never had, so the channels deny nobody and only the bitplane
 * engine denies THEM). Forty-eight more addresses (the eight 18-bit
 * pointer pairs, and SPRxPOS/SPRxCTL/SPRxDATA/SPRxDATB per channel),
 * fifty-six more scalars, and a three-state BEAM-DRIVEN machine per
 * channel. There is still no Denise: the observables are the fetches,
 * the registers, the pointers and the armed flag, not sprite pixels.
 *
 * R0413 - Audio DMA (ADR-0029) puts the machine's THIRD ENGINE CLASS
 * behind the boundary: the four audio channels, each one Figure 5-8's
 * own state machine clocked at CCK, each owning one ODD slot per line
 * ($0D+2x - R0414's transcription). They are the first clients that
 * RAISE A REQUEST and wait for it to be served, the first to count
 * period and length internally, and the FIRST TO BOTH WRITE AND READ
 * the interrupt latch (AUDxIR out on bits 7-10, AUDxIP in). Twenty-six
 * more addresses (six per channel plus ADKCON/ADKCONR), fifty-seven
 * more scalars, and the tick's first stage that runs BEFORE the
 * interrupt derivation instead of after it (ADR-0029 D7). There is no
 * audio OUTPUT device: the observables are the slot fetches, the
 * pointer cadence, the counters, the interrupts and the attach
 * dataflow - not sound.
 *
 * R0427 - Denise: the playfield serializer, the colour table and the
 * DISPLAY REPRESENTATION (ADR-0037) is the release the four entries
 * above kept deferring to. It puts the first slice of DENISE behind
 * this boundary and makes the machine PRODUCE PIXELS: the six BPLxDAT
 * latches become parallel-to-serial registers, BPLCON1/BPLCON2 and the
 * thirty-two colour registers arrive as live writes, DIWSTRT/DIWSTOP's
 * horizontal halves are finally consumed, BPLCON0's HOMOD and DBLPF
 * join HIRES and BPU as consumed fields, and den_tick emits one 12-bit
 * colour and one six-bit planar code per HIRES PIXEL PERIOD - four per
 * colour clock, the first per-CCK work in this model that scales with
 * pixels rather than with slots. The result is the machine's Display
 * Representation (Manifest Sec 21.3), the last completed scan line,
 * double-buffered and read through am_chipset_display_line. There is
 * still no sprite pixel, no priority and no collision (R0428/R0429),
 * and no physical output: the Platform Output milestone consumes what
 * this release produces.
 *
 * R0428 - Denise, part 2: THE SPRITE SERIALIZERS, ATTACHMENT, VIDEO
 * PRIORITY AND THE MERGE (ADR-0038) makes the eight channels R0412
 * fetches VISIBLE, and discharges the first two elements of F-SP11
 * together with the BPLCON2 half of its fourth. Per channel: a
 * horizontal comparator against HSTART on the SAME lores beam axis the
 * display window uses (convention C-DS1) and two parallel-to-serial
 * converters shifting once per LORES pixel whatever the playfield's
 * resolution. Per pair: the ATTACH bit of the odd channel's control
 * word, which turns two channels into one four-bit object. Per period:
 * the fixed inter-sprite priority, BPLCON2's five playfield placements
 * - the model's FIRST NON-TRANSITIVE RESOLVER, since the manual's own
 * worked case is PF1 in front of SP01 in front of PF2 in front of PF1
 * (node0159, Figure 7-3) - the display window's clip, and the merge
 * into den_line. The Display Representation gains a third buffer,
 * den_spr, one presence bit per channel per period, which R0429's
 * collision logic will read. No new register decodes and no new
 * constant enters the model. What is still missing is collision
 * (R0429) and physical output.
 *
 * R0429 - Denise, part 3: COLLISION DETECTION (ADR-0039) closes the
 * Denise phase and ADR-0028's F-SP11 list. Two registers and two u16
 * scalars: CLXCON $098 selects which bitplanes take part in the
 * playfield presence test and with what polarity, and whether a pair's
 * ODD sprite joins it; CLXDAT $00E accumulates the fifteen pairwise
 * collision bits of Table 7-3, one OR per HIRES PERIOD inside den_tick
 * after the sprite phase, and CLEARS ON READ. It is the model's FIRST
 * PIXEL-DERIVED, SOFTWARE-READABLE STATE - the one consequence of pixel
 * generation a program can observe - and the Denise window's FIRST
 * read-and-clear register: the READ_EFFECT class R0416 created for
 * DSKBYTR gains its second and only other member. No buffer is added
 * and no engine moves; the inputs are the period's own planar code and
 * sprite presence, consumed where they are computed. One standing fact
 * rides with it: an unprogrammed machine's window is OPEN and its
 * CLXCON is 0, so CLXDAT reads $0001 from reset onward. What is still
 * missing is physical output.
 *
 * R0431 - INTERLACE TIMING (ADR-0040) is the last item of the
 * milestone's chipset work, and almost none of it lands in this file:
 * the mechanism is the MASTER CLOCK's (am_timing.h's three flops - the
 * LACE request, the field flop LOF and the NTSC line flop). What is
 * here is the one bit that crosses the boundary - BPLCON0's LACE,
 * exposed by am_chipset_interlace_enabled below and published to the
 * clock by the bus at step (0) of every colour clock (ADR-0015 Decision
 * 4 as amended) - and the VPOSR composition, whose LOF bit now comes
 * from the field flop through am_timing_field_is_long instead of the
 * constant 0 interpretation I-6 fixed at R0409. No engine changes, no
 * register decode is added, and no field joins am_chipset_t.
 */
#ifndef AMINDS_AM_CHIPSET_H
#define AMINDS_AM_CHIPSET_H

#include <stdint.h>
#include "aminds/am_status.h"
#include "aminds/am_cia.h"

/*
 * THE CLAIMED CUSTOM REGISTERS - four at R0407 (ADR-0023 Decision 2),
 * EIGHT since R0409 (ADR-0025 Decision 1) - as a register SELECT the way
 * am_cia.h spells the 8520's A11-A8 select. Memory decodes addresses to
 * one of these and calls one of the three entry points below; the
 * protocol, the masks and the derivation are the chips' own, behind this
 * boundary (Manifest Sec 14.2).
 *
 * Each address responds in its DOCUMENTED DIRECTION ONLY, so the read
 * selects and the write selects are distinct values rather than one
 * register with two access modes: reading a write-only select or writing
 * a read-only one is a caller routing defect and is rejected, never
 * masked - the contract am_cia_read already gives a select above 15. The
 * memory decode never produces such a pair; it resolves a direction
 * mismatch to the window's placeholder before it gets here.
 *
 * ONE SELECT SPACE, THREE ENTRY POINTS (R0409): the two beam selects sit
 * in this same enumeration rather than in one of their own, so that
 * handing a beam select to am_chipset_custom_read - or an interrupt
 * select to am_chipset_beam_read - is DETECTED rather than silently
 * answering a different register. A second, overlapping select space
 * would have made those two mistakes indistinguishable from correct
 * calls.
 *
 * R0410 (ADR-0026 Decision 1) adds TWENTY-FIVE, all WRITE-ONLY - the
 * whole of Agnus's fetch machinery in F-BP1's A column, plus the six
 * landing latches. They join THIS enumeration and am_chipset_custom_write
 * rather than getting an entry point of their own (Alternative F,
 * rejected: two write entry points for one window would force the memory
 * decode to know which chip internals live where - the Sec 14.2 leak the
 * CIA shape avoided). What they get instead is a CLASS inside the
 * existing switch: see am_chipset_custom_write's own contract below.
 *
 * THE TWELVE POINTER HALVES ARE DELIBERATELY CONTIGUOUS AND PAIRED
 * (PTH then PTL, plane 1 through plane 6), because the composition
 * itself is index arithmetic on that order; the six BPLxDAT selects are
 * contiguous for the same reason. Nothing else in the enumeration
 * depends on its own numeric value.
 *
 * BPLCON1 $102 and BPLCON2 $104 WERE NOT HERE from R0410 to R0426, and
 * their absence was a decision (ADR-0026 D1): F-BP1's own chip column
 * marks them D - Denise's - and a stored-but-meaningless register is the
 * machinery-pretending-to-work smell Manifest Sec 7.2 exists to prevent.
 * They kept the window's placeholder until Denise decided their
 * semantics, and R0427 IS that release (ADR-0037 D2): both are claimed
 * below, stored whole, and CONSUMED by den_tick - PF1H/PF2H as the
 * playfield scroll delays, PF2PRI as dual-playfield priority. The rule
 * did not change; the release that satisfies it arrived.
 */
enum {
    AM_CHIPSET_CUSTOM_INTENAR = 0,   /* $DFF01C, read  - Paula (R0407) */
    AM_CHIPSET_CUSTOM_INTREQR = 1,   /* $DFF01E, read  - Paula (R0407) */
    AM_CHIPSET_CUSTOM_INTENA  = 2,   /* $DFF09A, write - Paula (R0407) */
    AM_CHIPSET_CUSTOM_INTREQ  = 3,   /* $DFF09C, write - Paula (R0407) */
    AM_CHIPSET_CUSTOM_DMACONR = 4,   /* $DFF002, read  - Agnus (R0409) */
    AM_CHIPSET_CUSTOM_DMACON  = 5,   /* $DFF096, write - Agnus (R0409) */
    AM_CHIPSET_CUSTOM_VPOSR   = 6,   /* $DFF004, read  - Agnus (R0409),
                                      * am_chipset_beam_read ONLY */
    AM_CHIPSET_CUSTOM_VHPOSR  = 7,   /* $DFF006, read  - Agnus (R0409),
                                      * am_chipset_beam_read ONLY */

    /* R0410 (ADR-0026 D1) - the fetch machinery, all write-only. */
    AM_CHIPSET_CUSTOM_DIWSTRT = 8,   /* $DFF08E, write - Agnus (R0410) */
    AM_CHIPSET_CUSTOM_DIWSTOP = 9,   /* $DFF090, write - Agnus (R0410) */
    AM_CHIPSET_CUSTOM_DDFSTRT = 10,  /* $DFF092, write - Agnus (R0410) */
    AM_CHIPSET_CUSTOM_DDFSTOP = 11,  /* $DFF094, write - Agnus (R0410) */
    AM_CHIPSET_CUSTOM_BPLCON0 = 12,  /* $DFF100, write - Agnus (R0410) */
    AM_CHIPSET_CUSTOM_BPL1MOD = 13,  /* $DFF108, write - Agnus (R0410) */
    AM_CHIPSET_CUSTOM_BPL2MOD = 14,  /* $DFF10A, write - Agnus (R0410) */

    /* The twelve pointer halves: PTH, PTL, plane by plane. CONTIGUOUS
     * and PAIRED - am_chipset_custom_write derives the plane and the
     * half from (select - BPL1PTH). */
    AM_CHIPSET_CUSTOM_BPL1PTH = 15,  /* $DFF0E0 */
    AM_CHIPSET_CUSTOM_BPL1PTL = 16,  /* $DFF0E2 */
    AM_CHIPSET_CUSTOM_BPL2PTH = 17,  /* $DFF0E4 */
    AM_CHIPSET_CUSTOM_BPL2PTL = 18,  /* $DFF0E6 */
    AM_CHIPSET_CUSTOM_BPL3PTH = 19,  /* $DFF0E8 */
    AM_CHIPSET_CUSTOM_BPL3PTL = 20,  /* $DFF0EA */
    AM_CHIPSET_CUSTOM_BPL4PTH = 21,  /* $DFF0EC */
    AM_CHIPSET_CUSTOM_BPL4PTL = 22,  /* $DFF0EE */
    AM_CHIPSET_CUSTOM_BPL5PTH = 23,  /* $DFF0F0 */
    AM_CHIPSET_CUSTOM_BPL5PTL = 24,  /* $DFF0F2 */
    AM_CHIPSET_CUSTOM_BPL6PTH = 25,  /* $DFF0F4 */
    AM_CHIPSET_CUSTOM_BPL6PTL = 26,  /* $DFF0F6 */

    /* The six landing latches, contiguous. Write-only here AND on the
     * hardware, and CPU-writable by the source's own statement: they
     * "may also be written by either microprocessor" (F-BP1). */
    AM_CHIPSET_CUSTOM_BPL1DAT = 27,  /* $DFF110 */
    AM_CHIPSET_CUSTOM_BPL2DAT = 28,  /* $DFF112 */
    AM_CHIPSET_CUSTOM_BPL3DAT = 29,  /* $DFF114 */
    AM_CHIPSET_CUSTOM_BPL4DAT = 30,  /* $DFF116 */
    AM_CHIPSET_CUSTOM_BPL5DAT = 31,  /* $DFF118 */
    AM_CHIPSET_CUSTOM_BPL6DAT = 32,  /* $DFF11A */

    /*
     * R0411 (ADR-0027 Decision 1) adds SEVEN. Five are ordinary
     * write-only selects; the last two are a THIRD DIRECTION CATEGORY -
     * the STROBE class, which responds to ANY access, read or write.
     * See am_chipset_custom_decode below for the class attribute and
     * am_chipset_custom_strobe for what a strobe does.
     *
     * COP1LCH/L and COP2LCH/L are CONTIGUOUS AND PAIRED for the reason
     * the twelve bitplane pointer halves are: they compose an 18-bit
     * pointer in exactly BPLxPT's shape (bits 18:16 from H, 15:1 from
     * L, bit 0 forced), and am_chipset_custom_write derives the
     * register and the half from (select - COP1LCH).
     *
     * COPINS $DFF08C is NOT here, and that is Decision 1's sourced
     * refusal: node002A calls it "a dummy address that is generated by
     * the Copper whenever it is loading instructions into its own
     * instruction register" - bus traffic the Copper emits, not a
     * register anyone writes. The instruction register itself is
     * internal Copper state (cop_ir1/cop_ir2 below).
     */
    AM_CHIPSET_CUSTOM_COPCON  = 33,  /* $DFF02E, write - Agnus (R0411) */
    AM_CHIPSET_CUSTOM_COP1LCH = 34,  /* $DFF080, write */
    AM_CHIPSET_CUSTOM_COP1LCL = 35,  /* $DFF082, write */
    AM_CHIPSET_CUSTOM_COP2LCH = 36,  /* $DFF084, write */
    AM_CHIPSET_CUSTOM_COP2LCL = 37,  /* $DFF086, write */
    AM_CHIPSET_CUSTOM_COPJMP1 = 38,  /* $DFF088, STROBE - ANY access */
    AM_CHIPSET_CUSTOM_COPJMP2 = 39,  /* $DFF08A, STROBE - ANY access */

    /*
     * R0412 (ADR-0028 Decision 3) adds FORTY-EIGHT, all WRITE-ONLY -
     * the whole of F-SP2's sprite map, in the source's own address
     * order. They join THIS enumeration and am_chipset_custom_write for
     * the reason R0410's twenty-five did: one window, one write entry
     * point, and the memory decode never learns which chip internals
     * live where (Manifest Sec 14.2).
     *
     * THE SIXTEEN POINTER HALVES ARE CONTIGUOUS AND PAIRED, PTH then
     * PTL, sprite 0 through sprite 7 - BPLxPT's and COPxLC's exact
     * shape (F-SP7), so am_chipset_custom_write derives the channel and
     * the half from (select - SPR0PTH) with no new mechanism.
     *
     * THE THIRTY-TWO CONTROL/DATA SELECTS ARE CONTIGUOUS AND GROUPED IN
     * FOURS - POS, CTL, DATA, DATB for sprite 0, then sprite 1, and so
     * on - which is exactly F-SP2's own address order ($140 + 8x, then
     * +2, +4, +6). The channel is (select - SPR0POS) >> 2 and the
     * register is (select - SPR0POS) & 3, and the sprite DMA engine
     * composes a select from that same arithmetic when it writes a
     * fetched word: one dispatch, three writers (ADR-0028 D3).
     *
     * WHY THE FOUR ARE ALL HERE, including the two F-SP2's chip column
     * marks Denise's (SPRxDATA/SPRxDATB): the chip-column rule ADR-0028
     * states once - a register is modelled in the chipset when AGNUS'S
     * OWN DMA WRITES IT, BPLxDAT's exact precedent, and node00CF calls
     * these two "holding registers for the data obtained by DMA
     * cycles". A pure-Denise CONTROL register with no Agnus writer
     * stayed absent until the release that CONSUMED it arrived: R0427
     * (ADR-0037 D2) claims BPLCON1/2 and the thirty-two colour
     * registers because den_tick reads them, and R0429 (ADR-0039 D2)
     * claims CLXCON/CLXDAT because den_collide reads one and the
     * read-effect path answers the other. The rule is unchanged - a
     * register is modelled when something in the model uses it - and
     * with those two the rule's whole Denise-side example list is now
     * historical.
     */
    AM_CHIPSET_CUSTOM_SPR0PTH = 40,  /* $DFF120 */
    AM_CHIPSET_CUSTOM_SPR0PTL = 41,  /* $DFF122 */
    AM_CHIPSET_CUSTOM_SPR1PTH = 42,  /* $DFF124 */
    AM_CHIPSET_CUSTOM_SPR1PTL = 43,  /* $DFF126 */
    AM_CHIPSET_CUSTOM_SPR2PTH = 44,  /* $DFF128 */
    AM_CHIPSET_CUSTOM_SPR2PTL = 45,  /* $DFF12A */
    AM_CHIPSET_CUSTOM_SPR3PTH = 46,  /* $DFF12C */
    AM_CHIPSET_CUSTOM_SPR3PTL = 47,  /* $DFF12E */
    AM_CHIPSET_CUSTOM_SPR4PTH = 48,  /* $DFF130 */
    AM_CHIPSET_CUSTOM_SPR4PTL = 49,  /* $DFF132 */
    AM_CHIPSET_CUSTOM_SPR5PTH = 50,  /* $DFF134 */
    AM_CHIPSET_CUSTOM_SPR5PTL = 51,  /* $DFF136 */
    AM_CHIPSET_CUSTOM_SPR6PTH = 52,  /* $DFF138 */
    AM_CHIPSET_CUSTOM_SPR6PTL = 53,  /* $DFF13A */
    AM_CHIPSET_CUSTOM_SPR7PTH = 54,  /* $DFF13C */
    AM_CHIPSET_CUSTOM_SPR7PTL = 55,  /* $DFF13E */

    /* Four per channel, in address order: $140+8x, $142+8x,
     * $144+8x, $146+8x (F-SP2). A CTL write DISARMS and a DATA
     * write ARMS - side effects that live in the write path, so
     * CPU, Copper and the channel's own DMA writes share one
     * spelling (F-SP9; ADR-0028 D3 / Alternative D). */
    AM_CHIPSET_CUSTOM_SPR0POS  = 56,   /* $DFF140 */
    AM_CHIPSET_CUSTOM_SPR0CTL  = 57,   /* $DFF142 */
    AM_CHIPSET_CUSTOM_SPR0DATA = 58,   /* $DFF144 */
    AM_CHIPSET_CUSTOM_SPR0DATB = 59,   /* $DFF146 */
    AM_CHIPSET_CUSTOM_SPR1POS  = 60,   /* $DFF148 */
    AM_CHIPSET_CUSTOM_SPR1CTL  = 61,   /* $DFF14A */
    AM_CHIPSET_CUSTOM_SPR1DATA = 62,   /* $DFF14C */
    AM_CHIPSET_CUSTOM_SPR1DATB = 63,   /* $DFF14E */
    AM_CHIPSET_CUSTOM_SPR2POS  = 64,   /* $DFF150 */
    AM_CHIPSET_CUSTOM_SPR2CTL  = 65,   /* $DFF152 */
    AM_CHIPSET_CUSTOM_SPR2DATA = 66,   /* $DFF154 */
    AM_CHIPSET_CUSTOM_SPR2DATB = 67,   /* $DFF156 */
    AM_CHIPSET_CUSTOM_SPR3POS  = 68,   /* $DFF158 */
    AM_CHIPSET_CUSTOM_SPR3CTL  = 69,   /* $DFF15A */
    AM_CHIPSET_CUSTOM_SPR3DATA = 70,   /* $DFF15C */
    AM_CHIPSET_CUSTOM_SPR3DATB = 71,   /* $DFF15E */
    AM_CHIPSET_CUSTOM_SPR4POS  = 72,   /* $DFF160 */
    AM_CHIPSET_CUSTOM_SPR4CTL  = 73,   /* $DFF162 */
    AM_CHIPSET_CUSTOM_SPR4DATA = 74,   /* $DFF164 */
    AM_CHIPSET_CUSTOM_SPR4DATB = 75,   /* $DFF166 */
    AM_CHIPSET_CUSTOM_SPR5POS  = 76,   /* $DFF168 */
    AM_CHIPSET_CUSTOM_SPR5CTL  = 77,   /* $DFF16A */
    AM_CHIPSET_CUSTOM_SPR5DATA = 78,   /* $DFF16C */
    AM_CHIPSET_CUSTOM_SPR5DATB = 79,   /* $DFF16E */
    AM_CHIPSET_CUSTOM_SPR6POS  = 80,   /* $DFF170 */
    AM_CHIPSET_CUSTOM_SPR6CTL  = 81,   /* $DFF172 */
    AM_CHIPSET_CUSTOM_SPR6DATA = 82,   /* $DFF174 */
    AM_CHIPSET_CUSTOM_SPR6DATB = 83,   /* $DFF176 */
    AM_CHIPSET_CUSTOM_SPR7POS  = 84,   /* $DFF178 */
    AM_CHIPSET_CUSTOM_SPR7CTL  = 85,   /* $DFF17A */
    AM_CHIPSET_CUSTOM_SPR7DATA = 86,   /* $DFF17C */
    AM_CHIPSET_CUSTOM_SPR7DATB = 87,   /* $DFF17E */

    /*
     * R0413 (ADR-0029 Decision 5) adds TWENTY-SIX - the whole of
     * F-AU2's audio map plus Paula's audio/disk/UART control register in
     * both directions. Twenty-four join the direct-register class of
     * am_chipset_custom_write for the reason R0410's twenty-five and
     * R0412's forty-eight did (one window, one write entry point,
     * Manifest Sec 14.2); ADKCON joins the SET/CLR class, and ADKCONR is
     * the FIRST READ SELECT this window has gained since R0409.
     *
     * THE TWENTY-FOUR ARE CONTIGUOUS AND GROUPED IN SIXES - LCH, LCL,
     * LEN, PER, VOL, DAT for channel 0, then channel 1, and so on -
     * which is exactly F-AU2's own address order ($0A0 + 16x, then +2,
     * +4, +6, +8, +10). The channel is (select - AUD0LCH) / 6 and the
     * register is (select - AUD0LCH) % 6, and the audio engine composes
     * a select from that same arithmetic when it delivers a fetched
     * word: one dispatch, three writers (ADR-0029 D5, R0412 D3's
     * precedent).
     *
     * THE TWO POINTER HALVES PER CHANNEL COMPOSE in BPLxPT's exact
     * shape (F-AU2/F-14, ADR-0029 D1): LCH bits 18:16, LCL bits 15:1,
     * bit 0 forced 0 - the same spelling for the fourth time, which is
     * what lets sinewave.asm's own `MOVE.L a1,AUD0LCH(a0)` long-word
     * idiom (node02D9) work through the existing two-word path with no
     * new mechanism.
     *
     * AUDxDAT IS NOT AN ORDINARY STORE, and that is the release's
     * central write-path decision (ADR-0029 D5, the SPRxCTL/SPRxDATA
     * precedent): a write to it is THE MACHINE'S OWN EVENT - it reloads
     * the holding latch, and with the channel idle and its interrupt
     * clear it ENTERS THE MAIN LOOP (the 000->010 arc, direct mode).
     * The DMA engine's own delivered words go through the same case, so
     * CPU, Copper and DMA share one spelling.
     */
    AM_CHIPSET_CUSTOM_AUD0LCH = 88,    /* $DFF0A0 */
    AM_CHIPSET_CUSTOM_AUD0LCL = 89,    /* $DFF0A2 */
    AM_CHIPSET_CUSTOM_AUD0LEN = 90,    /* $DFF0A4 */
    AM_CHIPSET_CUSTOM_AUD0PER = 91,    /* $DFF0A6 */
    AM_CHIPSET_CUSTOM_AUD0VOL = 92,    /* $DFF0A8 */
    AM_CHIPSET_CUSTOM_AUD0DAT = 93,    /* $DFF0AA */
    AM_CHIPSET_CUSTOM_AUD1LCH = 94,    /* $DFF0B0 */
    AM_CHIPSET_CUSTOM_AUD1LCL = 95,    /* $DFF0B2 */
    AM_CHIPSET_CUSTOM_AUD1LEN = 96,    /* $DFF0B4 */
    AM_CHIPSET_CUSTOM_AUD1PER = 97,    /* $DFF0B6 */
    AM_CHIPSET_CUSTOM_AUD1VOL = 98,    /* $DFF0B8 */
    AM_CHIPSET_CUSTOM_AUD1DAT = 99,    /* $DFF0BA */
    AM_CHIPSET_CUSTOM_AUD2LCH = 100,   /* $DFF0C0 */
    AM_CHIPSET_CUSTOM_AUD2LCL = 101,   /* $DFF0C2 */
    AM_CHIPSET_CUSTOM_AUD2LEN = 102,   /* $DFF0C4 */
    AM_CHIPSET_CUSTOM_AUD2PER = 103,   /* $DFF0C6 */
    AM_CHIPSET_CUSTOM_AUD2VOL = 104,   /* $DFF0C8 */
    AM_CHIPSET_CUSTOM_AUD2DAT = 105,   /* $DFF0CA */
    AM_CHIPSET_CUSTOM_AUD3LCH = 106,   /* $DFF0D0 */
    AM_CHIPSET_CUSTOM_AUD3LCL = 107,   /* $DFF0D2 */
    AM_CHIPSET_CUSTOM_AUD3LEN = 108,   /* $DFF0D4 */
    AM_CHIPSET_CUSTOM_AUD3PER = 109,   /* $DFF0D6 */
    AM_CHIPSET_CUSTOM_AUD3VOL = 110,   /* $DFF0D8 */
    AM_CHIPSET_CUSTOM_AUD3DAT = 111,   /* $DFF0DA */
    AM_CHIPSET_CUSTOM_ADKCON  = 112,   /* $DFF09E, write - Paula (R0413) */
    AM_CHIPSET_CUSTOM_ADKCONR = 113,   /* $DFF010, read  - Paula (R0413) */

    /*
     * R0416 (ADR-0031 Decision 6) adds SEVEN - the whole of F-DK1's
     * disk map, node0060's own address order. Five join the
     * direct-register class of am_chipset_custom_write for the reason
     * every block above did (one window, one write entry point,
     * Manifest Sec 14.2); the two READ selects are where this release
     * is genuinely new.
     *
     * THE TWO POINTER HALVES COMPOSE in BPLxPT's exact shape (F-DK1,
     * ADR-0031 D1) - PTH bits 18:16, PTL bits 15:1, bit 0 forced 0 -
     * the same spelling for the FIFTH time, which is what lets a
     * program's own long-word `MOVE.L` into DSKPTH work through the
     * existing two-word path with no new mechanism. They are declared
     * contiguous and paired because the composition is index
     * arithmetic on that order.
     *
     * DSKLEN IS NOT AN ORDINARY STORE, and that is the release's
     * central write-path decision (ADR-0031 D1/D6, the AUDxDAT and
     * SPRxCTL precedents): the write carries node0192's own
     * DOUBLE-WRITE ARMING INTERLOCK, and it carries it in the ONE
     * dispatch so that the CPU and a Copper MOVE arm by exactly the
     * same rule.
     *
     * DSKBYTR $01A IS THE FIRST REGISTER IN THIS MODEL WITH BOTH A
     * READABLE VALUE AND A READ SIDE EFFECT (ADR-0031 D6, attempt 1's
     * B-2). A strobe has no value, so COPJMP could not raise the
     * question; DSKBYT is "cleared by reading this register"
     * (node0193) while the other four fields still have to be
     * composed and returned. It therefore gets the STROBE-SHAPED
     * ROUTE - its own class below, its own non-const chipset entry
     * point, called from memory's const read path exactly as the
     * strobe is - and am_chipset_custom_read's const contract stays
     * intact.
     *
     * DSKDATR $008 is a PLAIN read select of the data buffer, and
     * that is CONVENTION CC-27, a MODELLED DIVERGENCE FROM A SOURCED
     * STATEMENT rather than a silence being filled: node0060's own
     * legend marks it "ER - Early read ... These transfers are
     * initiated by Agnus timing, rather than a read address on the
     * destination address bus", with the "&" code "Register used by
     * DMA channel only". The source says the address exists FOR
     * Agnus's DMA timing and is DMA-only; it does not state what a
     * CPU read returns. The model returns `dsk_dat` - deterministic,
     * the buffer the address names - rather than inventing bus noise.
     * Row; trigger: hardware evidence of a CPU read of $008.
     */
    AM_CHIPSET_CUSTOM_DSKPTH  = 114,   /* $DFF020, write - Agnus (R0416) */
    AM_CHIPSET_CUSTOM_DSKPTL  = 115,   /* $DFF022, write - Agnus (R0416) */
    AM_CHIPSET_CUSTOM_DSKLEN  = 116,   /* $DFF024, write - Paula (R0416) */
    AM_CHIPSET_CUSTOM_DSKDAT  = 117,   /* $DFF026, write - Paula (R0416) */
    AM_CHIPSET_CUSTOM_DSKSYNC = 118,   /* $DFF07E, write - Paula (R0416) */
    AM_CHIPSET_CUSTOM_DSKBYTR = 119,   /* $DFF01A, READ EFFECT   (R0416) */
    AM_CHIPSET_CUSTOM_DSKDATR = 120,   /* $DFF008, read  - CC-27 (R0416) */

    /*
     * R0417 (ADR-0032 Decision 6) adds THREE - the whole of F-SR1's
     * serial map, node003D/node003E's own addresses. The two write
     * selects join the direct-register class of am_chipset_custom_write
     * for the reason every block above did (one window, one write entry
     * point, Manifest Sec 14.2); the read select is a PLAIN read and
     * goes to am_chipset_custom_read, where a read select belongs.
     *
     * SERDAT $030 IS NOT AN ORDINARY STORE, and that is this release's
     * write-path decision (ADR-0032 D2, the AUDxDAT/DSKLEN/SPRxCTL
     * precedents): "the SERDAT write starts transmission" (node01A4),
     * and node01A5's own sentence makes the ZERO case a documented
     * no-op - "if all zeros are written to this register, nothing will
     * be transmitted". A zero write therefore loads nothing and raises
     * NO TBE edge, because no word ever moves.
     *
     * SERDATR $018 IS A PLAIN READ AND NOTHING ELSE (ADR-0032 D4,
     * Alternative D rejected): node01A3 is explicit that clearing is
     * INTREQ's job - "you must reset INTF_RBF in INTREQ" - which only
     * makes sense if the read itself clears nothing. It is composed
     * LIVE from six sources and stores none of the composition; see
     * am_chipset_custom_read's own SERDATR case for the field-by-field
     * transcription and for SRC-8's resolution.
     *
     * SERPER $032 is a RAW STORE: LONG is bit 15 and RATE bits 14-0
     * (node003E), and the bit interval is (RATE + 1) COLOUR CLOCKS -
     * node01A1's own "N+1 color clocks between samples". Storing it
     * whole means a program that writes a value and (through a later
     * release's SERPER read-back, if one ever exists) reads it is not
     * lied to, and the +1 lives at the ONE place the interval is
     * computed.
     */
    AM_CHIPSET_CUSTOM_SERDATR = 121,   /* $DFF018, read  - Paula (R0417) */
    AM_CHIPSET_CUSTOM_SERDAT  = 122,   /* $DFF030, write - Paula (R0417) */
    AM_CHIPSET_CUSTOM_SERPER  = 123,   /* $DFF032, write - Paula (R0417) */
    /*
     * R0418 (ADR-0033) - the controller ports. Five reads and two
     * writes. JOY0DAT/JOY1DAT/JOYTEST sit in DENISE's column
     * (node0060) and are modelled here under the C-13 amendment
     * ADR-0028 carries: a Denise-housed register that no Agnus DMA
     * writes, with no display semantics, whose stored state is
     * authored continuously by an external input pin, is modelled
     * with the PORT it serves.
     */
    AM_CHIPSET_CUSTOM_JOY0DAT = 124,   /* $DFF00A, read  - Denise (R0418) */
    AM_CHIPSET_CUSTOM_JOY1DAT = 125,   /* $DFF00C, read  - Denise (R0418) */
    AM_CHIPSET_CUSTOM_POT0DAT = 126,   /* $DFF012, read  - Paula  (R0418) */
    AM_CHIPSET_CUSTOM_POT1DAT = 127,   /* $DFF014, read  - Paula  (R0418) */
    AM_CHIPSET_CUSTOM_POTGOR  = 128,   /* $DFF016, read  - Paula  (R0418) */
    AM_CHIPSET_CUSTOM_POTGO   = 129,   /* $DFF034, write - Paula  (R0418) */
    AM_CHIPSET_CUSTOM_JOYTEST = 130,   /* $DFF036, write - Denise (R0418) */
    /*
     * R0426 (ADR-0036 D2) - THE BLITTER'S TWENTY WRITE ADDRESSES, and
     * every one of them WRITE-ONLY in node0060's own direction column:
     * thirteen at $040-$058, four modulos at $060-$066, three data
     * registers at $070-$074 (13 + 4 + 3 = 20).
     *
     * TWENTY EXPLICIT ROWS, for the reason R0412's forty-eight, R0413's
     * twenty-six, R0416's seven and R0417's three are explicit (C-14):
     * explicit rows are the decode table's own idiom - greppable by
     * address, uniform with the hundred and thirty above them - and a
     * mixed table, rows for some addresses and arithmetic for others,
     * would be two spellings of one register map.
     *
     * THE MAP'S ORDER IS C, B, A, D (F-BL1) and the MODEL's index order
     * is A, B, C, D. The crossing happens ONCE, in
     * am_chipset_custom_write's own cases, and ADR-0036 D2's table
     * states it; nothing here depends on a select's numeric value.
     *
     * THREE OFFSETS ARE DELIBERATELY ABSENT: $05A BLTCON0L, $05C
     * BLTSIZV and $05E BLTSIZH are ECS (F-BL12, Roadmap Sec 12) and keep
     * the window's accept-and-discard placeholder, which is what makes
     * the ECS extension additive. A FOURTH is absent for a sourced
     * reason rather than a scope one: $000 BLTDDAT is "a dummy address"
     * (node001C) that "cannot be read by the micro", so it joins
     * neither direction (ADR-0036 D2).
     */
    AM_CHIPSET_CUSTOM_BLTCON0 = 131,   /* $DFF040, write - Agnus (R0426) */
    AM_CHIPSET_CUSTOM_BLTCON1 = 132,   /* $DFF042, write - Agnus (R0426) */
    AM_CHIPSET_CUSTOM_BLTAFWM = 133,   /* $DFF044, write - first word mask */
    AM_CHIPSET_CUSTOM_BLTALWM = 134,   /* $DFF046, write - last word mask  */
    AM_CHIPSET_CUSTOM_BLTCPTH = 135,   /* $DFF048, write - C pointer 18:16 */
    AM_CHIPSET_CUSTOM_BLTCPTL = 136,   /* $DFF04A, write - C pointer 15:1  */
    AM_CHIPSET_CUSTOM_BLTBPTH = 137,   /* $DFF04C, write - B pointer       */
    AM_CHIPSET_CUSTOM_BLTBPTL = 138,   /* $DFF04E, write                   */
    AM_CHIPSET_CUSTOM_BLTAPTH = 139,   /* $DFF050, write - A ptr / LINE acc */
    AM_CHIPSET_CUSTOM_BLTAPTL = 140,   /* $DFF052, write                   */
    AM_CHIPSET_CUSTOM_BLTDPTH = 141,   /* $DFF054, write - D pointer       */
    AM_CHIPSET_CUSTOM_BLTDPTL = 142,   /* $DFF056, write                   */
    AM_CHIPSET_CUSTOM_BLTSIZE = 143,   /* $DFF058, write - START AND SIZE  */
    AM_CHIPSET_CUSTOM_BLTCMOD = 144,   /* $DFF060, write - C modulo        */
    AM_CHIPSET_CUSTOM_BLTBMOD = 145,   /* $DFF062, write - B modulo        */
    AM_CHIPSET_CUSTOM_BLTAMOD = 146,   /* $DFF064, write - A modulo        */
    AM_CHIPSET_CUSTOM_BLTDMOD = 147,   /* $DFF066, write - D modulo        */
    AM_CHIPSET_CUSTOM_BLTCDAT = 148,   /* $DFF070, write - C data, no shifter */
    AM_CHIPSET_CUSTOM_BLTBDAT = 149,   /* $DFF072, write - B data, shifted at load */
    AM_CHIPSET_CUSTOM_BLTADAT = 150,   /* $DFF074, write - A data, shifted at load */
    /*
     * R0427 (ADR-0037 D2) - DENISE'S PLAYFIELD: THIRTY-FOUR WRITE
     * ADDRESSES, and every one of them WRITE-ONLY in node0060's own
     * direction column - BPLCON1 $102, BPLCON2 $104 and the thirty-two
     * colour registers COLOR00-COLOR31 at $180-$1BE.
     *
     * BPLCON1 AND BPLCON2 ARRIVE NOW AND NOT BEFORE, which is the
     * chip-column rule of ADR-0026/ADR-0028 running its course rather
     * than being abandoned: they are marked D - Denise's - and until
     * this release nothing in the model could consume them, so storing
     * them would have been the machinery-pretending-to-work smell
     * Manifest Sec 7.2 forbids. R0427 is the release that CONSUMES
     * them (PF1H/PF2H scroll, PF2PRI priority), so they are stored now
     * for a reason and not for completeness.
     *
     * THE THIRTY-TWO COLOUR SELECTS ARE CONTIGUOUS AND IN ADDRESS
     * ORDER, for the reason the twelve bitplane pointer halves and the
     * thirty-two sprite control selects are: the write case derives the
     * index from (select - COLOR00) with no table of its own. Nothing
     * else in the enumeration depends on its numeric value.
     *
     * THREE OFFSETS ARE ABSENT ON PURPOSE and their absence is scope,
     * not oversight: $106 BPLCON3, $1E4 DIWHIGH and $07C DENISEID are
     * ECS (F-DN1, Roadmap Sec 12) and keep the window's placeholder -
     * "The original Denise (8362) does not have this register, so
     * whatever value is left over on the bus from the last cycle will
     * be there" is exactly what a placeholder read renders. TWO MORE
     * were absent because they were a LATER RELEASE's: $098 CLXCON and
     * $00E CLXDAT are collision, and R0429 CLAIMS them in its own block
     * below (ADR-0039 D2) - the deferral ran its course rather than
     * being abandoned.
     */
    AM_CHIPSET_CUSTOM_BPLCON1 = 151,   /* $DFF102, write - Denise (R0427) */
    AM_CHIPSET_CUSTOM_BPLCON2 = 152,   /* $DFF104, write - Denise (R0427) */
    AM_CHIPSET_CUSTOM_COLOR00 = 153,   /* $DFF180, write - the background */
    AM_CHIPSET_CUSTOM_COLOR01 = 154,   /* $DFF182 */
    AM_CHIPSET_CUSTOM_COLOR02 = 155,   /* $DFF184 */
    AM_CHIPSET_CUSTOM_COLOR03 = 156,   /* $DFF186 */
    AM_CHIPSET_CUSTOM_COLOR04 = 157,   /* $DFF188 */
    AM_CHIPSET_CUSTOM_COLOR05 = 158,   /* $DFF18A */
    AM_CHIPSET_CUSTOM_COLOR06 = 159,   /* $DFF18C */
    AM_CHIPSET_CUSTOM_COLOR07 = 160,   /* $DFF18E */
    AM_CHIPSET_CUSTOM_COLOR08 = 161,   /* $DFF190 */
    AM_CHIPSET_CUSTOM_COLOR09 = 162,   /* $DFF192 - PF2's first, F-DN10 */
    AM_CHIPSET_CUSTOM_COLOR10 = 163,   /* $DFF194 */
    AM_CHIPSET_CUSTOM_COLOR11 = 164,   /* $DFF196 */
    AM_CHIPSET_CUSTOM_COLOR12 = 165,   /* $DFF198 */
    AM_CHIPSET_CUSTOM_COLOR13 = 166,   /* $DFF19A */
    AM_CHIPSET_CUSTOM_COLOR14 = 167,   /* $DFF19C */
    AM_CHIPSET_CUSTOM_COLOR15 = 168,   /* $DFF19E */
    AM_CHIPSET_CUSTOM_COLOR16 = 169,   /* $DFF1A0 */
    AM_CHIPSET_CUSTOM_COLOR17 = 170,   /* $DFF1A2 */
    AM_CHIPSET_CUSTOM_COLOR18 = 171,   /* $DFF1A4 */
    AM_CHIPSET_CUSTOM_COLOR19 = 172,   /* $DFF1A6 */
    AM_CHIPSET_CUSTOM_COLOR20 = 173,   /* $DFF1A8 */
    AM_CHIPSET_CUSTOM_COLOR21 = 174,   /* $DFF1AA */
    AM_CHIPSET_CUSTOM_COLOR22 = 175,   /* $DFF1AC */
    AM_CHIPSET_CUSTOM_COLOR23 = 176,   /* $DFF1AE */
    AM_CHIPSET_CUSTOM_COLOR24 = 177,   /* $DFF1B0 */
    AM_CHIPSET_CUSTOM_COLOR25 = 178,   /* $DFF1B2 */
    AM_CHIPSET_CUSTOM_COLOR26 = 179,   /* $DFF1B4 */
    AM_CHIPSET_CUSTOM_COLOR27 = 180,   /* $DFF1B6 */
    AM_CHIPSET_CUSTOM_COLOR28 = 181,   /* $DFF1B8 */
    AM_CHIPSET_CUSTOM_COLOR29 = 182,   /* $DFF1BA */
    AM_CHIPSET_CUSTOM_COLOR30 = 183,   /* $DFF1BC */
    AM_CHIPSET_CUSTOM_COLOR31 = 184,   /* $DFF1BE */

    /*
     * R0429 (ADR-0039 Decision 2) - COLLISION, and with it the two
     * offsets the block above listed as "a LATER RELEASE's". The Denise
     * phase's last two registers, and the pair that CLOSES ADR-0028's
     * F-SP11 list.
     *
     * CLXCON $098 is an ordinary Denise write register, claimed by the
     * same chip-column rule every block above obeys: it has no Agnus
     * writer, so it stayed absent until the release that CONSUMES it,
     * and den_collide consumes every one of its sixteen bits (F-CX2).
     *
     * CLXDAT $00E IS THE SECOND MEMBER OF THE READ_EFFECT CLASS - the
     * class DSKBYTR $01A created at R0416, and the first addition to it
     * since. "This address reads (and clears) the collision detection
     * register" (node0026); "its contents are automatically cleared to
     * 0 after it is read" (node015C). The route is DSKBYTR's exactly,
     * because the question is the same one: a readable value AND a
     * documented read effect, so am_chipset_custom_read's const
     * contract stays intact and the effect lives in
     * am_chipset_custom_read_effect.
     *
     * THE COPPER CANNOT REACH $00E and no new gate says so:
     * cop_move_allowed refuses every offset below $040 (node0052,
     * "Those it cannot affect at all are numbered $00 to $3E
     * inclusive"), which is the MECHANISM that reproduces node0060's
     * own "*" on this row. $098 is at or above $080 and is always
     * Copper-writable, outside CDANG's gate.
     */
    AM_CHIPSET_CUSTOM_CLXCON  = 185,   /* $DFF098, write - Denise (R0429) */
    AM_CHIPSET_CUSTOM_CLXDAT  = 186,   /* $DFF00E, READ EFFECT   (R0429) */
    AM_CHIPSET_CUSTOM_VPOSW   = 187    /* $DFF02A, BEAM WRITE: bit 15, the frame flop (R0565, ADR-0040 A1 G1) */
};

/*
 * THE CLASS ATTRIBUTE the one decode table carries beside each select
 * (R0411, ADR-0027 Decision 4a). It answers the only question a caller
 * of am_chipset_custom_decode has: WHICH ENTRY POINT does this offset
 * belong to, and in which direction does it respond.
 *
 * The finer split the ADR also names - SET/CLR versus direct-register -
 * is deliberately NOT here: it lives inside am_chipset_custom_write's
 * own switch, where it always has, and no caller of the lookup needs
 * it. One spelling per question (Manifest Sec 6.5).
 */
enum {
    AM_CHIPSET_CUSTOM_CLASS_NONE = 0,  /* unclaimed - the window placeholder */
    AM_CHIPSET_CUSTOM_CLASS_READ,      /* am_chipset_custom_read */
    AM_CHIPSET_CUSTOM_CLASS_WRITE,     /* am_chipset_custom_write */
    AM_CHIPSET_CUSTOM_CLASS_BEAM,      /* am_chipset_beam_read - needs the clock */
    /*
     * F-CP12, the rev-1 blocker: the manual's own startup code strobes
     * COPJMP1 with a READ (`MOVE.W COPJMP1(a1),d0`, node0056), and so
     * do two of the three example listings. node002B's Appendix A
     * direction column prints COPJMP1/2 as "S" where every other
     * register is R, W or R/W - the manual's own third category.
     * node002B's "when written to" is the recorded outlier.
     */
    AM_CHIPSET_CUSTOM_CLASS_STROBE,    /* am_chipset_custom_strobe - ANY access */
    /*
     * R0416 (ADR-0031 Decision 6, attempt 1's B-2) - THE READ-EFFECT
     * CLASS, and it exists because DSKBYTR $01A is the first register
     * in this model that has BOTH a readable value AND a documented
     * read side effect: "DSKBYT is cleared when the DSKBYTR register
     * is read" (node0193), while the other four fields of Table 8-7
     * still have to be composed and handed back.
     *
     * IT HAS TWO MEMBERS SINCE R0429 (ADR-0039 D2): CLXDAT $00E, "This
     * address reads (and clears) the collision detection register"
     * (node0026), joins on the identical argument. DSKBYTR stays the
     * FIRST register in the model to have raised the question; the
     * class it created is what a second register can now be routed
     * through without a second mechanism.
     *
     * CLASS_READ cannot carry it, because am_chipset_custom_read is
     * const on the chipset by ADR-0023 Decision 2 and that contract is
     * deliberately kept. CLASS_STROBE cannot carry it either, because
     * a strobe answers ANY access and returns the window's placeholder
     * - this one answers READS ONLY and returns a value. So it is its
     * own class, routed to its own non-const entry point
     * (am_chipset_custom_read_effect) from memory's const read path,
     * on the R0411 COPJMP precedent: `memory->chipset` is a non-const
     * pointer and nothing is laundered.
     */
    AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT, /* am_chipset_custom_read_effect - READS */
    /*
     * R0565 (ADR-0040 Amendment A1 / ADR-0025 Amendment A1, G1,
     * RATIFIED 2026-11-22) - THE BEAM-WRITE CLASS, for VPOSW $02A
     * alone: its bit 15 writes the frame flop, which belongs to the
     * clock, not to the chipset. A WORD WRITE only, and only when the
     * memory has both the bus and the clock attached (else the
     * window's placeholder, the bench posture); memory routes it to
     * am_bus_field_flop_write (memory -> bus -> clock, R0467's shape)
     * and am_chipset_custom_write never receives it. V8 and VHPOSW stay
     * unclaimed: a write that rewrote the counters would let a memory
     * access move machine time backwards (ADR-0025 D4); the flop moves
     * no counter. A byte write stays ignored (CC-7); the Copper cannot
     * write it ($02A is below $40, node0052, cop_move_allowed).
     */
    AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE  /* am_bus_field_flop_write via memory - WORD WRITES */
};

/*
 * The bits this Release's own code and tests name. The remaining twelve
 * INTREQ bits exist in the level map (F-II5, in am_chipset.c) and have
 * no source wired to them yet - ADR-0023 Decision 7's "sources not yet
 * wired stay unwired"; they are not given names here for the sake of
 * completeness (Manifest Sec 6.5).
 *
 * AM_CHIPSET_INT_SETCLR is F-II2's protocol bit and is never stored;
 * INTEN is the master enable and exists in INTENA only ("enable only, no
 * request", node0036 - interpretation I-3's own subject).
 */
#define AM_CHIPSET_INT_SETCLR  ((uint16_t)0x8000u)  /* bit 15, set/clear   */
#define AM_CHIPSET_INT_INTEN   ((uint16_t)0x4000u)  /* bit 14, INTENA only */
#define AM_CHIPSET_INT_EXTER   ((uint16_t)0x2000u)  /* bit 13, level 6, CIA-B */
#define AM_CHIPSET_INT_PORTS   ((uint16_t)0x0008u)  /* bit  3, level 2, CIA-A */
#define AM_CHIPSET_INT_SOFT    ((uint16_t)0x0004u)  /* bit  2, level 1        */
/*
 * R0409 (ADR-0025 Decision 5): the FIRST custom-chip hardware source in
 * this codebase. "Bit 5, VERTB, causes an interrupt at line 0 (start of
 * vertical blank) of the video display frame" (F-AG8, node0169), level 3
 * in F-II5's map. Named here for the same reason the four above are: the
 * chipset's own tick sets it.
 */
#define AM_CHIPSET_INT_VERTB   ((uint16_t)0x0020u)  /* bit  5, level 3, beam  */
/*
 * R0426 (ADR-0036 D8) - BLIT, "Blitter finished" (node0036, F-BL9),
 * INTREQ bit 6, LEVEL 3 - the same level VERTB above it carries, and
 * k_intreq_bit_level already prices it. Latched by blt_tick in the
 * blit's end-instant colour clock and PRESENTED in that same colour
 * clock, which is the whole reason the in-tick derivation block moved
 * to the tail of am_chipset_tick (ADR-0023 D3 unamended - still exactly
 * one in-tick call, still after the CIA streams and the edge sampling).
 */
#define AM_CHIPSET_INT_BLIT    ((uint16_t)0x0040u)  /* bit  6, level 3, node0036 */

/*
 * The STORED widths, interpretation I-3 (ADR-0023 Decision 1): INTENA
 * keeps bits 14-0 and INTREQ bits 13-0, because node0036 marks bit 14
 * "Master interrupt (enable only, no request)" and node0037 says the
 * request register's "bit assignments are identical to the enable
 * register". The function is settled by the sources; I-3 interprets only
 * whether a functionless bit-14 latch exists to read back, and follows
 * the functional statement: it does not. Observable: writing $C000 to
 * INTREQ reads $0000 from INTREQR. Reversible in one mask.
 */
#define AM_CHIPSET_INTENA_MASK ((uint16_t)0x7FFFu)
#define AM_CHIPSET_INTREQ_MASK ((uint16_t)0x3FFFu)

/*
 * R0563 (ADR-0023 Amendment A2, RATIFIED 2026-11-18) - L, THE REGISTER-WRITE
 * LATENCY, CONVENTION CC-41: a rise or fall of the interrupt level that a
 * custom-register write causes (INTREQ, INTENA, the direct-mode AUDxDAT
 * entry; the CPU or the Copper writing) is hidden from every 68000 sample
 * earlier than t_w + L, t_w being the colour clock the write takes effect in
 * (A2.3 D-A2.1). A CONVENTION, UNSOURCED (his Q3 a): no source gives Paula's
 * write-to-IPL latency; 3 is the smallest value that realises "a change made
 * by a register write is never recognised at the end of the instruction that
 * writes it; it is recognised at the next boundary" (A2.4). Discharge
 * trigger: register row R-IPL-LAT (a bus trace or a primary statement of the
 * latency; a title shown to depend on L = 1, 2 or 4).
 */
#define AM_CHIPSET_IPL_WRITE_LATENCY_CCK 3u

/*
 * DMACON's STORED width (R0409, ADR-0025 Decision 3), and unlike I-3
 * above this one is a transcription rather than an interpretation:
 * F-AG5's Table 7-6 assigns bits 10-0 and nothing else - BLTPRI (10),
 * DMAEN (9), BPLEN (8), COPEN (7), BLTEN (6), SPREN (5), DSKEN (4),
 * AUD3-AUD0 (3-0). Bit 15 is the SET/CLR protocol bit, bit 14 BBUSY and
 * bit 13 BZERO are READ-ONLY blitter status (interpretation I-7 renders
 * both 0 while no blitter exists - node0123/node0126), and bits 12-11
 * are unassigned. None of them is storage, so none of them is in here.
 */
#define AM_CHIPSET_DMACON_MASK ((uint16_t)0x07FFu)

/*
 * R0410 (ADR-0026 Decision 2): the two DMACON bits the fetch engine
 * reads, named because CC-13's trigger has FIRED - the enables are
 * load-bearing from this release on, and the reset-0 value now has an
 * observable. Both are F-AG5's Table 7-6 transcription, already quoted
 * in the mask comment above; DMAEN is the master enable, and the gate
 * is an AND of the two ("the DMA channels ... are enabled only when
 * DMAEN is also set").
 */
#define AM_CHIPSET_DMACON_DMAEN ((uint16_t)0x0200u)  /* bit 9, master */
#define AM_CHIPSET_DMACON_BPLEN ((uint16_t)0x0100u)  /* bit 8, bitplanes */
/*
 * R0411 (ADR-0027 Decision 3): the third of the enables to become
 * load-bearing, from F-AG5's Table 7-6 transcription above - COPEN is
 * bit 7, and node0057 names it as one of only two ways to stop a
 * running Copper ("No stop instruction is provided for the Copper").
 * The gate is the same AND of two bits BPLEN's is, for DMAEN's same
 * documented master role.
 */
#define AM_CHIPSET_DMACON_COPEN ((uint16_t)0x0080u)  /* bit 7, Copper */
/*
 * R0412 (ADR-0028 Decision 2): the FOURTH enable to become load-bearing,
 * from the same F-AG5 Table 7-6 transcription the mask comment above
 * quotes - SPREN is bit 5, and F-SP6 adds the sentence that makes it one
 * switch for eight channels: "when you enable sprite DMA for one sprite,
 * you enable DMA for all the sprites" (node00C2). The gate is DMAEN's
 * same documented AND, and it is evaluated AT EACH SLOT - a shut gate
 * FREEZES the channel entirely rather than merely skipping the fetch
 * (CC-20's C-17 clause; node00BE: DMA turned off mid-display "will
 * continue to display the line of sprite data that was most recently
 * fetched", so the registers are not cleared and nothing sequences).
 */
#define AM_CHIPSET_DMACON_SPREN ((uint16_t)0x0020u)  /* bit 5, sprites */
/*
 * R0413 (ADR-0029 Decision 3): the FIFTH enable family to become
 * load-bearing, and the first that is FOUR bits rather than one. F-AG5's
 * Table 7-6 assigns AUD3-AUD0 to bits 3-0, and the audio chapter prints
 * the same assignment a second time in its own Table 5-3 (node00E0:
 * "3 AUD3EN ... 0 AUD0EN"), so CHANNEL x IS BIT x is a transcription
 * that two independent tables agree on rather than an ordering this
 * model chose. AUDxON = DMAEN AND AUDxEN - node00E0's own sentence
 * ("When both DMAEN and AUDxEN are set, the DMA will start for channel
 * x"), DMAEN's same documented master role BPLEN/COPEN/SPREN already
 * carry.
 */
#define AM_CHIPSET_DMACON_AUD0  ((uint16_t)0x0001u)  /* bit 0; channel x = bit x */
/*
 * R0416 (ADR-0031 Decision 3, m-13): the SIXTH enable to become
 * load-bearing, from the same F-AG5 Table 7-6 transcription the mask
 * comment above quotes - DSKEN is bit 4. It is named here because this
 * release gives it a consumer, and it is consumed as ONE THIRD of a
 * three-way AND rather than as the usual pair: node0193's Table 8-7
 * defines DMAON as "All the various DMA bits must be true. This means
 * the DMAEN bit in DSKLEN, and the DSKEN & DMAEN bits in DMACON", so
 * the DSKLEN arming bit joins DMAEN and DSKEN in one live condition
 * (SRC-7 - node0030's appendix gloss prints a TWO-way mirror that omits
 * DSKEN, and the chapter's own dedicated table wins).
 *
 * THE GATE IS EVALUATED AT EACH SLOT and clearing either DMACON bit
 * mid-transfer SUSPENDS it - state holds, re-setting resumes (ADR-0031
 * D3) - which is neither BPLEN's per-slot skip nor SPREN's whole-channel
 * freeze but a third shape, stated because it is one.
 */
#define AM_CHIPSET_DMACON_DSKEN ((uint16_t)0x0010u)  /* bit 4, disk */
/*
 * R0426 (ADR-0036 D5/D7) - the blitter's two DMACON bits, F-AG5's own
 * Table 7-6 numbering (this header's transcription above names both):
 * BLTEN bit 6 gates the engine with DMAEN, in the same AND-of-two shape
 * BPLEN, COPEN, SPREN and DSKEN already use; BLTPRI bit 10 is blitter
 * nasty, "preventing micro from stealing any bus cycles while blitter
 * DMA is running" (node002F). BOTH ARE INSIDE AM_CHIPSET_DMACON_MASK
 * ($07FF), so neither needs the stored width widened.
 */
#define AM_CHIPSET_DMACON_BLTEN  ((uint16_t)0x0040u) /* bit  6, blitter DMA enable */
#define AM_CHIPSET_DMACON_BLTPRI ((uint16_t)0x0400u) /* bit 10, blitter nasty      */

/*
 * R0413 (ADR-0029 Decision 1): AUD0-AUD3 are INTREQ bits 7-10, level 4
 * in F-II5's map - wired since R0407, named here because this is the
 * release that gives them a hardware source. Channel x is bit 7+x
 * (node016B). They are the FIRST interrupt bits the chipset both SETS
 * and READS: AUDxIR is the engine's output, AUDxIP the same bit read
 * back live as an input to two of Figure 5-8's own arcs (ADR-0029 D7).
 */
#define AM_CHIPSET_INT_AUD0    ((uint16_t)0x0080u)  /* bit 7; channel x = bit 7+x */

/*
 * R0416 (ADR-0031 Decisions 3/4): the disk controller's TWO interrupt
 * bits, wired since R0407 and given a hardware source here. F-DK6, from
 * node0196 and node016D: DSKBLK is INTREQ bit 1 (level 1 in F-II5's
 * map) and DSKSYN is bit 12 (level 5).
 *
 * THE TWO ARE RAISED FROM DIFFERENT PLACES, and the split is the whole
 * of D3's independence claim rather than an implementation detail:
 * DSKBLK is the ENGINE's, raised inside am_chipset_tick when the length
 * counter reaches 0 (node0031: "when the DMA data is finished
 * (length=0) it causes a disk block interrupt"); DSKSYN is the INPUT
 * PATH's, raised by am_chipset_disk_input on every DSKSYNC match
 * whether or not ADKCON.WORDSYNC is enabled and whether or not any DMA
 * is armed - node0195's own last sentence, "The DSKSYNC bit in INTREQ
 * is independent of the WORDSYNC enable".
 *
 * The mnemonics differ by one letter between the two nodes and both
 * spellings are the sources' own (m-6): the REGISTER at $07E is
 * DSKSYNC, the INTREQ BIT is DSKSYN.
 */
#define AM_CHIPSET_INT_DSKBLK  ((uint16_t)0x0002u)  /* bit  1, level 1, node0031 */
#define AM_CHIPSET_INT_DSKSYN  ((uint16_t)0x1000u)  /* bit 12, level 5, node0195 */

/*
 * ADKCON's STORED WIDTH (R0413, ADR-0029 Decision 1). node0012's table
 * assigns bits 14-0 and nothing else - PRECOMP1-0 (14-13), MFMPREC
 * (12), UARTBRK (11), WORDSYNC (10), MSBSYNC (9), FAST (8), and the
 * eight attach bits (7-0). Bit 15 is the SET/CLR protocol bit, which is
 * never stored - CC-8's precedent, satisfied by this mask exactly as
 * INTENA's and DMACON's are.
 *
 * WHAT THIS RELEASE CONSUMES is bits 7-0 and nothing else: bits 14-13,
 * 12, 10, 9 and 8 are STORED FOR THE DISK RELEASE and bit 11 (UARTBRK)
 * FOR THE SERIAL RELEASE - two rows with two different owners, split
 * because the register's own title is "Audio, disk, UART control"
 * (node0012) and a row whose owner is wrong will not fire.
 *
 * THE ATTACH BITS, node0012's own table transcribed: bit 4+x is
 * USE(x)P(x+1) - "use audio channel x to modulate PERIOD of channel
 * x+1" - and bit x is USE(x)V(x+1), the same for VOLUME. Channel 3's
 * two bits are printed "modulate nothing", which is why the delivery
 * below has no channel-3 case rather than a wrapping one.
 */
#define AM_CHIPSET_ADKCON_MASK   ((uint16_t)0x7FFFu)
#define AM_CHIPSET_ADKCON_ATVOL0 ((uint16_t)0x0001u)  /* bit 0 USE0V1; channel x = bit x */
#define AM_CHIPSET_ADKCON_ATPER0 ((uint16_t)0x0010u)  /* bit 4 USE0P1; channel x = bit 4+x */
/*
 * R0416 (ADR-0031 Decision 6): WORDSYNC becomes THE FIRST CONSUMED DISK
 * BIT of this register - the trigger R0413's stored-not-consumed row set
 * for the disk release, fired. node0194's Table 8-8, bit 10: "Value of 1
 * enables synchronizing and starting of DMA on disk read of a word. The
 * word on which to synchronize must be written into the DSKSYNC address
 * ($DFF07E)."
 *
 * The register's other disk bits STAY STORED AND NOT CONSUMED, each for
 * a reason that is drive-side and not this release's: PRECOMP1-0 (14-13)
 * and MFMPREC (12) are write precompensation, MSBSYNC (9) is GCR bit-level
 * synchronization, and FAST (8) selects the bit-cell duration - all three
 * are properties of an encoder and a medium this model does not have
 * (rows; trigger: the drive layer). Bit 11 UARTBRK remains the serial
 * release's.
 */
#define AM_CHIPSET_ADKCON_WORDSYNC ((uint16_t)0x0400u) /* bit 10, node0194 */

/*
 * DSKLEN's THREE FIELDS (R0416, ADR-0031 Decision 1), node0192's own
 * Table 8-6 transcribed: bit 15 DMAEN "Secondary disk DMA enable",
 * bit 14 WRITE "Disk write (RAM -> disk if 1)", bits 13-0 LENGTH
 * "Number of words to transfer".
 *
 * THE WHOLE WORD IS STORED RAW in `dsk_len`, and that is load-bearing
 * rather than tidy: bit 15 of the LAST WRITTEN VALUE is the double-write
 * interlock's entire memory (D1 - the previous write's DMAEN, tested
 * before the new value is stored), bit 14 is read back live as DSKBYTR's
 * DISKWRITE and consulted as the transfer's direction at every slot, and
 * LENGTH is copied into the working counter at the arming write.
 */
#define AM_CHIPSET_DSKLEN_DMAEN  ((uint16_t)0x8000u)  /* bit 15, node0192 */
#define AM_CHIPSET_DSKLEN_WRITE  ((uint16_t)0x4000u)  /* bit 14, node0192 */
#define AM_CHIPSET_DSKLEN_LENGTH ((uint16_t)0x3FFFu)  /* bits 13-0        */

/*
 * DSKBYTR's FOUR NAMED STATUS BITS (R0416, ADR-0031 Decision 1),
 * node0193's Table 8-7 transcribed. Bits 11-8 are NOT here and their
 * absence is the source's own: "Currently unused; don't depend on read
 * value" - so the composition never sets them and this model renders
 * them 0, the deterministic reading of a value the manual says not to
 * depend on.
 */
#define AM_CHIPSET_DSKBYTR_DSKBYT    ((uint16_t)0x8000u) /* bit 15, cleared by the read */
#define AM_CHIPSET_DSKBYTR_DMAON     ((uint16_t)0x4000u) /* bit 14, SRC-7's three-way   */
#define AM_CHIPSET_DSKBYTR_DISKWRITE ((uint16_t)0x2000u) /* bit 13, DSKLEN bit 14       */
#define AM_CHIPSET_DSKBYTR_WORDEQUAL ((uint16_t)0x1000u) /* bit 12, M-8's rendering     */

/*
 * R0429 (ADR-0039 Decision 2) - CLXCON'S THREE FIELDS AND CLXDAT'S
 * FIFTEEN BITS, node0025's and node0026's own maps.
 *
 * CLXCON IS SPELLED AS SHIFTS AND ONE MASK because every field of it is
 * indexed - by PLANE for the enables and the match values, by PAIR for
 * the sprite enables - and six or four constant names would be six or
 * four spellings of one rule:
 *
 *   bits 15-12  ENSP7/5/3/1, "Enable sprite 7 (ORed with sprite 6)"
 *               down to sprite 1 (ORed with sprite 0). Pair k's bit is
 *               ENSP_SHIFT + k, and it admits the pair's ODD channel;
 *               "the even-numbered sprites always are included in the
 *               collision detection" (node015D).
 *   bits 11-6   ENBP6-1, "Enable bitplane n (match required for
 *               collision)". Plane i's bit is ENBP_SHIFT + (i - 1).
 *   bits 5-0    MVBP6-1, "Match value for bitplane n collision". Plane
 *               i's bit is (i - 1) inside MVBP_MASK.
 *
 * "NOTE: Disabled bitplanes cannot prevent collisions. Therefore if all
 * bitplanes are disabled, collisions will be continuous, regardless of
 * the match values" (node0025) - which is why den_collide's AND over
 * the enabled planes is vacuously TRUE with none enabled, and why an
 * unprogrammed machine reads $0001.
 */
#define AM_CHIPSET_CLXCON_ENSP_SHIFT 12u                 /* bit 12 + pair       */
#define AM_CHIPSET_CLXCON_ENBP_SHIFT 6u                  /* bit 6 + (plane - 1) */
#define AM_CHIPSET_CLXCON_MVBP_MASK  ((uint16_t)0x003Fu) /* bit (plane - 1)     */

/*
 * CLXDAT, Table 7-3 row by row. Bit 15 is "not used" and has no name
 * here because it has no meaning: den_collide never sets it, and the
 * absence of a fifteenth OR is what makes that true (ADR-0039 D1).
 * "Playfield 1 is all odd-numbered enabled bitplanes. Playfield 2 is
 * all even-numbered enabled bitplanes" (node0026), and the numbers in
 * parentheses in the manual's own table are the ENSPx cases.
 */
#define AM_CHIPSET_CLXDAT_PF1_PF2   ((uint16_t)0x0001u) /* even planes to odd    */
#define AM_CHIPSET_CLXDAT_PF1_SP01  ((uint16_t)0x0002u) /* odd planes to 0 (or 1)*/
#define AM_CHIPSET_CLXDAT_PF1_SP23  ((uint16_t)0x0004u)
#define AM_CHIPSET_CLXDAT_PF1_SP45  ((uint16_t)0x0008u)
#define AM_CHIPSET_CLXDAT_PF1_SP67  ((uint16_t)0x0010u)
#define AM_CHIPSET_CLXDAT_PF2_SP01  ((uint16_t)0x0020u) /* even planes to 0 (or 1)*/
#define AM_CHIPSET_CLXDAT_PF2_SP23  ((uint16_t)0x0040u)
#define AM_CHIPSET_CLXDAT_PF2_SP45  ((uint16_t)0x0080u)
#define AM_CHIPSET_CLXDAT_PF2_SP67  ((uint16_t)0x0100u)
#define AM_CHIPSET_CLXDAT_SP01_SP23 ((uint16_t)0x0200u) /* sprite 0 (or 1) to 2  */
#define AM_CHIPSET_CLXDAT_SP01_SP45 ((uint16_t)0x0400u)
#define AM_CHIPSET_CLXDAT_SP01_SP67 ((uint16_t)0x0800u)
#define AM_CHIPSET_CLXDAT_SP23_SP45 ((uint16_t)0x1000u)
#define AM_CHIPSET_CLXDAT_SP23_SP67 ((uint16_t)0x2000u)
#define AM_CHIPSET_CLXDAT_SP45_SP67 ((uint16_t)0x4000u)

/*
 * R0417 (ADR-0032 Decisions 1/2/3) - THE UART'S TWO INTERRUPT BITS,
 * wired since R0407 and given a hardware source here. F-SR2 and F-SR3,
 * from node01A4 and node01A3: TBE is INTREQ bit 0 (level 1 in F-II5's
 * map) and RBF is bit 11 (level 5).
 *
 * BOTH ARE EDGES RAISED INSIDE ser_tick, and each has a LEVEL twin in
 * SERDATR that is NOT the same thing - which is the whole of SRC-8's
 * resolution and the reason both names appear twice in this header:
 *   TBE  the EDGE fires at the buffer->shifter MOVE ("when SERDAT is
 *        free", node01A4). SERDATR bit 13 is the LEVEL `ser_dat == 0`
 *        (ADR-0032 D4). Clear INTREQ bit 0 without writing SERDAT and
 *        SERDATR still reads TBE = 1 - the decisive observable.
 *   RBF  the EDGE fires at a character's completion. SERDATR bit 14 is
 *        a TRUE mirror of this INTREQ bit, which both sources agree on.
 */
#define AM_CHIPSET_INT_TBE     ((uint16_t)0x0001u)  /* bit  0, level 1, node01A4 */
#define AM_CHIPSET_INT_RBF     ((uint16_t)0x0800u)  /* bit 11, level 5, node01A3 */

/*
 * R0417 (ADR-0032 Decision 2): UARTBRK becomes the SECOND consumed
 * non-audio bit of ADKCON - the trigger R0413's stored-not-consumed row
 * set for the serial release, fired. node0012's own words, bit 11:
 * "Forces a UART break (clears TXD) if true."
 *
 * IT IS A MASK ON THE PIN, NEVER A STOP OF THE SHIFTER (ADR-0032 D2),
 * and both sources' wording is what decides it: "clears TXD" is a
 * statement about the OUTPUT LINE, and node01A4's transmitter is
 * described entirely in terms of the shift register. So the shifter
 * keeps shifting underneath, the pin reads 0 while the bit is set, and
 * releasing the bit resumes the shifter's own level at whatever bit it
 * has reached - which is also what makes a break longer than one
 * character time possible at all.
 */
#define AM_CHIPSET_ADKCON_UARTBRK ((uint16_t)0x0800u) /* bit 11, node0012 */

/*
 * SERPER's TWO FIELDS (R0417, ADR-0032 Decision 1), node003E's own
 * table transcribed: bit 15 LONG "Selects 9-bit word receive", bits
 * 14-0 RATE "Defines the baud rate = 1/(N+1) * colorclock".
 *
 * THE BIT INTERVAL IS (RATE + 1) COLOUR CLOCKS, node01A1's own unit,
 * and the whole of this release's timing. The manual's own formula for
 * the register is SERPER = (colour-clock frequency / baud) - 1, which
 * for 9600 baud it works out and PRINTS as 371 - a TRUNCATION of
 * 371.87 that is recorded and deliberately NOT "corrected" here (D10),
 * because the number in the register is the program's, not the model's.
 *
 * LONG AFFECTS RECEIVE ONLY (ADR-0032 D2, m-14c). Transmit length is
 * set purely by the stop bit's position in the written word (F-SR1:
 * "the stop bit is part of the written word"), so nothing on the
 * transmit path reads this bit.
 */
#define AM_CHIPSET_SERPER_LONG ((uint16_t)0x8000u)  /* bit 15, node003E */
#define AM_CHIPSET_SERPER_RATE ((uint16_t)0x7FFFu)  /* bits 14-0        */

/*
 * THE TRANSMIT SHIFT REGISTER'S IDLE POSTURE (R0417, ADR-0032
 * Decision 1/2) - the ONE constant this release could most easily have
 * spelled twice, so it is named once.
 *
 * node01A4, transcribed with its POSITION clause intact: the transmit
 * shift register is empty when there is "a 1 bit present in the
 * bit-shifted-out position, and the rest of the bits are zeros". That
 * is the VALUE $0001 and nothing else - NEVER a popcount of 1, which is
 * the paraphrase Gate 2 proved corrupting (B-2): for the legal word
 * $0100 (the character $00) the shifter loads $0200, whose popcount is
 * already 1, and a popcount reading would stop the transmission before
 * it started instead of after ten bit times.
 *
 * It is also Figure 8-12's own idle picture ("all zeros from the last
 * shift, plus the one bit"), which is why `ser_tsr` RESETS to it: at
 * rest the pin therefore reads 1, the MARK level a serial line idles at.
 */
#define AM_CHIPSET_SER_TSR_IDLE ((uint16_t)0x0001u)  /* node01A4/Figure 8-12 */

/*
 * SERDATR's SIX FIELDS (R0417, ADR-0032 Decision 4), node01A3's own
 * Table 8-9 transcribed. Composed LIVE at every read and stored
 * nowhere; see am_chipset_custom_read's SERDATR case for each field's
 * source and for the two that are NOT mirrors.
 *
 * Bit 10 and the mode-unused data positions are NOT here and read 0 -
 * CONVENTIONAL, the window-placeholder precedent (m-14a/m-32), not a
 * Table 8-9 transcription: the manual marks bit 10 "not used at this
 * time", and SRC-9's per-mode landing leaves bit 9 unoccupied in
 * 8-bit mode.
 */
#define AM_CHIPSET_SERDATR_OVRUN ((uint16_t)0x8000u) /* bit 15, its own latch  */
#define AM_CHIPSET_SERDATR_RBF   ((uint16_t)0x4000u) /* bit 14, a TRUE mirror  */
#define AM_CHIPSET_SERDATR_TBE   ((uint16_t)0x2000u) /* bit 13, a LEVEL, SRC-8 */
#define AM_CHIPSET_SERDATR_TSRE  ((uint16_t)0x1000u) /* bit 12, the predicate  */
#define AM_CHIPSET_SERDATR_RXD   ((uint16_t)0x0800u) /* bit 11, the live pin   */
#define AM_CHIPSET_SERDATR_DATA  ((uint16_t)0x03FFu) /* bits 9-0, SRC-9        */

/*
 * COPCON's STORED WIDTH (R0411, ADR-0027 Decision 1). node0029: COPCON
 * "is a 1-bit register" whose bit 1 is CDANG, and "This bit is cleared
 * by power-on reset" - so unlike DMACON's CC-13 the reset value here is
 * SOURCED, not conventional. Everything outside the mask is unassigned
 * and write-ignored.
 */
#define AM_CHIPSET_COPCON_CDANG ((uint16_t)0x0002u)  /* bit 1, node0029 */

/*
 * THE COPPER'S EXECUTION STATE (R0411, ADR-0027 Decision 2).
 *
 * FETCH1 IS PINNED AT 0 - convention CC-17's other half, and the pin is
 * load-bearing rather than tidy: am_chipset_init memsets the whole
 * struct and am_chipset_reset writes every field explicitly, and the
 * two agree about cop_state only because the reset state IS the zero
 * one. Change this enumerator's value and a memset-initialized chipset
 * starts in a different state from a reset one.
 *
 * HALTED - R0458 (ADR-0027 Amendment A1, ratified 2026-09-11; CC-18'):
 * a MOVE the CDANG gate refuses consumes its two fetch slots and HALTS
 * the Copper: off the bus, no fetch, no compare. Only the vertical-blank
 * reload (cop_tick, (0,0), unconditional - D5) and a CPU access to
 * COPJMP1/2 (am_chipset_custom_strobe) leave it; both already set FETCH1
 * and reload the PC. The primary sources are silent on a refused MOVE;
 * the halt is a convention on the admitted class (Kickstart 1.3 relies
 * on it twice per boot; Francesco's A500) plus WinUAE/vAmiga as
 * secondary cross-checks, with a hardware trigger. It REPLACES CC-18
 * (write suppressed, Copper continues), whose "node0057 enumerates the
 * only stop mechanisms" reading A1 retracts: node0057 does not say
 * "only".
 */
enum {
    AM_CHIPSET_COP_FETCH1 = 0,   /* PINNED 0 - CC-17; reads IR1 at cop_pc */
    AM_CHIPSET_COP_FETCH2,       /* reads IR2, then decodes and executes */
    AM_CHIPSET_COP_WAITING,      /* off the bus (F-CP3) - no slot claims */
    AM_CHIPSET_COP_WAKEUP,       /* F-CP1's "one extra memory cycle to wake up" */
    AM_CHIPSET_COP_HALTED,       /* R0458 (ADR-0027 A1): a refused MOVE - off the bus until VB or a CPU strobe */
    /* R0505 (ratified 2026-09-30, C-CP-A2): a SKIP compares THREE Copper
     * cycles after its second word - two free even slots pass unused,
     * the comparison is made on the third, IR1 is fetched on the fourth
     * (WinUAE 975a167c custom.cpp COP_skip_in2/COP_skip1/COP_skip; the
     * corpus says only "two memory cycles", node0049). Appended, so no
     * pinned value moves. */
    AM_CHIPSET_COP_SKIP_IDLE1,
    AM_CHIPSET_COP_SKIP_IDLE2,
    AM_CHIPSET_COP_SKIP_CMP
};

/*
 * A SPRITE CHANNEL'S EXECUTION STATE (R0412, ADR-0028 Decision 1) -
 * node00C8's own three-phase description of what one channel does with
 * its two slots per line, and nothing more.
 *
 * FETCH_CONTROL IS PINNED AT 0 - convention CC-19, the CC-17 pattern
 * applied a second time and load-bearing for the same reason:
 * am_chipset_init memsets the whole struct and am_chipset_reset writes
 * every field explicitly, and the two agree about spr_state only
 * because the reset state IS the zero one. Change this enumerator's
 * value and a memset-initialized chipset starts in a different state
 * from a reset one. The value itself is a CONVENTION over a genuine
 * silence (F-SP14: node0171 is silent on custom-register reset state,
 * and node00C2 says outright that "an uninitialized sprite could cause
 * spurious sprite video" - the hardware promises nothing); trigger,
 * hardware evidence.
 *
 * VSTART, VSTOP and HSTART are DERIVED, NEVER STORED (F-SP3): VSTART =
 * (CTL bit 2) << 8 | POS >> 8, VSTOP = (CTL bit 1) << 8 | CTL >> 8, and
 * HSTART = (POS & $FF) << 1 | CTL bit 0. A second copy of any of them
 * would be a value that could disagree with the register a CPU, a
 * Copper MOVE or the channel's own fetch had just rewritten.
 */
enum {
    AM_CHIPSET_SPR_FETCH_CONTROL = 0, /* PINNED 0 - CC-19; two control words */
    AM_CHIPSET_SPR_WAIT_VSTART,       /* comparing vpos with VSTART at slot A */
    AM_CHIPSET_SPR_ACTIVE             /* fetching DATA/DATB until VSTOP */
};

/*
 * AN AUDIO CHANNEL'S EXECUTION STATE (R0413, ADR-0029 Decision 1) - and
 * unlike the two enumerations above, THESE ARE NOT THIS MODEL'S NUMBERS.
 * They are Figure 5-8's own sq2-0 state codes, transcribed (F-11):
 * `aud_state` IS the hardware's state register, not an index that stands
 * in for one.
 *
 * The three unused codes - 4 (100), 6 (110) and 7 (111) - are therefore
 * UNREACHABLE rather than unrepresented, which is a stronger statement
 * than an enum of five sequential values could make: the figure's own
 * text says the unused states go to 000, and no arc in D2's table can
 * produce them, so nothing in this model has to defend against a state
 * that the encoding itself cannot express.
 *
 * IDLE IS PINNED AT 0 - convention CC-23, the CC-17/CC-19 pattern for
 * the third time and load-bearing for the same reason: am_chipset_init
 * memsets the whole struct and am_chipset_reset writes every field
 * explicitly, and the two agree about aud_state only because the reset
 * state IS the zero one. Here the pin costs nothing extra to argue,
 * because 000 is the figure's own idle code.
 */
enum {
    AM_CHIPSET_AUD_IDLE          = 0, /* 000 - PINNED 0, CC-23 */
    AM_CHIPSET_AUD_DMA_START     = 1, /* 001 - request out, waiting for word 1 */
    AM_CHIPSET_AUD_OUT_HI        = 2, /* 010 - high byte to the DAC (penhi) */
    AM_CHIPSET_AUD_OUT_LO        = 3, /* 011 - low byte to the DAC (/penhi) */
    AM_CHIPSET_AUD_FIRST_DISCARD = 5  /* 101 - the pipelining discard */
};

/*
 * THE FOUR AUDIO SLOTS (R0413, ADR-0029 Decision 3): channel x is served
 * at hpos $0D + 2x - $0D, $0F, $11, $13 - which is exactly the four
 * positions R0395's frozen grid classes AM_SLOT_CLASS_AUDIO since
 * R0414's corrective read the channel numbers PRINTED under Figure 6-9's
 * own cells. I-10 is DISCHARGED: the assignment is a transcription.
 *
 * ARITHMETIC, NOT A TABLE, for the reason spr_slot_owner gives: a
 * four-entry table would be derived from this closed form anyway, and
 * two spellings of one map is how the two would eventually disagree.
 * The acceptance suite asserts all four positions against
 * am_chipset_slot_class - the frozen function, not this release's
 * formula.
 */
#define AM_CHIPSET_AUD_SLOT0     ((uint16_t)0x000Du)  /* channel x at $0D + 2x */

/*
 * THE THREE DISK SLOTS (R0416, ADR-0031 Decision 3): $07, $09, $0B -
 * exactly the three positions R0395's frozen grid classes
 * AM_SLOT_CLASS_DISK since R0414's corrective read Figure 6-9's own DISK
 * DMA TIME arrow at that region. H-M8 is retired and this release is
 * that region's FIRST CONSUMER.
 *
 * ONE WORD PER SLOT, and the three-per-line rate is an ALLOCATION
 * CEILING rather than a fidelity claim (ADR-0031 D8, m-8): the physical
 * MFM rate - ADKCON.FAST's two microseconds per bit cell, so roughly
 * 32 microseconds per word against a 63.5 microsecond line - is
 * drive-side and unmodelled. The grid BOUNDS how fast words can move;
 * what actually arrives is the drive boundary's business.
 *
 * ARITHMETIC, NOT A TABLE, for the reason AM_CHIPSET_AUD_SLOT0 gives.
 * The acceptance suite asserts all three positions against
 * am_chipset_slot_class - the frozen function, not this release's
 * formula.
 */
#define AM_CHIPSET_DSK_SLOT0     ((uint16_t)0x0007u)  /* slot n at $07 + 2n, n = 0..2 */

/*
 * THE BLITTER'S STEP KINDS (R0426, ADR-0036 Decision 1) - what the
 * engine did with THIS colour clock, recorded every tick in
 * blt_step_kind.
 *
 * It is an OBSERVABILITY scalar and nothing else (Manifest Sec 16.2):
 * no branch in the engine reads it [R0549 / A3: except blt_tick's claim,
 * see below], and Table 6-2's per-word sequences
 * are asserted from it colour clock by colour clock (ADR-0036 D11.2).
 *
 * NONE and IDLE ARE DIFFERENT FACTS, and the distinction is the whole
 * point of C-BL1's reversal. NONE means the blitter executed nothing:
 * no blit, a paused one (BLTEN or DMAEN clear), a colour clock whose
 * slot was not open, or the released cycle blitter-nasty gives back.
 * IDLE means an OBTAINED slot on which the template has no transfer -
 * Table 6-2's own "-" entries, which are part of the blit's cycle and
 * which a blit does NOT give away ("preventing micro from stealing any
 * bus cycles while blitter DMA is running", node002F).
 * [R0549 / ADR-0036 Amendment A3 (Francesco 2026-11-01): superseded in
 * part - an IDLE step is still an obtained, executed slot, but it no
 * longer CLAIMS it: the 68000 may use it. The scalar gains one reader,
 * blt_tick's claim (D5-A3.1); no datapath branch reads it.]
 */
enum {
    AM_CHIPSET_BLT_STEP_NONE = 0,   /* PINNED 0 - the reset and quiet value */
    AM_CHIPSET_BLT_STEP_A    = 1,   /* an A-channel fetch  */
    AM_CHIPSET_BLT_STEP_B    = 2,   /* a  B-channel fetch  */
    AM_CHIPSET_BLT_STEP_C    = 3,   /* a  C-channel fetch  */
    AM_CHIPSET_BLT_STEP_D    = 4,   /* the destination slot */
    AM_CHIPSET_BLT_STEP_IDLE = 5    /* an obtained slot with no transfer */
};

/*
 * BPLCON0's FOUR consumed fields (F-BP1/F-DN2, node0068, node0022).
 * HIRES and BPU2-0 are the fetch engine's since R0410; HOMOD(11) and
 * DBLPF(10) JOINED THEM AT R0427 (ADR-0037 D4 - they select
 * hold-and-modify and dual playfield in den_tick's colour rule), which
 * is why the four below are named here together.
 *
 * LACE (bit 2) JOINED THEM AT R0431 (ADR-0040 D3) and is the FIFTH
 * consumed field, which is why it is named below with the other four -
 * "Bit 2 - LACE (interlace enable) 1 = interlaced mode enabled 0 =
 * non-interlaced mode enabled" (node0092). It is the only one of them
 * NO ENGINE IN THIS FILE READS: it is read by
 * am_chipset_interlace_enabled and consumed by the MASTER CLOCK, one
 * bit carried by the bus at step (0) of every colour clock.
 *
 * The remaining bits - COLOR(9), GAUD(8), LPEN(3), ERSY(1),
 * and 7-4 and 0 - are STORED AND NOT CONSUMED, each for a named and
 * now SOURCED reason (F-DN13): the composite colour-burst enable "does
 * not affect the RGB video signal", GAUD is genlock audio on the ZD pin
 * during blanking, ERSY makes the sync pads inputs for a genlock the
 * reference configuration does not have, LPEN's latch awaits a
 * light-pen device entering Roadmap scope, and bits 7-4/0 have no
 * meaning on OCS. The whole word is stored, so nothing is lost; only
 * the five named here are read.
 */
#define AM_CHIPSET_BPLCON0_HIRES ((uint16_t)0x8000u) /* bit 15 */
#define AM_CHIPSET_BPLCON0_BPU_SHIFT 12u             /* bits 14-12, 0..7 */
#define AM_CHIPSET_BPLCON0_HOMOD ((uint16_t)0x0800u) /* bit 11, HAM  (R0427) */
#define AM_CHIPSET_BPLCON0_DBLPF ((uint16_t)0x0400u) /* bit 10, dual (R0427) */
#define AM_CHIPSET_BPLCON0_LACE  ((uint16_t)0x0004u) /* bit  2, interlace (R0431) */

/*
 * BPLCON1's and BPLCON2's consumed fields (F-DN3, node0022/node0092).
 *
 * BPLCON1 bits 3-0 are PF1H3-0, "Playfield 1 delay" - the ODD planes
 * 1, 3, 5 - and bits 7-4 PF2H3-0, playfield 2's, the EVEN planes 2, 4,
 * 6. Bits 15-8 are unused. THE UNIT IS ONE LOW-RESOLUTION PIXEL in both
 * resolutions (convention C-DN9): node0088 gives "up to 15 pixels of
 * delay" and, for high resolution, "scrolling is in increments of 2
 * pixels" - two HIRES pixels being one lores pixel.
 *
 * BPLCON2 bit 6 is PF2PRI, "Playfield 2 (even planes) has priority over
 * (appears in front of) playfield 1 (odd planes)". Bits 5-3 PF2P2-0 and
 * 2-0 PF1P2-0 are the sprite/playfield placements of Table 7-2, and
 * SINCE R0428 THEY ARE CONSUMED (ADR-0038 D2/D4): den_sprites reads
 * them once per period and a sprite GROUP g is in front of playfield
 * PFn if and only if g < PFnP. That single relation is the only one
 * admitting both of Table 7-2's end rows - "000  PF1 SP01 SP23 SP45
 * SP67" and "100  SP01 SP23 SP45 SP67 PF1". node0159's "Be careful" box
 * adds the rule a reader loses otherwise: "PF2P2 - PF2P0, bits 5-3, are
 * the priority bits for normal (non-dual) playfields", so a SINGLE
 * playfield is placed by PF2P and PF1P is not consulted at all.
 */
#define AM_CHIPSET_BPLCON1_PF1H_MASK ((uint16_t)0x000Fu) /* bits 3-0 */
#define AM_CHIPSET_BPLCON1_PF2H_SHIFT 4u                 /* bits 7-4 */
#define AM_CHIPSET_BPLCON2_PF2PRI ((uint16_t)0x0040u)    /* bit 6 */
#define AM_CHIPSET_BPLCON2_PF2P_MASK ((uint16_t)0x0038u) /* bits 5-3 (R0428) */
#define AM_CHIPSET_BPLCON2_PF2P_SHIFT 3u
#define AM_CHIPSET_BPLCON2_PF1P_MASK ((uint16_t)0x0007u) /* bits 2-0 (R0428) */

/*
 * SPRxCTL's ATTACH BIT (F-DS5, node00BB/node00CE/node00C6), consumed
 * since R0428 (ADR-0038 D3).
 *
 * "Attachment is in effect only when the ATTACH bit, bit 7 in sprite
 * control word 2, is set to 1 in the data structure for the ODD-
 * numbered sprite" - so the pair 2k / 2k+1 is one four-bit object when
 * bit 7 of spr_ctl[2k + 1] is set, and bit 7 of an EVEN channel's
 * control word means nothing at all (node003F prints the row as "odd
 * sprites"). The odd channel contributes the code's HIGH two bits.
 */
#define AM_CHIPSET_SPRCTL_ATT ((uint16_t)0x0080u)        /* bit 7 (R0428) */

/*
 * THE COLOUR REGISTER'S LIVE FIELD (F-DN4, node0067): "bits 11-8 red,
 * 7-4 green, 3-0 blue", bits 15-12 "Unused (set these to 0)". Applied
 * AT THE WRITE, which is ADR-0037 D1's own choice and is argued there:
 * the registers are write-only, so no register observable can tell the
 * difference, but an unmasked $F000 would be DEAD STATE splitting two
 * behaviourally identical machines under the determinism memcmp - the
 * POTGO precedent in am_chipset_tick rejects exactly that.
 */
#define AM_CHIPSET_COLOR_MASK ((uint16_t)0x0FFFu)

/*
 * THE DISPLAY REPRESENTATION'S LINE LENGTH, in HIRES PIXEL PERIODS, and
 * the one place the number is spelled (ADR-0037 D1/D3).
 *
 * 912 = 4 x 228, and each factor is sourced: a colour clock is four
 * hires pixels (70 ns pixels, "approximately 280 ns" per colour clock -
 * F-DN6), and 228 is the LONGEST line either timing profile produces
 * (NTSC's long line, F-DN16; PAL lines are all 227). It is a BOUND, not
 * a line length: den_units COUNTS what was actually emitted, so a PAL
 * line publishes 908 and an NTSC long line 912, and den_tick never asks
 * the timing how long the line is.
 */
#define AM_CHIPSET_DEN_LINE_PERIODS 912u

/*
 * THE STANDARD PAL DISPLAY WINDOW, in the Display Representation's own
 * units, and the ONE place the numbers are spelled (ADR-0058 D6.8;
 * ADR-0037 D3's single-spelling rule applied across the layer boundary).
 *
 * WHY IT LIVES HERE AND NOT IN THE HAL. These are machine semantics: the
 * window is what DIWSTRT/DIWSTOP open, and the live window is Denise's,
 * recomputed every colour clock. The platform layer needs the STANDARD
 * value as a fixed presentation rectangle (ADR-0058 D1) and must not
 * derive it a second time - a second spelling would drift silently
 * (§16.3). So the model authors it and the HAL consumes it; never the
 * reverse, which would make the model take its window from a platform
 * constant.
 *
 * SOURCED. The AHRM gives the standard pair: "The normal PAL DIWSTRT is
 * ($2C81). The normal PAL DIWSTOP is ($2CC1)." HSTART is DIWSTRT's low
 * byte, 0x81 = 129; HSTOP is DIWSTOP's low byte + 256, 0xC1 + 256 = 449;
 * the gate is half-open, so the window is lores pixels 129..448 - 320 of
 * them. Vertically the complement rule (node0071) makes $2C..$2CC1 mean
 * lines 44..299, 256 of them. A lores pixel is two periods, so the
 * window is 640 periods: 258..897, which bpl's own compare produces.
 */
#define AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD 258u
#define AM_CHIPSET_PAL_STD_WINDOW_PERIODS      640u
#define AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE    44u
#define AM_CHIPSET_PAL_STD_WINDOW_LINES        256u

/*
 * THE 18-BIT POINTER'S LIVE FIELD - bits 18:1, bit 0 forced 0
 * (ADR-0026 D1/D2). 2^18 words IS the 512 KB chip space, exactly, and
 * that is the whole reason this mask is a PRECONDITION of the tick's
 * infallibility rule rather than tidiness: an unmasked pointer walks
 * into UNMAPPED at $80000, or - under a negative modulo's uint32
 * underflow - silently fetches ROM. It is applied after EVERY update,
 * increment and modulo add alike.
 */
#define AM_CHIPSET_BPL_PT_MASK ((uint32_t)0x0007FFFEu)

/*
 * Forward declaration ONLY, for am_chipset_tick's parameter below. The
 * chipset is told what colour clock it is at; it does not depend on the
 * TYPE content of the clock, so this header does not include
 * am_timing.h (ADR-0015 Alternative E3's structural discipline).
 * am_timing_t is a typedef for struct am_timing, so a caller holding
 * the typedef can pass it here without a cast.
 */
struct am_timing;

/*
 * R0410 (ADR-0026 Decision 4): the same shape again, for the storage
 * view am_chipset_tick's fetch engine reads through. THE PROPERTY THIS
 * DECLARATION KEEPS TRUE, and it is the reason it is a forward
 * declaration rather than an include: this header NEVER includes
 * am_memory.h, and am_memory.h never includes this one, so ADR-0015
 * Alternative E3's TYPE-LEVEL acyclicity survives a release in which
 * the CALL chain Memory -> Bus -> Chipset -> Memory forms on every
 * single fetch. The chain terminates because the untimed storage
 * sextet cannot re-enter the bus - a structural argument, not a
 * convention (and tests/check_bus_discipline.sh's third check is its
 * guard).
 */
struct am_memory;

struct am_den_record;
typedef struct am_chipset {
    int initialized;

    /*
     * The interrupt level the chipset PRESENTS on IPL2-IPL0.
     *
     * F-11's semantics exactly - the request IS the level being held,
     * not an event that was delivered once: "Interrupt requests
     * arriving at the processor do not force immediate exception
     * processing, but the requests are made pending. Pending interrupts
     * are detected between instruction executions" (M68000 User's
     * Manual Sec 6.3.2). 0 is the valid idle encoding, "all lines
     * negated indicates no interrupt request", and is the value at
     * init and at reset.
     *
     * R0407 (ADR-0023 Decision 3/4) REWRITES THE REST OF THIS CONTRACT.
     * R0353 shipped the field with a block headed "NO SOURCE WRITES IT
     * YET", which named this deterministic INTERFACE STATE that tests
     * drove directly - the only honest description available while Paula
     * did not exist. That era ends here and the block is SUPERSEDED
     * rather than kept beneath its update, because unlike R0326's
     * quarantine trail there is nothing left of it that is still true:
     *
     *   ipl is DERIVED, and Paula is its only author. It is recomputed
     *   from `intreq & intena & $3FFF` (with INTEN clear meaning no
     *   level at all) at two deterministic points - inside
     *   am_chipset_tick after the CIA lines are sampled, and at the end
     *   of any INTENA/INTREQ write. It is never a cache: no reader
     *   derives it lazily, which is what keeps a memcmp of two chipsets
     *   a legitimate determinism check.
     *
     * WHAT IT IS NOT: the level the CPU sees. The expansion connector
     * drives the same three wires without passing through Paula
     * (rkm_0305), so its raw drive lives on the bus as
     * am_bus_t.external_ipl and the machine's boundary poll composes the
     * two - convention CC-9, a bitwise OR, applied at the READ point and
     * nowhere else (ADR-0023 Decision 4). A test that wants to present a
     * level to the CPU without programming Paula drives THAT field; this
     * one answers only "what is the CHIPSET presenting", which is what
     * am_chipset_ipl's own sentence has always claimed and can now
     * claim accurately.
     */
    uint8_t ipl;

    /*
     * R0407 (ADR-0023 Decision 1): Paula's two interrupt control
     * registers - the enable mask and the request latch. Sec 15.6
     * assigns "custom registers" to the chipset outright, so unlike the
     * CIAs below no placement argument is needed.
     *
     * Stored widths per interpretation I-3 (AM_CHIPSET_INTENA_MASK /
     * AM_CHIPSET_INTREQ_MASK above). Scalars, because the no-pointer
     * constraint the CIA block below states applies to every field here
     * and because that is what makes machine_state_equal's memcmp cover
     * them for nothing.
     *
     * INTREQ IS A LATCH (F-II1: an interrupt request is "not
     * automatically reset"). Nothing clears a bit except a program's own
     * INTREQ write and am_chipset_reset - in particular a CIA releasing
     * its /IRQ line does not, which is the property the acceptance suite
     * asserts and the reason a handler carries two separate obligations.
     */
    uint16_t intena;
    uint16_t intreq;

    /*
     * R0409 (ADR-0025 Decision 3): AGNUS's DMA control register - the
     * whole of Agnus's state in this codebase, and it is one scalar.
     *
     * Stored width AM_CHIPSET_DMACON_MASK. A scalar for the reason the
     * CIA block below states as a standing constraint, which ADR-0025
     * Alternative B re-argued and re-adopted: no pointer may ever enter
     * am_chipset_t, and eight test files' cross-instance memcmp covers
     * this field for nothing because of it.
     *
     * WHAT IT DOES NOT DO, this Release, stated plainly so the register
     * is not machinery pretending to work (ADR-0025 D3): NO ENABLE BIT
     * GATES ANYTHING. No production path consults DMAEN or any channel
     * bit - the bits are stored, readable, and become load-bearing as
     * each channel arrives, DMAEN's master role (F-AG5) binding those
     * successors. The BEAM registers are not among them either: they
     * read the master clock, which no enable bit has ever controlled.
     *
     * Reset value 0 - convention CC-13 over a GENUINE SILENCE. node0171
     * sources THAT the chipset resets ("works much like external reset
     * or power on"); no cached node states DMACON's power-on value, so 0
     * is the deterministic choice and is labelled one. Discharge:
     * Kickstart-era evidence, or hardware documentation of the power-on
     * register state.
     */
    uint16_t dmacon;

    /*
     * R0410 (ADR-0026 Decision 1) - THE BITPLANE FETCH MACHINERY, and
     * every one of it is a SCALAR for the reason the CIA block below
     * states as a standing constraint: no pointer may ever enter
     * am_chipset_t. That constraint is what makes ADR-0026's own
     * central decision possible - the storage view the fetch reads
     * through is THREADED AS A CALL ARGUMENT and never stored
     * (Alternative A, rejected: one pointer breaks nine test files'
     * cross-instance memcmp by construction), so nine determinism
     * suites cover all eleven fields below for nothing.
     *
     * EVERY ONE OF THEM HAS AN EXPLICIT ZEROING LINE in
     * am_chipset_reset. That function may not memset the struct -
     * `initialized` has to survive - and one omission is a
     * non-deterministic machine after a RESET instruction.
     *
     * bplcon0   - stored WHOLE; the engine consumes HIRES (bit 15) and
     *             BPU2-0 (bits 14-12) and nothing else. Reset 0 is
     *             SOURCED for LPEN/LACE/ERSY ("reset on power up",
     *             F-AG13/node0022) and convention for the rest. SINCE
     *             R0431 one more bit leaves this file: LACE (bit 2) is
     *             read by am_chipset_interlace_enabled and consumed by
     *             the master clock, and reset 0 there means a
     *             chipset-only reset makes the next field the SHORT one
     *             with no special case - the bus republishes the
     *             difference before the next tick.
     * bpl_pt    - six 18-bit word pointers, bits 18:1 live, bit 0
     *             forced 0, MASKED AFTER EVERY UPDATE.
     * bpl1mod / bpl2mod - SIGNED (F-BP10: "the modulo is two counts
     *             less than the difference between the address of the
     *             next word you want to fetch and the address of the
     *             last word that was fetched"), added at each fetch
     *             line's end, odd planes and even planes separately.
     * ddfstrt / ddfstop - stored raw; the hardware mask (F-BP8) and
     *             the hardware clamp (F-BP9) are applied where they are
     *             CONSUMED, in am_chipset.c's one window computation.
     * diwstrt / diwstop - stored whole. The VERTICAL halves gate the
     *             fetch (node002C: "the vertical bitplane DMA timing is
     *             identical to the display windows"); the HORIZONTAL
     *             halves were stored-not-consumed from R0410 to R0426
     *             and are CONSUMED BY den_tick SINCE R0427 (ADR-0037
     *             D3 step 4) - HSTART = DIWSTRT bits 7-0, HSTOP =
     *             DIWSTOP bits 7-0 + 256, in lores pixel positions.
     *             The vertical halves keep their ONE spelling: den_tick
     *             calls bpl_vertical_open rather than repeating V8 = /V7.
     * bpl_dat   - the six landing latches, also CPU-writable (sourced).
     * bpl_fetched - "a fetch has run since the last modulo add". The
     *             per-CCK modulo boundary's only memory.
     * bpl_claimed - THIS colour clock's claim, and the SINGLE SPELLING
     *             of it (ADR-0026 D3). The tick decides and records;
     *             am_chipset_bitplane_claims READS the fact and
     *             recomputes nothing, so the arbiter can never consult
     *             a prediction. Cleared at the head of every tick.
     */
    uint16_t bplcon0;
    uint32_t bpl_pt[6];
    int16_t  bpl1mod;
    int16_t  bpl2mod;
    uint16_t ddfstrt;
    uint16_t ddfstop;
    uint16_t diwstrt;
    uint16_t diwstop;
    uint16_t bpl_dat[6];
    uint8_t  bpl_fetched;
    uint8_t  bpl_claimed;

    /*
     * R0411 (ADR-0027 Decision 2) - THE COPPER, and every one of its
     * EIGHT fields is a SCALAR under the same standing constraint the
     * block above states: no pointer may ever enter am_chipset_t. The
     * Copper's instruction fetch reads chip storage through the view
     * am_chipset_tick is HANDED (R0410's threaded argument, consumed
     * unchanged), so nothing here points anywhere and the ten
     * cross-instance memcmp suites cover all eight for nothing.
     *
     * EVERY FIELD HAS ITS OWN LINE IN am_chipset_reset, for the reason
     * the bitplane block gives: reset may not memset the struct, and
     * one omission is a non-deterministic machine after a RESET
     * instruction.
     *
     * cop_pc    - the program counter, bits 18:1, MASKED AFTER EVERY
     *             ADVANCE with AM_CHIPSET_BPL_PT_MASK. Reset 0 -
     *             convention CC-17, over a silence the source itself
     *             admits (node002A: a jump register "initialized and
     *             its jump strobe address hit after power-up ... insures
     *             a determined startup address and state" - i.e.
     *             without software's act, none is guaranteed).
     * cop1lc /
     * cop2lc    - the two location registers, 18-bit, composed from
     *             their H and L halves exactly as BPLxPT is (F-CP6).
     *             COP1LC is what the vertical blank reloads from.
     * copcon    - AM_CHIPSET_COPCON_CDANG and nothing else; reset 0 is
     *             SOURCED (node0029).
     * cop_ir1 /
     * cop_ir2   - the internal instruction register, both words. It is
     *             OBSERVABLE STATE, not a register: COPINS $08C is the
     *             dummy address the Copper generates while loading it,
     *             not an address anyone writes (Decision 1).
     * cop_state - one of the five AM_CHIPSET_COP_* values above.
     * cop_claimed - THIS colour clock's claim, the same SINGLE-SPELLING
     *             pattern bpl_claimed is (ADR-0027 D3): the tick
     *             decides and records, am_chipset_copper_claims reads
     *             the fact and recomputes nothing. Cleared at the head
     *             of the Copper's own stage, every colour clock.
     */
    uint32_t cop_pc;
    uint32_t cop1lc;
    uint32_t cop2lc;
    uint16_t copcon;
    uint16_t cop_ir1;
    uint16_t cop_ir2;
    uint8_t  cop_state;
    uint8_t  cop_claimed;

    /*
     * R0412 (ADR-0028 Decision 1) - THE EIGHT SPRITE CHANNELS, SEVEN
     * ARRAYS OF EIGHT, and every one of them a SCALAR ARRAY under the
     * standing constraint the CIA block below states: no pointer may
     * ever enter am_chipset_t. The channels' fetch reads chip storage
     * through the view am_chipset_tick is HANDED (R0410's threaded
     * argument, consumed unchanged for the third time), so nothing here
     * points anywhere and the ten cross-instance memcmp suites cover
     * all fifty-six fields for nothing - which is exactly why ADR-0028
     * D1 kept them scalars.
     *
     * EVERY ARRAY HAS ITS OWN EIGHT LINES IN am_chipset_reset, for the
     * reason the two blocks above give: reset may not memset the
     * struct, and one omission is a non-deterministic machine after a
     * RESET instruction.
     *
     * spr_pt    - eight 18-bit word pointers, bits 18:1 live, bit 0
     *             forced 0, MASKED AFTER EVERY ADVANCE. DYNAMIC - the
     *             channel increments them - and NEVER reloaded by
     *             hardware: "must be initialized by the processor or
     *             Copper every vertical blank time" (F-SP7). A stale
     *             pointer re-reads whatever it points at, faithfully.
     * spr_pos   - SV7-0 in bits 15-8, SH8-1 in bits 7-0 (F-SP3).
     * spr_ctl   - EV7-0 in bits 15-8, ATT bit 7, SV8 bit 2, EV8 bit 1,
     *             SH0 bit 0. Stored WHOLE and raw, which is what lets
     *             SRC-3 - chapter 4 prints the reserved span as bits
     *             6-3, Appendix A prints "06-04" and has no bit-3 row -
     *             be RECORDED rather than decided: the engine derives
     *             only VSTOP/SV8/EV8, so both readings give identical
     *             behaviour. Trigger: a release that consumes bit 3.
     * spr_data /
     * spr_datb  - node00CF's "holding registers for the data obtained
     *             by DMA cycles". Written by the channel and, in manual
     *             mode, by the processor (F-SP9).
     * spr_armed - set by a DATA write, cleared by a CTL write (F-SP4/
     *             F-SP9 - "writing this address disables sprite
     *             horizontal comparator circuit"). CONSUMED SINCE R0428
     *             (ADR-0038 D3): den_sprites tests it at every lores
     *             pixel boundary, and only an ARMED channel can match
     *             its HSTART and load the converters below. R0412 wrote
     *             the write semantics and R0428 gave them their video
     *             meaning; nothing about the write path changed. A CTL
     *             write clears it and therefore stops any FURTHER load,
     *             but a converter already shifting finishes its sixteen
     *             bits - Figure 4-13 wires the ARM latch's reset into
     *             the load gate only (convention C-DS10).
     * spr_state - one of the three AM_CHIPSET_SPR_* values above.
     *
     * R0428 (ADR-0038 D1) ADDS DENISE'S HALF OF THESE CHANNELS - the
     * four arrays below, which are the sprite side of Figure 4-13 and
     * are written by den_tick, never by spr_tick:
     *
     * spr_sr_a /
     * spr_sr_b  - the two PARALLEL-TO-SERIAL CONVERTERS per channel,
     *             loaded from spr_data / spr_datb when the beam's lores
     *             position equals HSTART = (spr_pos & $FF) << 1 |
     *             (spr_ctl & 1) and the channel is armed ("When a
     *             horizontal comparison occurs, the buffers are dumped
     *             into shift registers and serially outputted to the
     *             display, MSB first on the left" - node0040). Shifted
     *             LEFT once per LORES pixel, whatever the playfield's
     *             resolution (F-DS9).
     * spr_sr_left - bits remaining, 16 at a load, 0 = the converter has
     *             emitted all sixteen and outputs 0 - transparent until
     *             the next load (F-DS3's grounded shift-in).
     * spr_out   - the channel's HELD two-bit code for the current LORES
     *             pixel: bit 0 from spr_sr_a (the LOW descriptor word,
     *             SPRxDATA), bit 1 from spr_sr_b (the HIGH one,
     *             SPRxDATB) - F-DS5, node00BC/node00C8. It is a LATCH
     *             and not a temporary, the den_out shape: taken at the
     *             pixel boundary and held through the pixel's second
     *             hires period, which is what makes a sprite pixel
     *             1/320th of the screen in both resolutions.     *
     * NO spr_claimed EXISTS, and the absence is a decision (ADR-0028
     * D4, C-15): the sprite slots are ODD, so a sprite claim can never
     * deny the 68000 or the Copper and the arbiter has no question to
     * ask. (R0496, C-BL22: a sprite-TAKEN odd slot is not open, so a
     * nasty-off release cannot land on it and the 68000's grant moves
     * to the next open slot - a deferral by the open test, not a
     * denial by a claim; R0496's test case 3.)
     *
     * R0426 DISCHARGED THAT DEFERRAL WITHOUT ADDING ONE (ADR-0036 D6).
     * The blitter needs "was this odd slot REQUESTED" for node012B's
     * open-slot rule, and it gets the answer from `dma_slot_taken` - a
     * per-colour-clock scalar OWNED BY am_chipset_tick and set by the
     * three fixed-slot engines at the point each actually transfers -
     * not from a per-channel claim scalar. So the sprite channels still
     * have none, their slot use reaches the arbiter only through
     * blt_claimed and only when a blit is competing, and C-15 holds:
     * without a blit nothing reads it and the CPU's eligibility is
     * exactly what it was.
     */
    uint32_t spr_pt[8];
    uint16_t spr_pos[8];
    uint16_t spr_ctl[8];
    uint8_t  spr_state[8];

    /*
     * R0413 (ADR-0029 Decision 1) - THE FOUR AUDIO CHANNELS, FOURTEEN
     * ARRAYS OF FOUR plus one register, and every one of them a SCALAR
     * ARRAY under the standing constraint the CIA block below states:
     * no pointer may ever enter am_chipset_t. The channels' fetch reads
     * chip storage through the view am_chipset_tick is HANDED (R0410's
     * threaded argument, consumed unchanged for the fourth time), so
     * nothing here points anywhere and the eleven cross-instance memcmp
     * suites cover all fifty-seven fields for nothing.
     *
     * EVERY ARRAY HAS ITS OWN FOUR LINES IN am_chipset_reset, for the
     * reason the three blocks above give - a field left out keeps its
     * pre-reset value, and one omission is a non-deterministic machine.
     *
     * ADR-0029 D1 ENUMERATES FOURTEEN PER CHANNEL (the fourteenth,
     * `aud_datpend`, was amended into D1 at this release's own Gate 4
     * after Gate 3 found it structurally required - the rule-14 record
     * lives in the ADR's status trail): D2's arc table uses `AUDxDAT` as a CAUSE (001->101,
     * 101->010) and as a GATE (the 011->010 triple), and that signal
     * means "a word has arrived in the holding latch and the machine has
     * not consumed it yet" - a condition that MUST survive across colour
     * clocks, because a word fetched at the channel's slot is consumed
     * at a word boundary up to a whole period later. None of D1's
     * thirteen can carry it: `aud_dat` holds the datum (every 16-bit
     * value is legal, so no sentinel exists), and `aud_dr` is the
     * REQUEST, which D9's re-raise rule makes non-complementary. The
     * Gate 2 attempt-4 reviewer's independent simulator
     * (releases/R0413_Audio_DMA/docs/evidence/sim4.py) reached the same
     * conclusion mechanically: its `dat_pending` is this field. D1's
     * count is the one thing in the ADR this implementation does not
     * satisfy literally; Gate 4 owns the amendment.
     *
     * aud_lc     - LOCATION, 18-bit, composed from LCH/LCL exactly as
     *              BPLxPT is (F-14). "Not a pointer register"
     *              (node0014): the channel NEVER advances it, and
     *              re-reads it at every block restart (node00DB).
     * aud_len    - length in WORDS, the software register.
     * aud_per    - period in colour clocks (node00DD/00DE's own unit).
     * aud_vol    - RAW store. node0017's 65-level encoding (bit 6
     *              forces maximum, bits 5-0 the 64 levels) is DAC-side
     *              and this release has no DAC, so the word is kept
     *              whole and consumed by nobody (the C-12/I-6
     *              stored-not-consumed SHAPE, named by its historical
     *              label: LACE itself left that family at R0431, when
     *              the master clock began consuming it, and I-6 was
     *              discharged in the same release).
     * aud_dat    - the holding latch. Written by the channel's own DMA
     *              and by the processor (F-AU2's P column), through the
     *              one write path.
     * aud_ptr    - the WORKING pointer, the figure's back-up location.
     *              18-bit, MASKED AFTER EVERY UPDATE, reloaded from
     *              aud_lc at a restart fetch (AUDxDSR).
     * aud_lencnt /
     * aud_percnt - the working counters. TERMINAL COUNT AT VALUE 1
     *              (F-AU14c): lenfin/perfin are true when the counter
     *              READS 1, the value itself counted as one tick - the
     *              manual's own 124-ticks arithmetic requires it.
     *              [R0559 / ADR-0041 Amendment A1 D2, RATIFIED 2026-11-15:
     *              the period counter's field is RENAMED aud_percnt_stored,
     *              because its meaning changed: it is exact only when
     *              aud_lazy_debt is 0, or for a quiet channel. Its exact
     *              value - the model's counter as ADR-0029 D1 ratified it -
     *              is am_chipset_aud_percnt(chipset, x): stored minus the
     *              debt for a non-quiet channel, stored for a quiet one.
     *              The rename is the structural guard (A1 D6): a reader
     *              that names the old field fails to compile, and one that
     *              names the new field is found by
     *              tests/check_audio_lazy_structure.sh. aud_lencnt is not
     *              deferred and keeps its name and meaning.]
     *
     * R0559 (ADR-0041 Amendment A1, RATIFIED 2026-11-15) - THE DEFERRED
     * COUNTDOWN'S TWO FIELDS, documented here beside the counter they
     * defer and DECLARED AT THE END OF THIS STRUCT (after clx_merged), the
     * project's convention for gate state (ser_quiet's block below; R0433,
     * R0434): frozen suites compare this struct's prefix up to
     * offsetof(am_chipset_t, clxdat), and the prefix stays untouched. The
     * consequence is named (A1 D2): a prefix comparison covers
     * aud_percnt_stored but NOT the debt, so it is the one kind of
     * comparison that can report EQUAL for two machines whose exact
     * counters differ; check_audio_lazy_structure.sh (d) lists every one
     * with its disposition.
     *
     *   aud_lazy_debt - colour clocks whose decrement has been skipped and
     *              not yet subtracted from the stored counters of the
     *              non-quiet channels. Reset 0. A REPRESENTATION counter
     *              internal to this engine, never time owed between
     *              processes: it has nothing to do with the per-line CPU
     *              debt Manifest v2.2 withdrew (section 17.3) or with the
     *              bus's cycle_cck_debt.
     *   aud_lazy_left - how many more colour clocks may be skipped before
     *              the next evaluation (0 = evaluate every clock, the
     *              behaviour before R0559). Reset 0.
     *
     * BOUNDS (A1 D2): left is at most 65,534 (a counter of 65,535 minus
     * 1), so the debt between two payments is at most 65,534, and at most
     * 226 on a real clock, because the slot window ($0D..$13) forces an
     * evaluation every line. uint16_t would suffice; uint32_t avoids
     * narrowing casts in the payment.
     *
     * THE INVARIANTS (A1 D2), asserted by R0559's differential harness
     * after every colour clock, every register write and every reset:
     * (1) every skipped colour clock moves exactly one from left to debt;
     * the only other changes to either field are an evaluated colour clock
     * (it pays: debt = 0, and sets left), an AUDx or DMACON write (it pays
     * and sets left = 0) and reset/init (both 0); (2) while debt != 0 or
     * left != 0, every non-quiet channel is in 010 or 011 and its exact
     * counter is at least left + 1; (3) a quiet channel's stored counter
     * equals its period register and is never decremented.
     * aud_outbuf - pbufld's target, STORED AND NOT CONSUMED: the DAC
     *              path (penhi's byte selection, the volume
     *              application) is the audio-output release's.
     * aud_state  - one of the five AM_CHIPSET_AUD_* sq2-0 codes above.
     * aud_dr     - AUDxDR, the pending data request.
     * aud_dmasen - the RESTART-request flag, a FIELD and not a
     *              derivation (ADR-0029 Alternative E): the 000->001 arc
     *              sets it OUTSIDE the lenfin case, by the figure's own
     *              NOTE, so deriving it from lenfin would special-case
     *              exactly where the source does not. Set at 000->001
     *              and whenever lenfin holds at a request-raising arc;
     *              cleared when the request is served. AUDxDSR =
     *              AUDxDR AND dmasen.
     * aud_intreq2 - the ONE-WORD-PERIOD interrupt pipeline: set at the
     *              lenfin boundary, consumed at the next 011->010, which
     *              is where AUDxIR actually goes out (the glossary:
     *              "Request comes out after the next 011->010
     *              transition"). This is what puts block-done one full
     *              word period after the last word begins output.
     * aud_datpend - the deviation above: AUDxDAT as the arcs' own
     *              cause/gate.
     */
    uint32_t aud_lc[4];
    uint16_t aud_len[4];
    uint16_t aud_per[4];
    uint16_t aud_vol[4];
    uint16_t aud_dat[4];
    uint32_t aud_ptr[4];
    uint16_t aud_lencnt[4];
    uint16_t aud_percnt_stored[4];   /* R0559 (ADR-0041 A1 D2): was aud_percnt; exact through am_chipset_aud_percnt */
    uint16_t aud_outbuf[4];
    uint8_t  aud_state[4];
    uint8_t  aud_dr[4];
    uint8_t  aud_dmasen[4];
    uint8_t  aud_intreq2[4];
    uint8_t  aud_datpend[4];

    /*
     * R0437 (ADR-0045 D3) - THE DAC's SELECTED OUTPUT BYTE, one per
     * channel: the penhi-picked 8-bit SIGNED sample (node00DA/node00D7,
     * -128..+127). Stored at exactly two arc instants inside aud_tick
     * (D3/C1/C7): the HIGH byte at pbufld1 - a fresh word is in
     * aud_outbuf and state 010 will output it, and all three pbufld1
     * arcs set aud_state := 010 immediately after - and the LOW byte at
     * the 010->011 flip, where state 011 begins outputting the same
     * word's second sample. The byte is selected EXPLICITLY from
     * aud_outbuf per instant, NEVER by reading aud_state mid-arc:
     * aud_pbufld1 runs BEFORE aud_state is updated and is shared across
     * arcs, so an aud_state-driven pick would be off by one (C7).
     *
     * THE VOLUME IS NOT STORED HERE. am_chipset_audio_output reads
     * AUDxVOL LIVE at call time (D2/D3): the deep investigation
     * established that volcntrld is the volume COUNTER's raster
     * phase-reset, not a value latch, so a mid-playback AUDxVOL write
     * and an attach-volume delivery both take effect within the
     * hardware's <=64-CCK raster (node00E7 tremolo, RKM node0035
     * ADCMD_PERVOL) - which a stored product would break. No aud_volcnt
     * field and no stored product exist, by that finding.
     *
     * A quiescent channel is NEVER re-stored (its arcs do not run -
     * R0432's aud_quiet gate is untouched), so it holds its last byte:
     * the faithful waveform sample-and-hold (C6). The whole-struct
     * memcmp of the determinism suites covers this field for nothing
     * (C5): it is new machine state, so a whole-struct golden
     * legitimately regenerates once it is non-zero (C4), while every
     * ADR-0029 observable stays byte-identical.
     */
    int8_t   aud_outsample[4];

    /*
     * R0432 (ADR-0041 Decision 1) - THE QUIESCENCE MASK: bit x set iff
     * channel x is QUIESCENT, which is DEFINED as
     *
     *     aud_state[x] == AM_CHIPSET_AUD_IDLE
     *  && !aud_on(x)                            (DMAEN and AUDxEN, node0170)
     *  && aud_percnt[x] == aud_per[x]
     *
     * and nothing else. It is a CACHE of that definition, never a
     * decision of its own, and no register read can see it.
     *
     * WHY THE THIRD TERM IS IN THE PREDICATE, because it is the one a
     * reader would leave out (Gate 2 attempt 1's B-1): the three exit
     * arcs into 000 carry NO actions (ADR-0029 D2), and 011->000 fires
     * AT perfin - so a channel can ENTER 000 with aud_percnt == 1, and
     * the idle self-arc's percntrld on the NEXT colour clock is real
     * work the ungated model performs. The reusable form of the
     * finding: a quiescence predicate must include every equality the
     * idle arc would restore, not merely the state and the enable.
     * (The other two exits differ, and the difference is asserted:
     * after 001->000 and 101->000 no arc between the 000->001 load and
     * the exit touched aud_percnt, so the channel is quiescent on the
     * exit clock itself - attempt 2's C-3.)
     *
     * THE INVARIANT HAS TWO PARTS AND THEY ARE NOT THE SAME STRENGTH
     * (attempt 2's C-2). SOUNDNESS - a set bit implies its definition -
     * holds at EVERY instant, and it is what the equivalence rests on.
     * COMPLETENESS - the bit EQUALS the definition - holds at the end
     * of any tick in which nothing wrote that channel's inputs after
     * aud_tick's point (ADR-0029 D7's write-ordering contract puts a
     * Copper MOVE later in the same colour clock). ADR-0041 D2's
     * invalidation rules are deliberately OVER-APPROXIMATE - a
     * value-neutral AUDxVOL write clears a bit whose definition is
     * still true - and over-approximation is the safe direction: it
     * costs one extra arc evaluation, never a missed one.
     *
     * WHY IT LIVES IN THE STRUCT: the cross-instance memcmp
     * determinism suites compare WHOLE machines, and two machines in
     * the same state must carry the same mask. That is the same
     * argument that put dma_slot_taken, bpl_claimed and the other
     * derived per-CCK scalars here at R0410-R0426.
     *
     * RESET AND INIT ARE BOTH 0x0F, and both are written explicitly:
     * after either, every channel is in 000 (ADR-0029 D1's reset
     * values), DMACON is 0 so AUDxON is false, and percnt == per == 0 -
     * all three terms hold. am_chipset_init needs its own line for the
     * reason pot_open/pot_pin/joy_pins/ser_rxd need theirs: init
     * memsets and then writes every field whose canonical value is not
     * zero, and it does not call am_chipset_reset.
     */
    uint8_t  aud_quiet;

    /*
     * R0413 (ADR-0029 Decision 1): Paula's "Audio, disk, UART control"
     * register (node0012), the SET/CLR idiom's fourth subject and
     * ADKCONR's only content. Stored width AM_CHIPSET_ADKCON_MASK;
     * reset 0 - convention CC-13's shape over the same node0171
     * silence, and here the value has an immediate meaning that makes
     * it the deterministic choice: no channel is attached.
     */
    uint16_t adkcon;

    /*
     * R0416 (ADR-0031 Decision 1) - THE DISK CONTROLLER, NINE SCALARS,
     * every one of them under the standing constraint the CIA block
     * below states: no pointer may ever enter am_chipset_t. The engine
     * reads AND WRITES chip storage through the view am_chipset_tick is
     * HANDED (R0410's threaded argument, consumed for the fifth time and
     * for the first time NON-CONST - ADR-0031 D9), so nothing here
     * points anywhere and the cross-instance memcmp suites cover all
     * EIGHTEEN fields - these nine and R0464's nine below - for nothing.
     *
     * EVERY FIELD HAS ITS OWN LINE IN am_chipset_reset, for the reason
     * the four blocks above give - a field left out keeps its pre-reset
     * value, and one omission is a non-deterministic machine. All reset
     * values are 0.
     *
     * `dsk_datpend` IS RETIRED (R0464, ADR-0031 Amendment A1, A1.2 item
     * 1, RATIFIED 2026-09-16). It was a TENTH scalar and a recorded
     * R0416 Gate 3 deviation: with a one-word buffer the model had to
     * know that the buffered word HAD NOT MOVED YET, or one arrival
     * would have been written at every slot of the line. The FIFO
     * answers that question by construction - `dsk_fifo_n` says how many
     * words are waiting, and a slot that finds none does nothing - so
     * the field has no question left to answer and is removed rather
     * than left as a second, silent spelling of an occupancy count.
     *
     * dsk_pt      - the 18-bit pointer, composed from DSKPTH/DSKPTL
     *               exactly as BPLxPT is (F-DK1) and MASKED with
     *               AM_CHIPSET_BPL_PT_MASK after every update. Unlike
     *               AUDxLC this one IS a pointer register: node0192's
     *               "After each transfer occurs, the value of the
     *               pointer is incremented" is the channel advancing
     *               this field, and nothing reloads it.
     * dsk_len     - the RAW last-written DSKLEN word. See the field
     *               macros above for why all three of its fields are
     *               kept whole; bit 15 here is the interlock's entire
     *               memory.
     * dsk_sync    - DSKSYNC $07E, "typically ... the magic MFM sync
     *               mark value, $4489" (node0195).
     * dsk_dat     - THE DATA REGISTER, and after R0464 it is NOT the
     *               transfer's carrier: the FIFO is. Its THREE SITES are
     *               ratified and unchanged (A1.2 item 2) - DSKDAT $026
     *               writes it, every arriving word loads it, and a write
     *               slot's fetch loads it - and DSKDATR $008 reads it
     *               back (CC-27) while WORDEQUAL compares it (M-8). The
     *               serializer's take does NOT touch it. DISCLOSED: in
     *               the write direction it now follows the FETCH cadence,
     *               so it LEADS the presented word by up to three words,
     *               and DSKDATR and WORDEQUAL follow that time series.
     * dsk_lencnt  - the WORKING length, latched at the arming write and
     *               decremented once per word - at ADMISSION on a read,
     *               at the FETCH on a write (A1.2 items 4 and 6). u32
     *               since R0464, because A1 latches LENGTH 0 as 65,536
     *               outright and tests `> 0` everywhere, which gives
     *               exactly the ratified count (F-17's AUDxLEN shape)
     *               without relying on a u16 wrap. Both emulators finish
     *               a LENGTH 0 arm immediately; that dissent is recorded
     *               and NOT taken (Manifest Sec 6.5 - no source decides
     *               it, so the ratified behaviour stands).
     * dsk_active  - THE DOUBLE-WRITE INTERLOCK'S PRODUCT (F-DK2). Set
     *               when a DSKLEN write has bit 15 set AND the previous
     *               write's bit 15 was set too; cleared by any
     *               bit-15-clear write and at completion. It is what
     *               node0192's "must be turned on twice" means as state.
     * dsk_synced  - WORDSYNC state, a DIFFERENT LIFETIME: set at every
     *               DSKSYNC match, cleared WITH dsk_active and at no
     *               other time [R0565: and by a starting DSKLEN write
     *               (ADR-0031 A3, CC-42)] - so it SURVIVES a DMACON suspend and a
     *               resumed transfer continues mid-stream without
     *               re-syncing (ADR-0031 D3 / M-11, a stated choice no
     *               source makes; part of CC-26's row).
     * dsk_byt     - DSKBYTR bit 15. Set by every arriving word, cleared
     *               by a read of DSKBYTR (node0193) - the read effect.
     * dsk_bytdata - DSKBYTR bits 7-0. CC-25: the feed is WORD-granular
     *               (the DMA quantum) and this is the last word's LOW
     *               byte. The manual describes byte-at-a-time arrival;
     *               modelling byte granularity would need a bit clock
     *               this release does not have. Disclosed; trigger: the
     *               drive layer or byte-level evidence.
     */
    uint32_t dsk_pt;
    uint16_t dsk_len;
    uint16_t dsk_sync;
    uint16_t dsk_dat;
    uint32_t dsk_lencnt;
    uint8_t  dsk_active;
    uint8_t  dsk_synced;
    uint8_t  dsk_byt;
    uint8_t  dsk_bytdata;

    /*
     * R0464 (ADR-0031 Amendment A1, RATIFIED 2026-09-16, A1.2 item 1) -
     * THE CONTROLLER FIFO AND THE CONTROLLER'S OWN WRITE SERIALIZER
     * CLOCK. NINE FIELDS, declared in the order the Gate 1
     * specification's table gives them (specs/disk_controller_fifo.md
     * Sec 1.1), and asserted with offsetof beside the
     * sizeof(am_machine_t) assertion in src/hal/rpi4/main.c - the
     * layout obligation A1.2 item 1 leaves to Gate 3.
     *
     * WHY THEY EXIST. The ratified one-word buffer cannot carry a real
     * drive's words: at one word per 112 CCK against three slots on a
     * 227-CCK line it loses 48.9 % of read words and 65.5 % of write
     * words (A1.1). Paula holds AT LEAST TWO words with flow control on
     * its own side (the primary floor, R0462's Gate 0 addendum 2), and
     * both emulators model THREE (hypothesis grade, ADR-0027 A1.6(2)).
     *
     * dsk_fifo     - the queue between the serializer and the DMA slots,
     *                OLDEST FIRST. A read slot moves dsk_fifo[0] to chip
     *                RAM; a serializer boundary takes dsk_fifo[0] out to
     *                the drive. Depth 3 is the emulators' figure, kept
     *                over the primary floor of 2 for margin: at 100-111
     *                CCK per word the read peak IS 3 (A1.6).
     * dsk_fifo_n   - 0..3, how many entries are occupied. The queue's
     *                only length: there is no head index, because both
     *                consumers take the oldest and the shift is three
     *                words wide.
     * dsk_wstarted - the write serializer HAS STARTED. Set at the fetch
     *                that fills the FIFO or takes the last remaining
     *                word (A1.2 item 6's start rule, this model's own
     *                convention - a serializer started earlier
     *                underruns when arming falls inside the slot
     *                window). Cleared at every arming and every disarm.
     * dsk_wser_cck - the serializer clock's PHASE, 0..111. A boundary
     *                falls at phase 0. The period is 112 CCK: ADKCON
     *                FAST's 2 us bit cell quantised at 7 CCK per cell
     *                (G2b, ADR-0060 S6). C-F3: FAST = 0 (4 us, GCR) is
     *                NOT modelled - the serializer runs at 112 CCK
     *                whatever FAST holds.
     * dsk_wser_run - the clock is RUNNING. Started only by a serializer
     *                start that finds it stopped, with a boundary at
     *                that instant; a start that finds it RUNNING leaves
     *                the phase alone, which is what gives a presented
     *                word its full period across a re-arm (re-phasing
     *                lost 40,770 words in 2.55 M measured re-arms, A1.3).
     *                It continues while a write is active or a word is
     *                presented, and stops otherwise.
     * dsk_wout     - THE WORD PRESENTED TO THE DRIVE for one serializer
     *                period. It is NOT dsk_dat: dsk_dat keeps its three
     *                ratified sites and during a write LEADS this word
     *                by up to three (A1.2 item 2).
     * dsk_wout_valid - a word is presented. am_chipset_disk_output is a
     *                QUERY over these two fields and consumes nothing.
     * dsk_overflows - C-F1, SATURATING at $FFFF: a word arriving with
     *                the FIFO full is not admitted, and is counted.
     * dsk_underruns - C-F2, SATURATING at $FFFF: a serializer boundary
     *                after the start that finds the FIFO empty with
     *                words still to write presents nothing, and is
     *                counted.
     *
     * BOTH COUNTERS RESET ONLY AT CHIPSET RESET (A1.2 item 1), which is
     * what lets a test read a whole configuration's total and what makes
     * them useless as a hidden data path: nothing in the model reads
     * them. They are disclosures, reachable only after a DMACON suspend
     * covering a disk slot while the transfer is active, at drive
     * cadences of 76 CCK per word or slower (A1.4).
     *
     * EVERY ONE OF THESE NINE HAS ITS OWN LINE IN am_chipset_reset, for
     * the reason the blocks above give, and NONE of them is a pointer -
     * the standing constraint below is unbroken, so the cross-instance
     * memcmp suites cover all of them for nothing.
     */
    uint16_t dsk_fifo[3];
    uint8_t  dsk_fifo_n;
    uint8_t  dsk_wstarted;
    uint8_t  dsk_wser_cck;
    uint8_t  dsk_wser_run;
    uint16_t dsk_wout;
    uint8_t  dsk_wout_valid;
    uint16_t dsk_overflows;
    uint16_t dsk_underruns;

    /*
     * R0417 (ADR-0032 Decision 1) - PAULA'S UART, ELEVEN SCALARS, and
     * the model's FIRST BIT-SERIAL MACHINERY: no DMA, no grid slot, no
     * arbiter surface, and a clock that is not the DMA grid but the
     * SERPER counter (node01A1: N+1 colour clocks per bit).
     *
     * Every field is under the standing constraint the CIA block below
     * states - no pointer may ever enter am_chipset_t - and every field
     * HAS ITS OWN LINE IN am_chipset_reset, for the reason the five
     * blocks above give: a field left out keeps its pre-reset value,
     * and one omission is a non-deterministic machine.
     *
     * THREE OF THE ELEVEN RESET NONZERO, and all three are the SOURCES'
     * OWN IDLE PICTURES rather than a convention (ADR-0032 D1, the CIA
     * $FFFF precedent - node0153's timer latches are the house's first
     * nonzero reset and its whole argument):
     *
     *   ser_tsr    = $0001, Figure 8-12's own picture of the empty
     *                transmit shift register ("all zeros from the last
     *                shift, plus the one bit in the bit-shifted-out
     *                position" - node01A4). Because the pin IS bit 0 of
     *                this register, that value is also what makes the
     *                idle line read MARK.
     *   ser_rxd    = 1, and ser_rx_prev = 1: a serial line IDLES AT
     *                MARK. An RXD field resetting to 0 would present a
     *                permanently-asserted start condition to a receiver
     *                that hunts for a 1->0 edge, and the model would
     *                receive a character nobody sent.
     *
     * WHAT IS DERIVED AND NEVER STORED: SERDATR's whole composition
     * (D4), the TSRE predicate (D2), and the bit interval
     * (ser_per & AM_CHIPSET_SERPER_RATE) + 1. A stored copy of any of
     * them would be a second spelling of a value this table already
     * holds - Alternative C's own argument, applied to state.
     *
     *   ser_per     - SERPER raw (LONG bit 15, RATE bits 14-0), stored
     *                 whole. The bit interval is computed from it at
     *                 the one place it is needed.
     *   ser_dat     - THE TRANSMIT BUFFER. A nonzero SERDAT write loads
     *                 it; the move to the shifter empties it.
     *                 **0 = EMPTY IS A CONVENTION and is labelled one
     *                 (m-13):** node01A5's "if all zeros are written to
     *                 this register, nothing will be transmitted" is a
     *                 statement about TRANSMISSION, not about encoding.
     *                 The two readings are behaviourally
     *                 indistinguishable - a word of $0000 has no stop
     *                 bit and so has nothing to transmit either way -
     *                 which is exactly why the cheaper one is taken and
     *                 named rather than a twelfth field being added.
     *   ser_tsr     - THE TRANSMIT SHIFT REGISTER, and the pin: TXD is
     *                 its bit 0, masked by UARTBRK. The start bit is
     *                 encoded by PREPEND at the move - `ser_tsr :=
     *                 word << 1`, so bit 0 becomes 0 and is transmitted
     *                 first - which is why NO PHASE FLAG EXISTS: the
     *                 start bit is not a state, it is a bit.
     *   ser_tx_cnt  - the per-bit CCK countdown, reloaded with
     *                 (RATE + 1) at every bit boundary. ZERO MEANS THE
     *                 SHIFTER IS AT REST, which is what lets a SERDAT
     *                 write restart transmission with no second flag.
     *   ser_rsr     - the receive shift register, filling LSB-first.
     *   ser_rx_cnt  - the receive interval countdown. ZERO MEANS
     *                 HUNTING FOR A START EDGE - the receiver's entire
     *                 "am I in a character" state, and the reason
     *                 eleven fields close (B-4). It is never zero
     *                 mid-character, because CC-28's first interval is
     *                 floor(3*(RATE+1)/2) >= 1 for every legal RATE.
     *   ser_rx_nbits- data bits collected so far this character.
     *   ser_datr    - the received word, composed per SRC-9 (LONG=0:
     *                 DB7-0 at 7-0, STP at 8; LONG=1: DB7-0 at 7-0,
     *                 DB8 at 8, STP at 9). SERDATR bits 9-0 read it.
     *   ser_rxd     - THE LIVE PIN LEVEL. am_chipset_serial_rx sets it
     *                 and does nothing else; SERDATR bit 11 reads it.
     *   ser_rx_prev - the pin's previous per-CCK sample: the start-EDGE
     *                 detector's memory, and the reason the receiver
     *                 hunts EDGES rather than LEVELS. The choice is
     *                 observable and was made for one behaviour
     *                 (ADR-0032 D1/D3): a sustained break looped back
     *                 must yield ONE character and then silence, where
     *                 a level-hunting receiver would yield an endless
     *                 stream of $00.
     *   ser_ovrun   - the overrun latch. Set when a character COMPLETES
     *                 with INTREQ.RBF still pending (CC-29, the
     *                 mechanism LABELLED AS INFERENCE), cleared ONLY by
     *                 an INTREQ write that clears bit 11.
     *
     * R0434 (ADR-0043 D1) - ser_quiet, THE UART'S QUIESCENCE MASK, and
     * it is DECLARED AT THE END OF THIS STRUCT with the other two
     * gates' flags rather than here, for the reason den_pf_quiet's own
     * block gives: two frozen suites compare this struct's PREFIX up to
     * offsetof(am_chipset_t, den_hist), and a field declared before
     * den_hist would break them for a reason no reader would connect to
     * quiescence. It is DOCUMENTED here, where a reader looking for a
     * serial field will look.
     *
     *   ser_quiet   - TWO BITS of DERIVED state. No register read can
     *                 see either; nothing the UART transmits, receives,
     *                 latches or raises depends on them.
     *
     *                   bit 0 (TX) = 1 iff ser_tsr == $0001
     *                                AND ser_dat == 0
     *                                AND ser_tx_cnt == 0;
     *                   bit 1 (RX) = 1 iff ser_rx_cnt == 0
     *                                AND ser_rx_prev == ser_rxd.
     *
     *                 Each bit is 1 exactly when its half's arc would
     *                 perform ONE IDEMPOTENT STORE and nothing else -
     *                 `ser_tx_cnt = 0` for a transmitter at rest,
     *                 `ser_rx_prev = ser_rxd` for a receiver hunting on
     *                 an unchanged pin - so that half's colour clock
     *                 may be skipped with no observable difference at
     *                 any instant (F-SQ1, F-SQ4).
     *
     *                 THE THIRD TX TERM GUARDS A WHOLE BIT INTERVAL,
     *                 not one clock, and that is why it is not
     *                 redundant: the shift that brings ser_tsr to
     *                 $0001 reloads ser_tx_cnt with ser_bit_interval(),
     *                 so for that entire final interval - 372 colour
     *                 clocks at the manual's own 9600-baud SERPER - the
     *                 first two terms already hold while the last bit
     *                 is still on the wire. The rest arc zeroes the
     *                 count on the clock after it reaches 1.
     *
     *                 BOTH BITS ARE PURE FUNCTIONS OF CURRENT STATE.
     *                 Each is re-derived from its own definition
     *                 immediately after its own arc runs, inside
     *                 ser_tick, so each EQUALS its definition at every
     *                 POST-TICK instant - the derived per-CCK scalars
     *                 of R0410-R0426 and R0432's aud_quiet are the
     *                 precedent, and unlike R0433's den_spr_quiet
     *                 neither is a function of the machine's
     *                 trajectory. Between two ticks a bit may be 0
     *                 while its definition is true, because the SERDAT
     *                 clear is unconditional by design (ADR-0043 D2: a
     *                 rule with no exception is the one a reader can
     *                 verify) and a value-neutral write therefore
     *                 clears a bit the next tick puts straight back.
     *                 That is over-approximation in the SAFE direction;
     *                 the unsafe one - a set bit whose definition is
     *                 false - never happens.
     *
     *                 RESET AND INIT: 0x03. From ADR-0032 D1's own
     *                 reset column: ser_tsr $0001, ser_dat 0,
     *                 ser_tx_cnt 0, ser_rx_cnt 0 and ser_rxd =
     *                 ser_rx_prev = 1 (MARK), so both definitions hold
     *                 and a machine that has just been composed or just
     *                 been reset gates both halves immediately.
     *
     *                 SERPER AND ADKCON DO NOT INVALIDATE IT, and that
     *                 omission is a decision rather than an oversight:
     *                 neither predicate reads ser_per or adkcon, the
     *                 idle arcs consume neither, and UARTBRK is a mask
     *                 applied at the TXD OBSERVABLE
     *                 (am_chipset_serial_tx), never inside the tick.
     */
    uint16_t ser_per;
    uint16_t ser_dat;
    uint16_t ser_tsr;
    uint16_t ser_tx_cnt;
    uint16_t ser_rsr;
    uint16_t ser_rx_cnt;
    uint16_t ser_datr;
    uint8_t  ser_rx_nbits;
    uint8_t  ser_rxd;
    uint8_t  ser_rx_prev;
    uint8_t  ser_ovrun;

    /*
     * R0418 (ADR-0033) - THE CONTROLLER PORTS. Nine members, 19 bytes.
     *
     * ONE INDEX CONVENTION, used by every array, every bit position
     * and every seam: i = port*2 + axis, axis 0 = X, 1 = Y. So
     * 0=P0X 1=P0Y 2=P1X 3=P1Y. Port 0 is the manual's "port 1" (LEFT,
     * J12, JOY0DAT/POT0DAT - node0109, node0038's "0=left controller
     * pair"). The POTGO/POTGOR bit for channel i is then ARITHMETIC
     * rather than a table: DAT at bit 8+2i, OUT enable at 9+2i, which
     * checks row by row against node018B's Table 8-4 (i=0 -> DATLX
     * bit 8 = "port 1, pin 5 (middle mouse button)"; i=3 -> DATRY
     * bit 14).
     *
     * THREE NONZERO RESETS, each argued rather than assumed:
     *   pot_open $0F - CC-36, a convention: nothing documents a
     *       default population, and the choice is guest-visible
     *       (after the first START all four counters free-run).
     *   pot_pin  $0F - CC-32, a convention: node018B makes the
     *       pull-up SOFTWARE's act ("set the proper pin to output,
     *       and drive the line high"), so no idle level is stated
     *       for an undriven pot pin.
     *   joy_pins $FF - TRANSCRIBED: node0183, "An open switch reads
     *       as '1', a closed switch as '0'."
     * They are mutually coherent under node010D's "An opened switch
     * corresponds to high resistance": an unconnected pin reads high
     * AND never crosses, one physical fact in two views. And
     * joy_pins $FF decodes to phase 0, which is what makes joy_cnt 0
     * correct rather than merely convenient.
     */
    uint8_t  pot_cnt[4];      /* the four pot counters */
    uint8_t  pot_target[4];   /* the crossing count; SEAM-set. In band,
                               * 0..255 ALL REAL - 255 is the NTSC full
                               * scale (262-7) and must stay reachable.
                               * Canonicalised to 0 while pot_open's bit
                               * is set, so two behaviourally identical
                               * machines never differ under memcmp. */
    uint8_t  pot_open;        /* bit i: this input never crosses */
    uint8_t  pot_running;     /* bit i: this counter is counting */
    uint8_t  pot_resetline;   /* discharge-window countdown, in lines */
    uint16_t potgo;           /* the raw POTGO word, START included */
    uint8_t  pot_pin;         /* bits 3-0: the EXTERNAL drive on each
                               * pot pin (0 = pulling low / pressed) */
    uint8_t  joy_cnt[4];      /* FULL 8-bit quadrature counters. The low
                               * two bits ARE the live pin phase, not a
                               * cached copy: node0038, "Bits 1 and 0 of
                               * each counter may be read to determine
                               * the state of these two clock pins", and
                               * Figure 8-3 draws an inverter and an XOR
                               * feeding those two cells directly. That
                               * is why there is no joy_prev field. */
    uint8_t  joy_pins;        /* bit port*4 + axis*2 + q; q=0 direct
                               * (H/V), q=1 quadrature (HQ/VQ) */

    /*
     * R0406 (ADR-0022 Decision 2): the two 8520 CIAs. ONE chip model
     * instantiated twice - the A500 carries two identical parts and
     * every difference between them is board wiring, so the wiring is
     * per-instance DATA and never per-instance code (Decision 1).
     *
     * Sec 15.6 classes the CIAs as DEVICE state, so the placement here
     * is a choice and is argued rather than cited: the chipset already
     * receives the per-CCK tick the CIAs need (ADR-0015 D4), it owns
     * the interrupt backbone they feed next release, and five test
     * files already memcmp am_chipset_t, so determinism verification is
     * inherited for free. (R0406 wrote "four" and R0406's own
     * test_machine_cia.c was the fifth - corrected in place by R0407,
     * which ADR-0023's Consequences names as already stale.)
     *
     * THAT LAST REASON IS ALSO A STANDING CONSTRAINT: no pointer may
     * ever enter am_chipset_t. A pointer would make two identical
     * machines compare unequal by address, and the free determinism
     * would silently become a false negative. am_cia_t is all scalars,
     * which is what keeps this true.
     */
    am_cia_t cia_a;
    am_cia_t cia_b;

    /*
     * R0407 (ADR-0023 Decision 5) as amended by R0530 (Amendment A1,
     * interpretation I-5): the previously observed level of each CIA's
     * /IRQ line - kept, and written every colour clock by am_chipset_tick,
     * as OBSERVED STATE for the determinism memcmp and the barrier hash.
     * NO DECISION READS IT any more (A1.D4, R-0023-PREV): under I-4 it was
     * the edge detector's memory; under I-5 INTREQ bit 3 (CIA-A -> INT2*,
     * PORTS) and bit 13 (CIA-B -> INT6*, EXTER) follow the LEVEL of the
     * line above - set while it is asserted and the bit is clear, in
     * am_chipset_tick's PORTS/EXTER block and, in the same colour clock,
     * at the tail of an INTREQ write - and a releasing line clears
     * nothing.
     *
     * The CIA -> bit wiring is chipset-level CODE and is stated as such
     * (ADR-0023 D5): ADR-0022 D1's data-not-code rule governs the chip
     * MODEL, while board wiring belongs where both instances and both
     * bits are visible - the chipset, which is this project's stand-in
     * for the A500 board.
     *
     * THE DISCLOSED COST (Manifest Sec 24.3, A1.D1): a handler that
     * clears INTREQ and returns without satisfying the CIA is re-entered
     * after every return while the line is low, and clearing first and
     * reading the ICR afterwards costs one extra, harmless entry. I-5 is
     * an interpretation, reversible in one comparison; its discharge
     * trigger is hardware evidence or Paula documentation (R-0023-I5).
     */
    uint8_t irq_prev_a;
    uint8_t irq_prev_b;

    /*
     * R0426 (ADR-0036 Decision 1) - THE BLITTER, and every field is a
     * SCALAR under the standing constraint the blocks above state: no
     * pointer may ever enter am_chipset_t. The engine reads and writes
     * chip storage through the view am_chipset_tick is HANDED (R0410's
     * threaded argument, consumed unchanged for the sixth time), so
     * nothing here points anywhere and the cross-instance memcmp
     * suites cover the whole block for nothing.
     *
     * EVERY FIELD HAS ITS OWN LINE IN am_chipset_reset, for the reason
     * the five blocks above give: reset may not memset the struct, and
     * one omission is a non-deterministic machine after a RESET
     * instruction. Reset is ZERO for all of them (C-BL8, a recorded
     * convention over a corpus silence - trigger: a source stating a
     * non-zero blitter reset value), and BBUSY = BZERO = 0 at reset
     * agrees with interpretation I-7's own rendering before this
     * release, so DMACONR is continuous across R0426 for a machine that
     * never blits.
     *
     * blt_con0 /
     * blt_con1  - BLTCON0/BLTCON1 as written. THE SIGN BIT OF blt_con1
     *             MUTATES DURING A LINE BLIT (D4): the program loads its
     *             initial value (node0129) and the hardware keeps it,
     *             and the register is write-only, so the mutation has no
     *             register-read observable. ASH and BSH do NOT mutate -
     *             the moving pixel bit and the rotating texture live in
     *             blt_a_hold / blt_b_hold.
     * blt_afwm /
     * blt_alwm  - first/last word masks, AND-ed with A BEFORE the
     *             shifter (Figure 6-13, node011F).
     * blt_pt    - the four pointers, index 0..3 = A,B,C,D. THE MAP'S
     *             ORDER IS C,B,A,D (F-BL1); the crossing is the decode's,
     *             once. Composed from H (bits 18:16) and L (bits 15:1)
     *             exactly as BPLxPT is, and MASKED with
     *             AM_CHIPSET_BPL_PT_MASK after every write and every
     *             advance - 19 address bits, which is node0020's 18-bit
     *             pointer plus node011B's "the most significant 13 bits
     *             are ignored" (32 - 13 = 19), with bit 0 ignored
     *             because "the blitter works only on words" (F-BL5).
     *             blt_pt[0]'s LOW WORD DOUBLES AS THE LINE ACCUMULATOR
     *             (D4): BLTAPTL "is used as an accumulator register"
     *             (node0020).
     * blt_mod   - the four modulos as written, consumed as signed 16-bit
     *             with bit 0 ignored (F-BL5, node012D).
     * blt_adat /
     * blt_bdat /
     * blt_cdat  - the three DATA registers, AS WRITTEN: by a program's
     *             BLTxDAT write or by the channel's own DMA fetch. ONE
     *             register per channel fed by BOTH sources (Figure
     *             6-13's "A new"/"B new", F-BL13), so a fetch overwrites
     *             a program's value (C-BL17). They are the pipeline's
     *             INPUT and are never shifted in place.
     * blt_a_hold /
     * blt_b_hold - the PRESENTED A and B values, the barrel shifters'
     *             outputs, what enters the minterm. Written (a) by a
     *             program's BLTADAT/BLTBDAT write, rotated at the load
     *             by the count THEN in force (node012D: "Shifts are done
     *             on immediate data as soon as it is loaded"), (b) by
     *             the AREA pipeline per word, and (c) blt_a_hold only,
     *             by the BLTSIZE write with LINE = 1: rot16(blt_adat,
     *             START as of that write) - the LINE start bit, which
     *             supersedes the load's rotation (ADR-0036 Amendment A1,
     *             C-BL20). C has no shifter: blt_cdat is presented
     *             directly. In LINE mode blt_a_hold carries the moving
     *             pixel bit and blt_b_hold the rotating texture (D4).
     * blt_a_old /
     * blt_b_old  - the previous word of A and of B, the shifter's second
     *             input (Figure 6-13 "A old"/"B old"). Both 0 at the
     *             BLTSIZE write - "For the first word of the blit, zeros
     *             are shifted in" - and NOT reset per row, because "on
     *             all other rows the blitter will shift in the bits that
     *             it shifted out of the previous row" (node011F).
     * blt_d_hold /
     * blt_d_addr /
     * blt_d_pending - the ONE-WORD destination pipeline (D5). The D-slot
     *             writes the newest destination word whose inputs were
     *             complete before this word's cycle began.
     * blt_fill_carry - the area-fill carry across a row's words (D3),
     *             reloaded from FCI at word 0 of every row.
     * blt_width /
     * blt_height - decoded at the BLTSIZE write: w = bits 5-0 (0 -> 64),
     *             h = bits 15-6 (0 -> 1024) (F-BL4).
     * blt_word /
     * blt_row   - position in the blit. AREA: 0 <= word < width,
     *             0 <= row < height. LINE: blt_row is the pixel index k
     *             and blt_word is unused. blt_row == blt_height is also
     *             the TERMINAL MARKER the flush is recognised by, which
     *             is why the flush needs no scalar of its own.
     * blt_seq /
     * blt_seq_len /
     * blt_seq_pos - the current word's slot sequence (D5), rebuilt once
     *             per word from the USE bits. FIVE entries because the
     *             last word of a blit carries the template's N <= 4
     *             steps and the flush D can follow it.
     * blt_line_dot_done - ONEDOT: a pixel has been written on the
     *             current scan line (D4). Cleared by a vertical step.
     * blt_busy /
     * blt_zero  - BBUSY and BZERO, composed into DMACONR at READ time
     *             (D8). They are NOT storage: AM_CHIPSET_DMACON_MASK is
     *             unchanged and bits 14/13 never reach `dmacon`.
     * blt_claimed - THIS colour clock's request scalar, bpl_claimed's
     *             and cop_claimed's SINGLE-SPELLING pattern (D6):
     *             cleared at the head of blt_tick and set in exactly one
     *             place, where the claim is decided (A3: a word moves).
     *             am_chipset_blitter_claims READS the fact and
     *             recomputes nothing.
     * blt_step_kind - the step performed this colour clock, one of the
     *             AM_CHIPSET_BLT_STEP_* values. An OBSERVABILITY scalar
     *             (Manifest Sec 16.2): Table 6-2's sequences are
     *             asserted from it. Written every tick.
     * blt_cpu_denied /
     * blt_deny_count - the BLS* monitor (D7, as amended by A2 - R0496).
     *             blt_cpu_denied is set by am_chipset_note_cpu_denied,
     *             the release's ONE licensed bus -> chipset write
     *             outside the tick, from BOTH branches of the bus's
     *             denial loop, and is read and cleared at EVERY colour
     *             clock: node012B's "three consecutive memory cycles"
     *             are three colour clocks ("A memory cycle is
     *             approximately 280 ns"), a waited odd slot included.
     *             (Before A2 it was consumed at CPU-eligible clocks only
     *             and counted three of THOSE - twice the source's count;
     *             R0495 traced the demo's audio gaps to exactly that.)
     * blt_released - A2 (D7-A2.2): 1 in exactly the colour clock the
     *             blitter RELEASED to the 68000 - the next OPEN slot,
     *             at either parity, once the count reached 3 with
     *             BLTPRI = 0. Cleared at the head of every blt_tick like
     *             blt_claimed; 0 whenever no blit runs. The bus reads it
     *             through am_chipset_blitter_released: an ODD slot is
     *             CPU-eligible if and only if this is set (D7-A2.3).
     *
     * dma_slot_taken IS NOT A BLITTER SCALAR. It means "a fixed-slot
     * engine used this colour clock's slot", its OWNER is
     * am_chipset_tick (Manifest Sec 15.6: one owner), which clears it at
     * the head of every tick, and exactly one producer may set it per
     * colour clock: dsk_tick, aud_tick's own transfer point, or
     * spr_tick, when each actually transfers. THE INVARIANT THAT MAKES
     * THREE PRODUCERS ONE WRITER is slot-range disjointness on the
     * R0395 grid - disk $07-$0B, audio $0D-$13, sprites $15-$33 - so in
     * any colour clock at most one of them can transfer. A future engine
     * that also writes it must extend this invariant explicitly;
     * tests/check_blitter_structure.sh asserts the writer set so the
     * extension cannot happen silently (Manifest Sec 16.3).
     */
    uint16_t blt_con0;
    uint16_t blt_con1;
    uint16_t blt_afwm;
    uint16_t blt_alwm;
    uint32_t blt_pt[4];
    uint16_t blt_mod[4];
    uint16_t blt_adat;
    uint16_t blt_bdat;
    uint16_t blt_cdat;
    uint16_t blt_a_hold;
    uint16_t blt_b_hold;
    uint16_t blt_a_old;
    uint16_t blt_b_old;
    uint16_t blt_d_hold;
    uint32_t blt_d_addr;
    uint16_t blt_width;
    uint16_t blt_height;
    uint16_t blt_word;
    uint16_t blt_row;
    uint8_t  blt_d_pending;
    uint8_t  blt_fill_carry;
    uint8_t  blt_seq[5];
    uint8_t  blt_seq_len;
    uint8_t  blt_seq_pos;
    uint8_t  blt_line_dot_done;
    uint8_t  blt_busy;
    uint8_t  blt_zero;
    uint8_t  blt_claimed;
    uint8_t  blt_step_kind;
    uint8_t  blt_cpu_denied;
    uint8_t  blt_deny_count;
    uint8_t  blt_released;
    uint8_t  dma_slot_taken;

    /*
     * R0427 (ADR-0037 Decision 1) - DENISE'S PLAYFIELD, the model's
     * FIRST PIXEL-PRODUCING STATE, and every field of it a scalar or a
     * fixed array under the standing constraint the CIA block below
     * states: no pointer may ever enter am_chipset_t. That is what lets
     * the FIFTEEN cross-instance memcmp determinism suites cover the
     * whole block - the two line buffers included - for nothing.
     *
     * EVERY FIELD HAS ITS OWN LINE IN am_chipset_reset, for the reason
     * the six engine blocks above give: reset may not memset the struct,
     * and one omission is a non-deterministic machine after a RESET
     * instruction. ZERO FOR ALL OF THEM is convention C-DN6 over a
     * corpus silence: BPLCON0's LPEN/LACE/ERSY are the only Denise-side
     * bits with a "reset on power up" statement and they are BPLCON0's,
     * already handled; the colour registers, BPLCON1/2, the serializers
     * and the buffers have no reset statement anywhere in the chapter.
     * Owner ADR-0037; trigger, a source stating a non-zero value. A
     * machine that never writes a Denise register therefore displays
     * COLOR00 = $000 everywhere - black, which is what an unprogrammed
     * A500 shows before Kickstart sets its colours.
     *
     * bplcon1 / bplcon2 - stored WHOLE, as bplcon0 is. den_tick
     *             consumes PF1H (bits 3-0), PF2H (7-4) and PF2PRI
     *             (BPLCON2 bit 6); BPLCON2's bits 5-0, PF2P2-0 and
     *             PF1P2-0, are CONSUMED SINCE R0428 by den_sprites as
     *             Table 7-2's five playfield placements (ADR-0038 D2).
     * den_color - COLOR00-COLOR31, stored MASKED to 12 bits
     *             (AM_CHIPSET_COLOR_MASK). The mask's argument is at
     *             the macro.
     * den_sr    - the six parallel-to-serial registers, plane 1 at
     *             index 0, loaded TOGETHER from bpl_dat[0..5] when
     *             BPL1DAT is written (F-DN5: "The parallel-to-serial
     *             conversion is triggered whenever bitplane #1 is
     *             written"), shifted left one bit per LORES pixel, MSB
     *             first ("The MSB is output first, and is, therefore,
     *             always on the left").
     * den_sr_left - bits remaining in the serializers; 16 at a load,
     *             0 = DRY, and a dry serializer emits 0 (C-DN5).
     * den_out   - the six planes' HELD serializer outputs, bit (i-1) =
     *             plane i. It is a LATCH and not a temporary: a lores
     *             pixel is TWO hires periods and the second period
     *             re-reads this latch, which is what makes the
     *             sixteenth lores pixel of a word two periods long like
     *             every other (ADR-0037 D3 step 1).
     * den_line_vpos - the vpos latched when the line being BUILT
     *             started. The finished line is published under it, so
     *             the last line of a frame is published as its own
     *             number and not as the new frame's 0.
     * clxcon / clxdat - R0429 (ADR-0039 D1), COLLISION. clxcon is CLXCON
     *             as written (F-CX2's three fields, whole - every bit is
     *             assigned by node0025's map, so nothing is masked);
     *             clxdat accumulates F-CX3's fifteen bits, one OR per
     *             hires period, and a CPU READ CLEARS IT. Bit 15 is
     *             never set.
     *
     *             THEY ARE DECLARED HERE, AFTER den_hist, AND THE
     *             POSITION IS A CONSTRAINT: test_timing_master_clock.c
     *             compares this struct's PREFIX up to
     *             offsetof(am_chipset_t, den_hist) to assert that a NOP
     *             step leaves every pre-R0427 field untouched, and a
     *             field declared before den_hist would break that
     *             frozen assertion for a reason no reader would connect
     *             to collisions (ADR-0039 D1, Gate 2 attempt 1's B2).
     *
     *             AN UNPROGRAMMED MACHINE READS clxdat = $0001 FROM
     *             RESET ONWARD, and that is a standing fact rather than
     *             an oddity: reset leaves DIWSTRT = DIWSTOP = 0, which
     *             is an OPEN window, and CLXCON = 0 disables every
     *             plane, so PF1-PF2 is "continuous" (node0025) during
     *             reset's own twenty colour clocks. Like R0427's "the
     *             tick is no longer a no-op", any whole-chipset memcmp
     *             across time must respect it.
     * den_hist  - per plane, the serializer's output history, ONE BIT
     *             PER HIRES PERIOD, bit 0 = this period. The delay tap
     *             reads bit 6 + 2*d: the 6 is F-DN7's fixed 1.5-colour-
     *             clock latency (C-DN10) and the 2*d is BPLCON1's scroll
     *             in lores-pixel units (C-DN9) - ONE mechanism for both,
     *             at most bit 36, which is why 64 bits is the width.
     * den_hold  - the last colour EMITTED, whatever it was: HAM's "the
     *             pixel immediately to the left" (F-DN11). Border and
     *             line boundaries included, never cleared (C-DN2).
     * den_line / den_code / den_spr - THE DISPLAY REPRESENTATION
     *             (Manifest Sec 21.3), two line buffers each: 12-bit
     *             colour, six-bit PLANAR CODE and, since R0428, one
     *             SPRITE-PRESENCE byte, one entry per hires period.
     *             den_line carries the MERGED colour (ADR-0038 D5) and
     *             den_code stays the playfield's own planar code - the
     *             form collision needs (F-DN15: collision "depends only
     *             on the actual bits present in the odd-numbered or
     *             even-numbered bitplanes", whatever the display mode)
     *             and the form R0428's merge reads for transparency.
     *             den_spr's bit n is set where sprite n's OWN two-bit
     *             code is non-zero - attached or not, inside the window
     *             or in the border alike, because presence is the raw
     *             fact and R0429's C-CX1 decided what the window means
     *             for a collision (ADR-0038 D5, convention C-DS4).
     *             NEITHER BUFFER IS READ BY den_collide: R0429 consumes
     *             the period's OWN local values inside den_tick, before
     *             they are stored here, so these three keep the Sec
     *             21.3 publication role ADR-0037 D5 and ADR-0038 D5 gave
     *             them and have no in-machine reader (ADR-0039 D1's C6).
     *             The three together cost four bytes a period.
     *             On a 227-CCK line entries 908-911 keep the PREVIOUS
     *             line's values - stale but unread, because
     *             den_done_units bounds every consumer.
     * den_cur   - which of the two buffers is being built (0/1); the
     *             other is the completed line the accessor publishes.
     * den_pf_quiet / den_spr_quiet - R0433 (ADR-0042 D1), THE TWO
     *             QUIESCENCE FLAGS, and they are DERIVED state: no
     *             register read can see either, and nothing about the
     *             emitted line, CLXDAT or the HAM hold depends on
     *             them. Each is 1 exactly when the per-period pipeline
     *             of its half would produce CONSTANTS, so the steps
     *             that compute those constants may be skipped:
     *
     *               den_pf_quiet  = 1 iff den_sr_left == 0 AND
     *                               den_out == 0 AND den_hist[0..5]
     *                               are all 0;
     *               den_spr_quiet = 1 iff spr_armed[0..7],
     *                               spr_sr_left[0..7] and
     *                               spr_out[0..7] are all 0.
     *
     *             Two implications complete each predicate and are
     *             stated rather than relied on silently:
     *             den_sr_left == 0 implies den_sr[i] == 0 (a load sets
     *             the counter to 16 and sixteen left shifts of a u16
     *             leave 0), and den_hist[i] == 0 for all six implies
     *             den_out == 0 at every inter-tick instant (the
     *             history's bit 0 IS the last den_out bit) - so the
     *             den_out term is REDUNDANT DEFENCE, kept under
     *             Manifest Sec 7.2 for the reader who does not carry
     *             the implication. The same argument covers
     *             spr_sr_left[n] == 0 implying spr_sr_a[n] ==
     *             spr_sr_b[n] == 0.
     *
     *             THE TWO DIFFER IN KIND, and the difference is the
     *             design's rather than an accident. den_pf_quiet is a
     *             PURE FUNCTION of current state: den_tick re-derives
     *             it at the END of every tick, so it equals its
     *             predicate at every inter-tick instant - the derived
     *             per-CCK scalars of R0410-R0426 (bpl_claimed,
     *             cop_claimed, blt_claimed, dma_slot_taken) are its
     *             precedent. den_spr_quiet is a function of the
     *             machine's TRAJECTORY: it is re-derived only at the
     *             END of the hpos == 0 tick, so between quiescence
     *             reached mid-line and the next line boundary the
     *             predicate is true and the flag is 0 - LATE BY AT
     *             MOST ONE LINE, NEVER UNSAFE. It is machine state
     *             (two machines fed identical inputs from reset carry
     *             identical flags at every instant, so every
     *             cross-instance memcmp holds) and it MUST NOT BE
     *             RE-DERIVED ANYWHERE ELSE; the price of the placement
     *             is one line of ungated sprite work after the last
     *             converter finishes, and the return is that a live
     *             mouse pointer - which never lets the sprite half
     *             gate at all - costs twenty-four compares a line
     *             instead of twenty-four a clock.
     *
     *             THEY ARE DECLARED AFTER den_hist, AND THE POSITION
     *             IS A CONSTRAINT, the same one ADR-0039 D1 recorded
     *             for clxcon/clxdat: test_timing_master_clock.c and
     *             test_denise_collisions.c compare this struct's
     *             PREFIX up to offsetof(am_chipset_t, den_hist), and a
     *             field declared before den_hist would break those
     *             frozen assertions for a reason no reader would
     *             connect to quiescence. They sit at the very END of
     *             the struct, with the other u8 scalars, because
     *             MEASURED that is where they cost nothing: den_cur is
     *             the last live byte at offset 8,048 of an 8,056-byte
     *             struct, so seven bytes of tail padding follow it and
     *             sizeof(am_machine_t) does not move (ADR-0042 D5's
     *             own measurement obligation - the figure is measured
     *             at Gate 3, never predicted). (R0443/ADR-0051 inserts
     *             clx_cpf_lut/clx_sp_lut after den_hist, shifting den_cur
     *             and these two local offsets by +320; den_cur still sits
     *             in tail padding, so the claim - adding it cost no size -
     *             is unchanged; sizeof(am_machine_t) grew by the tables,
     *             not by den_cur.)
     * den_units - hires periods emitted into the buffer being built so
     *             far, i.e. the index of the next entry. The line's
     *             length is COUNTED, never queried from the timing.
     *             THE ONE FIELD HERE THAT IS NOT ZERO AFTER
     *             am_machine_reset: reset performs twenty colour clocks
     *             and enter_one_cck ticks the timing BEFORE the chipset,
     *             so those are hpos 1-20 and den_units is 80 when reset
     *             returns (ADR-0037 D1/D3; Gate 2 attempt 3 B1).
     * den_done_vpos / den_done_units - the completed buffer's line
     *             number and its length in emitted periods: 904 for the
     *             first published line (hpos 0 of line 0 is the one
     *             colour clock no engine ever observes), then 908 on
     *             PAL, and 912/908 alternating on NTSC as the master
     *             clock's LINE FLOP alternates (R0431/ADR-0040: this
     *             said "with the long line at ODD vpos", a second
     *             spelling of hypothesis H-1's phase that is true only
     *             under LACE = 0. The flop resets to 0, so line 0 is
     *             still the short one; under LACE = 1 the phase runs
     *             free across the field boundary). den_done_vpos
     *             reaches 312 in a long PAL field, which is why it is
     *             a uint16_t and always was.
     */
    uint16_t clxdat;         /* LIVE: the merge's and the read-clear's register (ADR-0066 D4) */
    /* R0518 (ADR-0066 D1): the bus-owned open record this chipset appends to,
     * the clock the bus is at, and the tick phase (ENGINE inside am_chipset_tick) */
    struct am_den_record *den_rec;
    uint8_t  den_hpos;
    uint8_t  den_tick_phase;
    uint8_t  den_record_overflow;   /* set when an append failed (R-DN1): the step reports it */
    /*
     * R0443 (ADR-0051): the collision LUT's per-machine tables, a PURE
     * FUNCTION of clxcon (rebuilt eagerly on every clxcon change, incl. reset),
     * so they are byte-identical across two same-script machines (obligation
     * 9(iii)) and carry no execution history. Declared AFTER den_hist so the
     * prefix determinism memcmp up to offsetof(am_chipset_t, den_hist) is
     * unaffected, exactly as clxcon/clxdat above were (ADR-0039 D1). den_collide
     * indexes them per period: hits = g_clx_hits_lut[(clx_cpf_lut[code]<<4) |
     * clx_sp_lut[present]]. The constant combination table g_clx_hits_lut is
     * file-static in am_chipset.c (clxcon-independent), not here.
     */
    /*
     * R0446 (ADR-0054 D1) - THE DEFERRED DENISE'S PENDING RUN, and the
     * OBSERVATION CONTRACT it establishes.
     *
     * den_tick's per-clock work no longer runs at its own colour clock
     * except at hpos 0: every other clock is APPENDED here - one
     * CONTIGUOUS span [den_defer_hpos0, den_defer_hpos0 + den_defer_n)
     * inside the one line den_defer_vpos - and the whole run is replayed,
     * in order, one den_tick per clock, at the FIRST OBSERVATION after
     * it: an input write through am_chipset_custom_write (which is where
     * the CPU, a Copper MOVE and sprite DMA all arrive), a landing
     * overflow, a CLXDAT read, the line boundary, or
     * am_chipset_denise_sync. See den_flush in am_chipset.c.
     *
     * THE CONTRACT, WITH ITS SCOPE STATED. For every Denise input written
     * through am_chipset_custom_write, by the plane-1 landing in
     * bpl_tick, or by reset - which in src/ is every writer there is - no
     * input changes between a deferred clock and its replay, because
     * every such write flushes first. A PROGRAM therefore cannot
     * distinguish this machine from the per-clock one: every value it can
     * read is produced after the clocks that determine it have all been
     * replayed. CODE OUTSIDE THE MODEL THAT ASSIGNS A DENISE INPUT FIELD
     * DIRECTLY IS OUTSIDE THE CONTRACT AND MUST CALL
     * am_chipset_denise_sync FIRST; tests/check_denise_structure.sh
     * check 18 is what keeps that population empty.
     *
     * These are MACHINE STATE in ADR-0042 D1's sense - two machines fed
     * identical inputs carry identical pending runs at every instant, so
     * every cross-instance memcmp holds - and they are DECLARED AFTER
     * den_hist for the reason clxcon/clxdat and the two quiescence flags
     * are: test_timing_master_clock.c and test_denise_collisions.c
     * compare this struct's PREFIX up to offsetof(am_chipset_t,
     * den_hist), and a field declared before it would break those frozen
     * assertions for a reason no reader would connect to the deferral.
     *
     * TWO COUPLINGS THE CONTRACT RESTS ON, NAMED (Manifest Sec 16.3):
     *
     *  (a) The log's index semantics below - "the pending clock it
     *      precedes" - and the same-clock ordering argument depend on the
     *      ENGINE ORDER bpl_tick < cop_tick < spr_tick < den's slot in
     *      am_chipset_tick, which check_blitter_structure.sh's
     *      seven-engine order and checks 1/2 of the Denise script pin.
     *  (b) hpos0 + k reconstructs each pending clock's hpos only because
     *      am_chipset_tick runs EXACTLY ONCE PER COLOUR CLOCK in hpos
     *      order (ADR-0015's contract) and a run NEVER CROSSES hpos 0 -
     *      the append is strictly the `else` of the boundary branch,
     *      which check 17 pins.
     */
    /*
     * R0446 (ADR-0054 D1) - THE LANDING LOG, D2's precondition. The
     * plane-1 landing in bpl_tick does not flush: it is LOGGED -
     * den_defer_load_idx[i] is the PENDING CLOCK IT PRECEDES (the landing
     * runs before that clock's den_tick would, and the clock's append
     * happens after bpl_tick in the same tick), den_defer_load_dat[i] the
     * six words bpl_dat held at the landing. The flush replays each
     * logged landing immediately before the clock it precedes; landings
     * logged after the last pending clock apply at the end of the flush.
     * Each landing stays its own conversion (C-DN7): the log never merges
     * two.
     *
     * CAPACITY 64, AND THE CONSTANT IS NOT LOAD-BEARING. The model's own
     * fetch window is clamped to DDF $18..$D8 (AM_CHIPSET_DDF_MIN/MAX)
     * and plane 1 lands once per hires unit of 4 colour clocks, so a line
     * carries at most (220 - 24)/4 = 49 landings (lores 25). 64 is the
     * [R0565 (ADR-0026 A3): 50 hires landings for $18/$D8, the last
     * unit at $DC and the window ending at $E0; still under 64]
     * next power of two; on overflow the run flushes and the landing
     * loads directly, which is still exact.
     */
    uint8_t  ser_quiet;      /* R0434 (ADR-0043 D1) - documented with the
                              * UART's own fields above, declared here
                              * because den_hist's prefix rule says so */
    /*
     * R0520 (ADR-0068 D1): the post-filter collision mask OR-accumulated
     * across the boundaries that merge before a barrier hashes it - beside
     * clxdat in meaning, so that am_chipset_reset (which the RESET
     * instruction reaches from inside the CPU's step) zeroes it with clxdat;
     * declared after the disk block, so the board's disk-block offset
     * assertions do not move. Writers: the merge (am_machine.c), the first
     * barrier of an am_machine_line_barriers call (hashes, then clears),
     * am_line_attach (discards) and am_chipset_reset -
     * check_denise_process_structure.sh (13), (14).
     */
    uint16_t clx_merged;

    /* R0563: declared after clx_merged and before R0559's representation fields, which must stay the
     * struct's last bytes (G2 N-1); am_chipset_state_equal's third range covers these by placement. */
    /*
     * R0563 (ADR-0023 Amendment A2, convention CC-41; A2.3, D-A2.1 .. D-A2.7)
     * - THE REGISTER-WRITE WINDOW, in AMENDMENT A3's representation (R0563,
     * RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)";
     * D-A3.1 .. D-A3.6): the convention is A2's, unchanged; a closed window
     * costs nothing per step and nothing per colour clock. `ipl` above stays
     * the EAGER derived level; these fields let the poll ask what Paula
     * presents to a SAMPLE taken at a given colour clock (am_chipset_ipl_at).
     * The window fields are written only by the three register-write note
     * sites (the INTREQ/INTENA SET/CLR tail and the direct-mode AUDxDAT
     * entry, through ipl_note_write), by am_chipset_ipl_polled (the retire)
     * and by am_chipset_reset (all zero). The tick writes none of them.
     *
     *   ipl_clock_src   WIRING, not state (D-A3.3): the machine's Master
     *                   Machine Time, attached once by am_chipset_attach_clock
     *                   at am_machine_init (the one wiring site), NULL for a
     *                   standalone chipset; it survives am_chipset_reset, as
     *                   bus->timing survives am_bus_reset. Its ONLY reader is
     *                   ipl_note_write, for ->cck: the register write's CCK
     *                   t_w (the Copper's tick, or the CPU's grant, both after
     *                   enter_one_cck has ticked the clock). Nothing else in
     *                   the chipset reads timing through it (ADR-0033's
     *                   START/VPOSR reasoning stands; check_ipl_text.sh (3b)).
     *                   Excluded from the barrier hash and skipped by
     *                   am_chipset_state_equal (a host pointer, D-A3.6).
     *                   PRECONDITION (A3.4, G2 C-3): the `timing` a caller
     *                   passes to am_chipset_tick is this clock. In src/ it
     *                   is (am_bus.c's one call, with bus->timing, wired to
     *                   &machine->timing). A harness that ticks a machine's
     *                   chipset with a PRIVATE clock makes a note stamp the
     *                   attached clock (or 0 standalone), not the private one;
     *                   it is sound only if no poll reads the window
     *                   (R0559's test_audio_lazy_diff.c and
     *                   test_audio_lazy_equal.c, tests/machine/test_audio_dma.c's
     *                   standalone bench, listed with their reasons in R0563's
     *                   Gate 3 record on A3).
     *   ipl_hold_until  THE SENTINEL (D-A3.1): non-zero exactly when a window
     *                   is open; then the CCK from which the window's writes
     *                   are visible to a sample, the last noted write's t_w +
     *                   L. A poll that finds it zero reads `ipl` and stores
     *                   nothing (D-A3.4).
     *   ipl_wr_req_mask, ipl_wr_ena_mask  the INTREQ and INTENA (INTEN
     *                   included) bits the window's writes changed;
     *   ipl_wr_req_old, ipl_wr_ena_old    the value those bits had before the
     *                   window's first change of each; all four zero when no
     *                   window is open (canonical, for state equality): non-zero
     *                   masks exactly when ipl_hold_until is (ME).
     * A2's ipl_clock (a per-CCK copy of timing->cck) and ipl_poll_cck (the
     * last poll's CCK) are gone from this machine (D-A3.2, D-A3.3); the
     * Frozen Reference keeps them (D-A3.7).
     */
    const struct am_timing *ipl_clock_src;
    uint64_t ipl_hold_until;
    uint16_t ipl_wr_req_mask;
    uint16_t ipl_wr_req_old;
    uint16_t ipl_wr_ena_mask;
    uint16_t ipl_wr_ena_old;

    /*
     * R0519 (ADR-0067 D1; ADR-0045 A1.D4 as amended): the audio output
     * filter's state, aud_flt_bq/aud_flt_op, was declared last here (R0498's
     * "the position is the decision"). It left the chipset with the output
     * stage and lives in am_paula_t (include/aminds/am_paula.h); the Frozen
     * Reference keeps it here. Every field above keeps its offset.
     */
    /*
     * R0559 (ADR-0041 Amendment A1 D2): the deferred countdown's debt and
     * horizon, DOCUMENTED with the audio engine's fields above (beside
     * aud_percnt_stored) and declared here, last, for the prefix rule.
     * They must stay the struct's last bytes: am_chipset_state_equal's
     * ranges (A1 D5 O5) end at aud_lazy_debt - a _Static_assert in
     * am_chipset.c holds it.
     *   [R0561, 2026-11-15 - ADR-0022 Amendment A1 D2, RATIFIED with his
     *   "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a" (Q4 a amends ADR-0041 A1
     *   D2 and D5 O5): the sentence above is NO LONGER TRUE as written. The
     *   two audio fields are no longer the struct's last bytes:
     *   cia_lazy_debt and cia_lazy_left follow them, directly below. What
     *   stays true is the premise it guarded - nothing compared lies after
     *   aud_lazy_debt: am_chipset_state_equal's last range still ends there,
     *   and the four representation fields after it are skipped. The
     *   _Static_assert in am_chipset.c is restated to pin the four fields'
     *   adjacency and that cia_lazy_left ends the struct. Annotated, not
     *   deleted.]
     */
    uint32_t aud_lazy_debt;
    uint32_t aud_lazy_left;
    /*
     * R0561 (ADR-0022 Amendment A1 D2, RATIFIED 2026-11-15: "R0561:
     * ratifico; Q1 a; Q2 a; Q3 b; Q4 a") - THE CIAs' DEFERRED E TICKS. The
     * pair's E tick (am_chipset_tick, one on every colour clock with
     * cck % 5 == 0, the test ADR-0022 D4 made stateless) is applied only
     * when it can be observed; between observations it is owed:
     *
     *   cia_lazy_debt - E ticks (on this chipset's E clocks) whose
     *                   application has been skipped, owed to BOTH CIAs.
     *                   A REPRESENTATION counter internal to the CIAs'
     *                   evaluation, never time owed between processes: not
     *                   the per-line CPU debt Manifest v2.2 Sec 17.3
     *                   withdrew, not the bus's cycle_cck_debt, not
     *                   aud_lazy_debt above;
     *   cia_lazy_left - how many more E ticks may be skipped before the
     *                   next evaluated one (0 = evaluate every E tick).
     *
     * cia_a and cia_b, AS STORED, are exact only when cia_lazy_debt is 0;
     * the exact CIA is am_chipset_cia_exact's copy (the stored one advanced
     * by the debt). Both fields are at most AM_CIA_LAZY_CAP; both are 0
     * after am_chipset_init and am_chipset_reset. No clock value is stored.
     * Declared LAST, after R0559's two, for the prefix rule (frozen suites
     * compare the prefix up to offsetof(am_chipset_t, clxdat)); a
     * _Static_assert in am_chipset.c pins the four fields' adjacency and
     * that cia_lazy_left ends the struct, because am_chipset_state_equal
     * compares nothing after aud_lazy_debt. Named only where
     * tests/check_cia_lazy_structure.sh (a) allows.
     */
    uint32_t cia_lazy_debt;
    uint32_t cia_lazy_left;
} am_chipset_t;

/*
 * R0561 (ADR-0022 Amendment A1 D2) - the bound on cia_lazy_left and hence on
 * cia_lazy_debt, WITH ITS REASON: it bounds a payment's loop and the exact
 * view's cost (a payment of at most 255 E ticks is one pure run per timer
 * plus one reference tick per underflow: at most 510 calls of am_cia_e_tick
 * for the pair, with a latch of 0 underflowing on every tick), at the price
 * of one evaluated E tick per 256 (one per 5.6 lines).
 */
#define AM_CIA_LAZY_CAP 255u

/*
 * THE DISPLAY REPRESENTATION AS A CONSUMER SEES IT (ADR-0037 D5).
 *
 * The machine's video state is THE LAST COMPLETED SCAN LINE: its 12-bit
 * colours, its six-bit planar codes, its per-period SPRITE PRESENCE
 * (R0428, ADR-0038 D5), its length and the line number it belongs to.
 * Not a frame - Exec Architecture v1.4 Sec 18 publishes per
 * line, a frame buffer inside am_machine_t would be ~850 KB of state
 * whose only reader wants lines, and it would fix a frame-rate coupling
 * Sec 18 leaves to the governor.
 *
 * THE POINTERS ARE BORROWED (convention C-DN8, the lifetime contract):
 * they are valid ONLY UNTIL THE MACHINE'S NEXT LINE BOUNDARY - one line
 * time, 64 microseconds of machine time. A consumer that holds them
 * across a boundary reads a buffer being rewritten. The Display
 * Representation is the machine's STATE, not an inter-core work item:
 * the queue that carries a line to a presentation worker, its depth and
 * its copy discipline belong to the Platform Output ADR, which must copy
 * inside the window this contract gives it.
 *
 * R0528 (ADR-0072): that queue exists for a machine given a presentation log
 * (include/aminds/am_present.h): the bus copies the row's colour words into
 * the log and the sinks are called from it at the step boundary; the line a
 * sink then receives has `code` and `sprites` NULL, `colour` borrowed from the
 * log's slot for the one call, and `flags` as below. The in-clock window above
 * is the contract of a machine without a log.
 */
typedef struct am_display_line {
    const uint16_t *colour;  /* `units` entries, 12-bit RGB, one per period */
    const uint8_t  *code;    /* `units` entries, the six-bit planar code    */
    const uint8_t  *sprites; /* `units` entries, bit n = sprite n PRESENT   */
    uint16_t        units;   /* periods actually emitted: 904 / 908 / 912   */
    uint16_t        vpos;    /* the finished line's OWN number              */
    uint32_t        frame;   /* R0518 (ADR-0066 D3): the record's frame      */
    uint64_t        serial;  /* R0518 (ADR-0066 D3): the record's line serial */
    uint8_t         flags;   /* R0528 (ADR-0072 D7): bit 0 = a RESET instruction executed in this line (R-0069-STAMP);
                              * set by Denise's replay; the Reference exporter's stamp, ignored by the board */
} am_display_line_t;

/*
 * WHOSE `sprites` IS IT (ADR-0038 D5, condition C9)? The HOST HARNESS's.
 * R0429's collision logic runs INSIDE the machine and reads the
 * period's presence inside den_tick - the local value, before it is
 * stored (ADR-0039 D1's C6) - so this buffer has no in-machine reader
 * at all; publishing the presence across the Sec 21.3 boundary exists
 * so that R0428's Gate 4 and R0429's can OBSERVE the fact without owning
 * it (Sec 15.7) - the same reason ADR-0037 D5 gave for `code`. The
 * borrowed-pointer lifetime contract above covers all three.
 */

/*
 * THE FIXED DMA SLOT GRID (R0395). AHRM Figure 6-9, "DMA Time Slot
 * Allocation / Horizontal Line", as transcribed at R0325 from the
 * decoded figure itself (research finding F-5, source S1-fig) rather
 * than from recollection.
 *
 * This is DATA, not arbitration. It answers "which channel owns this
 * CCK of a horizontal line, by fixed allocation" and nothing else. Who
 * actually gets the bus - and what happens when a device does not
 * request its slot, leaving it open for others - is Agnus's job and
 * belongs to the Custom Chipset milestone. Encoding the grid first
 * means that release starts from a table checked against the figure
 * instead of building one while also building the arbiter.
 *
 * BITPLANE DMA IS NOT HERE. Its slots are CONDITIONAL - on the display
 * window, on DDFSTRT/DDFSTOP, and on resolution (Figure 6-9 gives
 * lores planes in slot order 4, 6, 2 then 3, 5, 1, and hires every
 * slot). A conditional claim is not a fixed allocation, so it is
 * Agnus's, not this table's.
 */
typedef enum am_slot_class {
    AM_SLOT_CLASS_FREE = 0,   /* Figure 6-9's open boxes: "Slots available
                                 for Blitter, Copper and 68000" */
    AM_SLOT_CLASS_REFRESH,    /* $01-$05; the fourth at CCK -1, unplaced (CC-24, ADR-0030) */
    AM_SLOT_CLASS_DISK,       /* $07-$0B, legible in Figure 6-9 (H-M8 retired, ADR-0030) */
    AM_SLOT_CLASS_AUDIO,      /* $0D-$13, four slots, channels 0-3 in order - the
                                 * numbers PRINTED under the figure's cells (ADR-0030;
                                 * this line was an unsourced editorial before R0414) */
    AM_SLOT_CLASS_SPRITE      /* $15-$33, sixteen slots, sprite n at $15+4n/$17+4n -
                                 * the pairs printed under the cells; $35/$37 FREE */
} am_slot_class_t;

/*
 * The fixed-allocation class of one CCK position within a horizontal
 * line. Returns AM_ERROR_INVALID_ARGUMENT for a NULL out pointer.
 *
 * Positions at or beyond $38 are FREE as far as the FIXED grid is
 * concerned; that is where conditional bitplane DMA lives, and this
 * function deliberately does not pretend to know about it.
 */
am_status_t am_chipset_slot_class(uint16_t cck, am_slot_class_t *out_class);

/*
 * THE PARITY RULE, in one place (R0396).
 *
 * AHRM Chapter 6 / finding F-6: "The 68000 uses only the even-numbered
 * memory access cycles." R0395 introduced the accessor below so the bus
 * and the chipset would share one definition, and the bus kept its own
 * local copy anyway - so this macro is the definition both now use.
 *
 * R0496 (ADR-0036 A2, C-BL22): the ARBITER's rule for the 68000 is this
 * macro OR am_chipset_blitter_released() - one released odd slot per
 * nasty-off yield. This macro stays the grid's parity and nothing
 * else; the exception lives at am_bus.c's cpu_slot_is_eligible and
 * only there.
 *
 * A macro rather than a function because the bus evaluates it inside
 * its denial loop, the hottest path in the machine; a cross-module call
 * per iteration is a real cost on the bare-metal target. The accessor
 * below remains the interface for callers that want a checked, status
 * returning form.
 */
#define AM_SLOT_CPU_ELIGIBLE(cck) ((((uint16_t)(cck)) & 1u) == 0u)

/*
 * Is this CCK position one the 68000 may be granted?
 *
 * AHRM Chapter 6 (finding F-6): "The 68000 uses only the even-numbered
 * memory access cycles." This is the predicate ADR-0013's H-3
 * convention already assumes; it is exposed here so the chipset and the
 * bus agree on one definition instead of each spelling `(cck & 1) == 0`.
 */
am_status_t am_chipset_slot_is_cpu_eligible(uint16_t cck, int *out_eligible);

/*
 * DOES AGNUS CLAIM THE COLOUR CLOCK THE MACHINE IS STANDING ON?
 * (R0410, ADR-0026 Decision 3 - the arbiter's first real competitor.)
 *
 * IT READS A FACT AND RECOMPUTES NOTHING, and that is the whole design.
 * am_chipset_tick, having decided this CCK for itself, records its
 * decision in `bpl_claimed`; this predicate reports that scalar. The
 * alternative - re-deriving the window and the cell here - would have
 * put a SECOND spelling of the fetch rule in the codebase, which is
 * exactly the defect R0396 found in the parity rule (am_bus.c kept a
 * local copy of a predicate am_chipset.h had been created to own) and
 * is applied here in advance rather than discovered later.
 *
 * THE ORDERING IS ALREADY CONTRACTED, not newly assumed: am_bus.h's own
 * "tested FIRST against the CCK the machine is already at ...
 * established ... by the tick that arrived there". The tick for CCK N
 * runs when N is entered, before any eligibility test at N - so the
 * arbiter consults a recorded fact, never a prediction, and a register
 * write landing at the same colour clock cannot desynchronize the two.
 *
 * A static inline rather than a cross-module call for the reason
 * AM_SLOT_CPU_ELIGIBLE is a macro: the bus evaluates this inside its
 * denial loop, the hottest path in the machine. `chipset` must be
 * non-NULL - the bus's own wire, established at am_bus_init.
 *
 * WHAT IT IS NOT: a statement about parity. The bus consults it for
 * every slot the parity test admitted - the EVEN ones, and since R0496
 * (ADR-0036 A2, C-BL22) the one ODD slot the blitter released; a
 * released slot passed D6's open test, so the claim is 0 there by
 * construction and the test is the priority order stated once.
 */
static inline int am_chipset_bitplane_claims(const am_chipset_t *chipset)
{
    return chipset->bpl_claimed != 0u;
}

/*
 * DOES THE COPPER CLAIM THE COLOUR CLOCK THE MACHINE IS STANDING ON?
 * (R0411, ADR-0027 Decision 3 - the arbiter's SECOND real competitor.)
 *
 * The predicate above, once more and for the same reasons: it reads
 * `cop_claimed`, a fact the tick for this colour clock has already
 * recorded, and recomputes nothing. A second spelling of the Copper's
 * slot rule inside the bus would be the R0396 defect all over again.
 *
 * WHY THE COPPER OUTRANKS THE 68000 rather than merely competing with
 * it: F-CP8, "the Copper steals memory cycles from either the blitter
 * or the 680x0" - now MODELLED. And it is the 68000's OWN slot class it
 * takes them from, because the Copper shares the even class (F-CP11 -
 * Figure 6-9's open boxes, whose label this header already transcribes
 * below: "Slots available for Blitter, Copper and 68000"), which is
 * exactly why this predicate has to exist at all.
 *
 * `chipset` must be non-NULL - the bus's own wire, established at
 * am_bus_init.
 */
static inline int am_chipset_copper_claims(const am_chipset_t *chipset)
{
    return chipset->cop_claimed != 0u;
}

/*
 * DOES THE BLITTER CLAIM THE COLOUR CLOCK THE MACHINE IS STANDING ON?
 * (R0426, ADR-0036 Decision 6 - the arbiter's THIRD real competitor.)
 *
 * The two predicates above, once more and for the same reasons: it
 * reads `blt_claimed`, a fact blt_tick has already recorded for THIS
 * colour clock, and recomputes nothing. A second spelling of the
 * open-slot rule inside the bus would be the R0396 defect a third time,
 * and it would be worse here than there: the blitter's rule reads five
 * other engines' state, so a copy could not even be written without
 * duplicating them too.
 *
 * WHY IT SITS AFTER THE COPPER'S TEST AND BEFORE THE GRANT: node012B's
 * own order, "The lowest priorities are assigned to the blitter and the
 * 68000, in that order". Display, then Copper, then blitter, then the
 * 68000 - expressed by the order of the three tests in
 * cpu_slot_is_eligible plus the tick's own engine order, and nowhere
 * else.
 *
 * A CPU DENIED BY THE BLITTER COUNTS IN `steal_wait` EXACTLY AS ONE
 * DENIED BY BITPLANES OR THE COPPER DOES: ADR-0027 widened that field's
 * definition to "a CPU-eligible slot taken by any Agnus DMA claimant",
 * which was written for this; the record format does not change and
 * per-thief attribution stays deferred (ADR-0036 D9).
 *
 * `chipset` must be non-NULL - the bus's own wire, established at
 * am_bus_init.
 */
/* R0506: a fixed channel's transfer in this colour clock (refresh is a
 * class, tested by the bus through am_chipset_slot_class). The bus reads
 * the fact the tick recorded, as it reads the three claims below. */
static inline int am_chipset_fixed_slot_taken(const am_chipset_t *chipset)
{
    return chipset->dma_slot_taken != 0u;
}

static inline int am_chipset_blitter_claims(const am_chipset_t *chipset)
{
    return chipset->blt_claimed != 0u;
}

/*
 * DID THE BLITTER RELEASE THIS COLOUR CLOCK TO THE 68000? (R0496,
 * ADR-0036 A2, D7-A2.2/A2.3.) One inline scalar read, the pattern of
 * am_chipset_blitter_claims: the tick decided and recorded it, the bus
 * consults the fact. It is the ONE case in which an odd slot is
 * CPU-eligible.
 */
static inline int am_chipset_blitter_released(const am_chipset_t *chipset)
{
    return chipset->blt_released != 0u;
}

/*
 * IS AN INTERLACED DISPLAY REQUESTED? (R0431, ADR-0040 D3 - the master
 * clock's first input from a participant.)
 *
 * BPLCON0 bit 2 and nothing else: "To set interlaced or non-interlaced
 * mode, you write to bit 2, LACE, in register BPLCON0" (node0069).
 * THE THREE PREDICATES ABOVE ARE ITS SHAPE, and deliberately so: a
 * static inline in this header reading ONE recorded scalar, consumed by
 * the bus once per colour clock, recomputing nothing. What differs is
 * where the consequence lands - the three above report a decision this
 * chipset's own tick has already made for this colour clock, while this
 * one reports a REGISTER BIT a program wrote, which the CLOCK decides
 * what to do with (it consults it at the field wrap, and only there -
 * convention C-IL1). Nothing in this file reads it.
 *
 * `chipset` must be non-NULL - the bus's own wire, established at
 * am_bus_init, which rejects a NULL chipset. No NULL branch on the
 * per-CCK path.
 *
 * THAT AGNUS HOLDS A COPY OF A DENISE-SIDE BIT IS THE HARDWARE'S OWN
 * STRUCTURE, not a modelling duplication: node0022's register summary
 * writes BPLCON0 to BOTH chips ("BPLCON0 100 W A D( E )"), and the beam
 * counter LOF belongs to is Agnus's - which in this model is the master
 * clock.
 */
static inline int am_chipset_interlace_enabled(const am_chipset_t *chipset)
{
    return (chipset->bplcon0 & AM_CHIPSET_BPLCON0_LACE) != 0u;
}

/*
 * THE 68000 WAS REFUSED A SLOT IT ASKED FOR (R0426, ADR-0036 Decision
 * 7) - and this is THE ONE ARROW IN THIS MODEL THAT RUNS BUS ->
 * CHIPSET OUTSIDE am_chipset_tick.
 *
 * IT IS AN INVERSION OF ADR-0015's PULL MODEL AND IS DECLARED AS ONE.
 * Everywhere else the flow is chipset -> bus: the tick records facts and
 * the bus reads them through the const inline predicates above. Here the
 * fact travels the other way, because it exists nowhere else. node012B's
 * nasty-off rule monitors "the 68000 ... unsatisfied for three
 * consecutive memory cycles"; a *refused pending CPU access* is the
 * arbiter's own observation (Manifest Sec 14.2 - arbitration is the
 * bus's responsibility) and cannot be reconstructed from anything the
 * chipset records.
 *
 * IT IS BOUNDED, and the bounds are the argument: ONE BIT, TWO CALL
 * SITES in ONE loop (am_bus.c's `steal_wait++` branch since R0426 and
 * its `waits++` branch since R0496 - ADR-0036 A2: node012B counts the
 * 68000's unsatisfied MEMORY CYCLES, colour clocks, whatever kept it
 * waiting), ONE SCALAR that the chipset alone consumes and clears. The
 * bus reaches no blitter internals and learns nothing about the blit.
 *
 * THE CONSUMPTION IS CROSS-COLOUR-CLOCK AND THAT IS LOAD-BEARING: the
 * bus calls this in the unsatisfied colour clock N, AFTER N's own
 * blt_tick has run, so the flag is consumed at N+1 - at EVERY colour
 * clock (R0496). Before A2 it was consumed at CPU-eligible clocks only,
 * which counted three of THOSE and charged twice the source's unit;
 * R0495 traced the demo's audio gaps to it.
 *
 * `chipset` must be non-NULL - the bus's own wire, established at
 * am_bus_init.
 */
static inline void am_chipset_note_cpu_denied(am_chipset_t *chipset)
{
    chipset->blt_cpu_denied = 1u;
}

am_status_t am_chipset_init(am_chipset_t *chipset);
am_status_t am_chipset_reset(am_chipset_t *chipset);

/*
 * R0559 (ADR-0041 Amendment A1 D4, D5 O7, RATIFIED 2026-11-15) - THE EXACT
 * PERIOD COUNTER of channel `channel`, read WITHOUT paying the debt: the
 * stored counter minus aud_lazy_debt (modulo 2^16, as the decrement is) for
 * a non-quiet channel, the stored counter for a quiet one. It is the one way
 * a test, a tool, the barrier hash (O4), am_chipset_state_equal (O5) or the
 * HAL reads the counter; it mutates nothing, so every observer sees the
 * representation the shipped image runs. Exact because every site that
 * changes the non-quiet set (the AUDx case, the DMACON clause) pays BEFORE
 * it changes it (A1 D4, D7.5).
 * Precondition: chipset initialized, channel < 4 (it indexes the per-channel
 * arrays and shifts 1u << channel).
 */
uint16_t am_chipset_aud_percnt(const am_chipset_t *chipset, unsigned channel);

/*
 * R0561 (ADR-0022 Amendment A1 D4, D5 O2, O3, O8; RATIFIED 2026-11-15, his
 * Q2 a: "the payment is the chipset's") - THE CIAs THROUGH THE CHIPSET.
 * `which` is the CIA's index: 0 is CIA-A, 1 is CIA-B.
 *
 * am_chipset_cia_read / am_chipset_cia_write are the ONLY way the 68000's
 * accesses reach am_cia_read / am_cia_write (am_memory.c calls them; the
 * arrow stays one-way, the CIA never calls memory). Each pays the deferred
 * E ticks first, then accesses that chipset's own CIA `which`, and returns
 * am_cia_read's / am_cia_write's status; the write then RE-ARMS the horizon
 * (a write may start, stop, reload or enable a timer), whether or not it
 * succeeded (a failed write changed nothing, and a re-arm is valid after any
 * write: A1 D4).
 *
 * am_chipset_cia_exact copies the stored CIA `which` into *out and advances
 * the copy by the debt: the EXACT CIA, read WITHOUT paying. It is the one
 * way the barrier hash, am_chipset_state_equal, the drive's pin read, a test
 * or a tool reads a CIA's deferred state; it mutates nothing, so every
 * observer sees the representation the shipped image runs.
 *
 * All three return AM_ERROR_INVALID_ARGUMENT for a NULL chipset, which >= 2,
 * or (am_chipset_cia_exact) a NULL out, BEFORE paying, reading, writing or
 * touching out. Precondition otherwise: chipset initialized.
 */
am_status_t am_chipset_cia_read(am_chipset_t *chipset, unsigned which, uint8_t reg, uint8_t *out);
am_status_t am_chipset_cia_write(am_chipset_t *chipset, unsigned which, uint8_t reg, uint8_t value);
am_status_t am_chipset_cia_exact(const am_chipset_t *chipset, unsigned which, am_cia_t *out);

/*
 * Reports the interrupt level this chipset is presenting on IPL2-IPL0
 * (R0353, ADR-0015 Decision 10). This is the read the machine's own
 * boundary poll performs at the start of every step.
 *
 * R0407: the sentence above is unchanged and is now ACCURATE - the level
 * reported is Paula's own, derived from INTENA/INTREQ (ADR-0023 D3),
 * where R0353 could only report what a test had written. The poll then
 * ORs it with am_bus_t.external_ipl before presenting anything to the
 * CPU (CC-9); this function knows nothing about that, deliberately, and
 * must not be asked to - the chipset cannot report a level the chipset
 * is not presenting (ADR-0023 Alternative E).
 *
 * A plain read: it advances no machine time, grants no bus cycle and
 * has no side effect of any kind.
 *
 * R0563 (ADR-0023 Amendment A2, G2 N-6): THIS IS THE LEVEL PAULA DERIVES
 * (eager, never lazy), and since R0563 it is NOT what the boundary poll
 * reads: the poll reads am_chipset_ipl_at below. The two differ only while
 * a register write's window is open (CC-41). [Amendment A3 (R0563,
 * RATIFIED 2026-11-21), D-A3.4: the new machine's poll does not call this
 * function either. With no window open (ipl_hold_until == 0) it reads the
 * field this function reports, chipset->ipl, directly - its `initialized`
 * test cannot fail there (the machine's step has checked its own, which
 * am_machine_init sets only after am_chipset_init succeeded), so his Q1 (a)
 * replaced it by the window test; with a window open it calls
 * am_chipset_ipl_at and then am_chipset_ipl_polled. Callers outside the
 * poll (tests, tools) still read the eager level here.] The sentence this replaced
 * said the sample point within the last bus cycle "is not legible in the
 * sources on hand" and deferred Figure 5-11's re-read; the figure was
 * re-read (MC68000 User's Manual p.5-10: IPL2-IPL0 are sampled at the
 * falling edge that ends S4 of the instruction's LAST BUS CYCLE), so the
 * poll's sample is the request CCK of that bus cycle for register-write
 * changes (CC-41), and the boundary CCK for chipset-event changes (H-7,
 * restated by A2 D-A2.3).
 *
 * `chipset` is const: presenting a level is something the chipset does
 * TO the CPU, and being asked what it is presenting changes nothing.
 *
 * Params: chipset - must be initialized.
 *         out_level - MANDATORY (never NULL): receives 0-7 on AM_OK,
 *                     and is left untouched otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL chipset or
 *          out_level), AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_ipl(const am_chipset_t *chipset, uint8_t *out_level);

/*
 * R0563 (ADR-0023 Amendment A2, D-A2.1, D-A2.2) - THE LEVEL PAULA PRESENTS
 * TO A SAMPLE TAKEN AT `sample_cck`. While a register write's window is
 * open and sample_cck < ipl_hold_until, the INTREQ and INTENA bits the
 * window's writes changed are read with the value they had before the
 * window's first change, every other bit as it stands, and the one
 * derivation (ADR-0023 D3) is applied to those values; otherwise it is
 * the eager level, am_chipset_ipl's. A chipset event's bit is therefore
 * never delayed by a window it did not write (D-A2.3), except its ENABLE
 * written in the window (D-A2.5) and the same-bit residual (D-A2.4).
 *
 * A PURE READ: it stores nothing, so it is not the lazy cache
 * am_chipset_ipl's contract forbids - two chipsets that memcmp equal still
 * answer equally. The one caller in src/ is the boundary poll.
 *
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL chipset or out_level),
 *          AM_ERROR_NOT_INITIALIZED; out_level untouched on failure.
 */
am_status_t am_chipset_ipl_at(const am_chipset_t *chipset, uint64_t sample_cck,
                              uint8_t *out_level);

/*
 * R0563 (ADR-0023 Amendment A2, D-A2.2, D-A2.4; G2 C-1) - THE POLL TELLS
 * THE CHIPSET ITS CCK, and the chipset RETIRES a finished window. If the
 * open window ends at or before poll_cck (ipl_hold_until <= poll_cck), the
 * window is retired: ipl_hold_until and the four mask/old fields become
 * zero. Every later sample is at least poll_cck, so a retired window could
 * never be asked about again. MUST BE CALLED AFTER THE POLL'S READ
 * (am_chipset_ipl_at): retiring first would drop a window the current
 * sample, which can be earlier than poll_cck, still needs (mutant M14).
 * A window is never retired by the clock alone (revision 1's rule, G2 C-1).
 * [Amendment A3 (R0563), RATIFIED 2026-11-21, D-A3.2: it retires and STORES
 * NOTHING ELSE - A2's ipl_poll_cck is gone from this machine; the merge test
 * of a later write uses ipl_hold_until == 0, equivalent by I1. The new
 * machine's poll calls it only when it finds a window open (D-A3.4).]
 *
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL), AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_ipl_polled(am_chipset_t *chipset, uint64_t poll_cck);

/*
 * R0563 (ADR-0023 Amendment A3, D-A3.3; RATIFIED by Francesco 2026-11-21) -
 * WIRING: the machine's Master Machine Time, for the register-write note.
 * Called ONCE, by am_machine_init (the one wiring site, ADR-0015 Decision 1),
 * beside am_memory_attach_timing, with the same clock the bus is wired to;
 * the pointer survives am_chipset_reset (wiring is not state). Its only
 * reader is ipl_note_write, which reads ->cck at a register write; the
 * chipset reads no other timing through it (ADR-0033 annotated). A chipset
 * never attached (a standalone bench) stamps 0 and has no poll reading it.
 *
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL chipset or timing),
 *          AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_attach_clock(am_chipset_t *chipset, const struct am_timing *timing);

/*
 * THE CUSTOM-REGISTER ENTRY POINTS (R0407, ADR-0023 Decision 2) - the
 * whole of Paula's interrupt-register behaviour, on this side of the
 * chipset boundary. Memory decodes an address to a select and calls
 * one of these; it applies no protocol and selects no chip internals
 * (Manifest Sec 14.2), exactly as R0406 established with am_cia_read /
 * am_cia_write.
 *
 * WORD SEMANTICS, and that is not an accident: F-II2's SET/CLR protocol
 * cannot survive byte decomposition, because a write must reach Paula
 * whole to know whether it is setting or clearing. That is why
 * am_memory.c grew a WORD-level resolution clause for the $DFF000
 * window; the three-clause ordering invariant is written at that site.
 *
 * am_chipset_custom_read - `reg` must be a READ select
 * (AM_CHIPSET_CUSTOM_INTENAR/INTREQR). The stored value is returned
 * whole; its bit 15 is already 0, because the SET/CLR bit is protocol
 * and is never stored - which is convention CC-8 ("has no meaning in the
 * read-only addresses", F-II1) satisfied by construction rather than by
 * a second mask here.
 *
 * am_chipset_custom_write - `reg` must be a WRITE select
 * (AM_CHIPSET_CUSTOM_INTENA/INTREQ/DMACON). F-II2 verbatim: bit 15
 * decides, the written 1-bits are set or cleared, the 0-bits are
 * untouched. The value is masked to the register's stored width (I-3;
 * AM_CHIPSET_DMACON_MASK for DMACON) and the presented level is
 * re-derived before returning.
 *
 * R0409 (ADR-0025 Decision 3) adds DMACONR $002 and DMACON $096 to these
 * two functions rather than to an Agnus entry point of its own, and both
 * halves of that are DELIBERATE and are recorded in the ADR's
 * Consequences as inherited couplings:
 *
 *   - the SET/CLR protocol constant is the interrupt-named
 *     AM_CHIPSET_INT_SETCLR, SHARED on purpose: node0166 defines ONE
 *     protocol for both register families ("interrupt registers, as well
 *     as the DMA control register"), so one transcription serves both.
 *   - a DMACON write therefore runs the interrupt-level derivation at
 *     the switch's tail. Idempotent and harmless: it is a new CALLER of
 *     ADR-0023 Decision 3's second derivation point, NOT a new
 *     derivation point, which is what keeps that Decision's
 *     two-points-and-no-more statement true.
 *
 * R0410 (ADR-0026 Decision 1, Amends ADR-0023 D2's contract) gives
 * am_chipset_custom_write a SECOND CLASS beside SET/CLR - the
 * DIRECT-REGISTER class, twenty-five selects wide. "Plain write"
 * under-describes it and the ADR says so, because the class does three
 * different things:
 *
 *   - BPLCON0, DDFSTRT/DDFSTOP, DIWSTRT/DIWSTOP and the six BPLxDAT
 *     latches STORE the written word whole;
 *   - BPL1MOD/BPL2MOD SIGN-LOAD it into a signed 16-bit field, because
 *     a modulo is a signed quantity (F-BP10);
 *   - the twelve pointer halves COMPOSE: PTH contributes bits 18:16 of
 *     the pointer, PTL bits 15:1, and bit 0 is forced 0. Neither half
 *     disturbs the other's bits, which is what lets the AHRM's own
 *     long-word idiom (node0077 - the pointer "written as a long word")
 *     work through the existing two-word path with no new mechanism.
 *
 * THE TWO CLASSES DO NOT MIX. The SET/CLR protocol and the
 * interrupt-level derivation at the switch's tail remain the three
 * interrupt-family registers' own; every direct-register case RETURNS
 * before that tail, so no bitplane write ever runs a derivation that
 * reads intreq/intena and could only recompute what was already there.
 *
 * R0412 (ADR-0028 Decision 3) adds FORTY-EIGHT selects to that same
 * direct-register class, and with them THE CLASS'S FIRST SIDE EFFECTS:
 *
 *   - the sixteen sprite pointer halves COMPOSE, in BPLxPT's exact
 *     shape (F-SP7) - PTH bits 18:16, PTL bits 15:1, bit 0 forced 0;
 *   - SPRxPOS and SPRxDATB STORE the written word whole;
 *   - a SPRxCTL write stores the word AND CLEARS spr_armed; a SPRxDATA
 *     write stores it AND SETS spr_armed.
 *
 * THE TWO SIDE EFFECTS LIVE HERE AND NOWHERE ELSE, and that placement
 * is ADR-0028 Decision 3 / Alternative D rather than convenience: the
 * DMA channel's own fetched words go "into SPRxPOS and SPRxCTL"
 * (node00C8), so the channel writes through THIS function exactly as
 * the CPU and a Copper MOVE do - one dispatch, three writers. Modelling
 * arm/disarm for CPU writes only would give one register two spellings,
 * and F-SP9's manual mode (which works with SPREN off, DATB then DATA)
 * is the source's own statement that the semantics belong to the write
 * path.
 *
 * R0413 (ADR-0029 Decision 5) adds TWENTY-SIX, and with them the
 * direct-register class's THIRD side effect and this window's FIRST NEW
 * READ SELECT since R0409:
 *
 *   - the eight audio pointer halves COMPOSE, in BPLxPT's exact shape
 *     for the fourth time - LCH bits 18:16, LCL bits 15:1, bit 0
 *     forced 0;
 *   - AUDxLEN, AUDxPER and AUDxVOL STORE the written word whole (the
 *     volume's 65-level encoding is DAC-side and this release has no
 *     DAC, so nothing consumes it);
 *   - an AUDxDAT write stores the word AND IS THE MACHINE'S OWN EVENT:
 *     with the channel idle, its DMA off and its interrupt clear it
 *     takes Figure 5-8's 000->010 arc - direct mode, entering the main
 *     loop with [volcntrld, percntrld, pbufld1, AUDxIR]; otherwise it
 *     is a holding-latch reload, which is what the arcs read as their
 *     `AUDxDAT` cause. The channel's OWN DMA delivers its fetched word
 *     through this same case: one dispatch, three writers, exactly as
 *     ADR-0028 D3 established for SPRxPOS/SPRxCTL.
 *   - ADKCON $09E is in the SET/CLR class beside INTENA/INTREQ/DMACON
 *     (node0166's one protocol, transcribed once); ADKCONR $010 reads
 *     the stored word back and is CLASS_READ.
 *
 * A DIRECT-MODE AUDxDAT WRITE THEREFORE RE-DERIVES THE PRESENTED LEVEL,
 * because its arc raises AUDxIR. That is a NEW CALLER of ADR-0023
 * Decision 3's second derivation point - the write path's tail - and
 * NOT a third point, exactly as R0409 said of DMACON; the difference is
 * only that this one reaches the derivation on a route of its own,
 * because it does not use the SET/CLR tail.
 *
 * `chipset` is const on the read: reading INTENAR, INTREQR, DMACONR or
 * ADKCONR has no documented side effect, unlike an 8520 ICR read.
 *
 * Params: chipset - must be initialized. reg - a select of the matching
 *         direction; anything else is a caller routing defect.
 *         out_value - MANDATORY (never NULL), untouched on any error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL, NULL out, or a select
 *          this direction does not own - which since R0409 includes the
 *          two BEAM selects, whose entry point is the next one),
 *          AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_custom_read(const am_chipset_t *chipset, uint8_t reg,
                                   uint16_t *out_value);
am_status_t am_chipset_custom_write(am_chipset_t *chipset, uint8_t reg,
                                    uint16_t value);

/*
 * THE ONE DECODE TABLE, AND ITS TWO DISPATCH ENTRIES (R0411, ADR-0027
 * Decision 4a).
 *
 * The Copper's MOVE names its destination as a REGISTER OFFSET - IR1
 * bits 8-1, an address in the $000-$1FE window - so this release needed
 * an offset-to-select map. One already existed, spelled as a switch on
 * 24-bit addresses inside am_memory.c. Decision 4a refused the second
 * copy: the table moves HERE, behind the chipset boundary where the
 * register map belongs (Manifest Sec 14.2), and memory's window router
 * DELEGATES to it. Memory keeps what is genuinely memory's - the
 * window's base address, the byte lanes, and the beam's clock
 * precondition, because the timing pointer is memory's - and the edge
 * runs one way only, memory to chipset. The rejected placements are on
 * the record: a duplicate table (the two-spelling defect R0396 found in
 * the parity rule) and a tick-to-memory callback (a Sec 14.2
 * inversion).
 *
 * am_chipset_custom_decode is a PURE LOOKUP and the only one: given an
 * offset it yields the select and its AM_CHIPSET_CUSTOM_CLASS_*
 * attribute, and it touches no state at all - which is why it takes no
 * chipset and cannot fail on one. `offset` is the window offset, i.e.
 * address bits 8:1 shifted back into place ($000-$1FE); anything with
 * bit 0 set or above $1FE is not an offset this window has, and decodes
 * to CLASS_NONE rather than being masked into one that exists.
 *
 * am_chipset_custom_write_offset is the WRITE half of the dispatch, and
 * BOTH writers use it: the Copper's MOVE, and memory's own word-write
 * path. It resolves the offset through the lookup and then does exactly
 * what the class says - CLASS_WRITE goes to am_chipset_custom_write,
 * CLASS_STROBE to am_chipset_custom_strobe, and everything else
 * VANISHES (a write to a read-only or unclaimed offset is the window's
 * placeholder, in both directions and for both callers).
 *
 * THE CDANG GATE IS THE CALLER'S, and only the Copper's caller applies
 * it (ADR-0027 D4): the CPU's path to a custom register was never
 * CDANG-gated on the hardware, and putting the check inside this
 * function would gate it for both.
 *
 * Params: offset - $000-$1FE; anything else decodes to CLASS_NONE.
 *         out_select / out_class - MANDATORY (never NULL), untouched on
 *         error. chipset - must be initialized. value - the whole word.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_custom_decode(uint16_t offset, uint8_t *out_select,
                                     uint8_t *out_class);
am_status_t am_chipset_custom_write_offset(am_chipset_t *chipset, uint16_t offset,
                                           uint16_t value);

/*
 * THE STROBE (R0411, ADR-0027 Decision 1) - COPJMP1 $088 and COPJMP2
 * $08A, and nothing else. "When you write to a Copper strobe address,
 * the Copper reloads its program counter from the corresponding
 * location register" (F-CP6): cop_pc := cop1lc or cop2lc, masked, and
 * cop_state := FETCH1.
 *
 * IT FIRES ON ANY ACCESS, INCLUDING A READ, and that is why it is an
 * entry point of its own instead of a case inside am_chipset_custom_
 * write. The manual's own startup code reads it - `MOVE.W
 * COPJMP1(a1),d0` (node0056, F-CP12) - so memory's READ path has to be
 * able to strobe. That path holds a `const am_memory_t *`, and
 * am_chipset_custom_read's own `const am_chipset_t *` contract is
 * deliberately left intact: the read path calls THIS function instead,
 * exactly as it already calls the non-const am_cia_read for a CIA read
 * that clears ICR or latches TOD (am_memory.c documents that
 * precedent). A read of a strobe address returns the window's
 * placeholder $0000 AND strobes.
 *
 * THE COUNTS ARE DETERMINATE, and are the machine's existing shapes
 * rather than new mechanisms: a word access strobes ONCE; a byte access
 * to $088 or $089 strobes once (the same select through the window's
 * existing address mask); a longword at $088 is two word cycles and
 * strobes COPJMP1 then COPJMP2 - the documented $09A/$09C longword
 * shape, applied here.
 *
 * Params: chipset - must be initialized. reg - COPJMP1 or COPJMP2;
 *         anything else is a caller routing defect and is rejected.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_custom_strobe(am_chipset_t *chipset, uint8_t reg);

/*
 * THE READ WITH A SIDE EFFECT (R0416, ADR-0031 Decision 6) - DSKBYTR
 * $01A, and SINCE R0429 (ADR-0039 D2) CLXDAT $00E. Two cases, and no
 * others: the class's whole membership.
 *
 * A FOURTH entry point, and it exists for a reason the three before it
 * could not raise: DSKBYTR is the first register in the model that has
 * BOTH a readable value and a documented read side effect. "As each
 * byte is received into the register, the DSKBYT bit is set true.
 * DSKBYT is cleared when the DSKBYTR register is read" (node0193), and
 * the other four fields of Table 8-7 still have to be composed and
 * handed back in the same access.
 *
 * WHY NOT THE TWO EXISTING SHAPES, stated so the class does not read as
 * a preference:
 *   - am_chipset_custom_read is `const am_chipset_t *` by ADR-0023
 *     Decision 2, and that contract is deliberately KEPT rather than
 *     widened for one register - widening it would put every future
 *     read select under a non-const signature to serve one that needs
 *     it.
 *   - am_chipset_custom_strobe answers ANY access and returns the
 *     window's placeholder, because a strobe has no value. This one
 *     answers READS ONLY and returns a composed word.
 * So it takes the strobe's ROUTE without taking its class: a dedicated
 * non-const entry called from memory's const read path, where
 * `memory->chipset` is itself a non-const pointer and nothing is
 * laundered - the R0411 COPJMP precedent, and before it the CIA read
 * that clears ICR or latches TOD through the same idiom.
 *
 * THE COMPOSITION IS LIVE, node0193's Table 8-7 field by field:
 *
 *   bit 15 DSKBYT     `dsk_byt`, and THE READ CLEARS IT.
 *   bit 14 DMAON      SRC-7's THREE-WAY AND: DSKLEN's DMAEN AND
 *                     DMACON's DSKEN AND DMACON's DMAEN. "All the
 *                     various DMA bits must be true" is a positive
 *                     completeness statement in the chapter's own
 *                     dedicated table, and it wins over node0030's
 *                     appendix gloss, which prints a two-way mirror
 *                     omitting DSKEN. Row; trigger: hardware evidence.
 *   bit 13 DISKWRITE  `dsk_len` bit 14, read back live.
 *   bit 12 WORDEQUAL  the LAST FED WORD equals DSKSYNC. M-8, DISCLOSED:
 *                     this rendering is STABLE BETWEEN FEEDS, where the
 *                     hardware's is deliberately brief ("as little as
 *                     two microseconds"). Guest code could poll it
 *                     reliably against this model and fail on hardware.
 *   bits 11-8         never set: "Currently unused; don't depend on
 *                     read value."
 *   bits 7-0 DATA     `dsk_bytdata`, the last word's LOW byte (CC-25).
 *
 * A BYTE ACCESS CARRIES THE EFFECT ONCE, and a longword at $01A is two
 * word cycles of which only the first is this register - the same
 * determinate counts ADR-0027 D1 states for the strobe, reached through
 * the window's existing address mask rather than through a new rule.
 *
 * CLXDAT IS THE SECOND CASE (R0429, ADR-0039 D2) and is far simpler,
 * because there is nothing to compose: the register IS the accumulated
 * word den_collide ORs into once per hires period. It RETURNS THEN
 * CLEARS, in that order and for DSKBYTR's own reason - "its contents
 * are automatically cleared to 0 after it is read" (node015C) means the
 * read that clears must still report what it cleared. Any bus read of
 * $DFF00E consumes the collisions, a debugger's included; the
 * ownership-respecting way to inspect is am_chipset_custom_read's const
 * path, which REJECTS this select rather than answering it.
 *
 * Params: chipset - must be initialized. reg - AM_CHIPSET_CUSTOM_DSKBYTR
 *         or AM_CHIPSET_CUSTOM_CLXDAT; anything else is a caller routing
 *         defect and is rejected.
 *         out_value - MANDATORY (never NULL), untouched on any error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_custom_read_effect(am_chipset_t *chipset, uint8_t reg,
                                          uint16_t *out_value);

/*
 * THE DRIVE BOUNDARY (R0416, ADR-0031 Decision 2) - two entries, named
 * once, and honestly described.
 *
 * am_chipset_disk_input  - "the next word arrives from the selected
 *                          drive".
 * am_chipset_disk_output - "the word the controller is PRESENTING to
 *                          the drive, if any". A QUERY since R0464: it
 *                          consumes nothing and mutates nothing.
 * am_chipset_disk_write_state - "is the controller writing, and is a
 *                          write word outstanding?" (R0464). A query
 *                          too, for the drive layer's writes-quiet
 *                          predicate.
 *
 * WHAT THEY ARE: THIS RELEASE'S TEST-INJECTION SEAM, and no more than
 * that. ADR-0031 D2 deletes the contract claim an earlier revision made
 * here, and the deletion is the honest part (attempt 1's M-3): a real
 * ADF/medium layer will need drive selection, motor, track, index and
 * write protection, two word-shaped entries cannot carry them, and they
 * WILL be extended. Manifest Sec 4.6 forbids promising otherwise. No
 * drive, no medium and no ADF layer exists or is built here (F-DK7); the
 * boundary is DEFINED so that layer can plug in later without
 * re-deciding anything. [R0452, ADR-0055 D1: the internal drive DF0 now
 * EXISTS, present and empty, as far as its four sense lines go -
 * am_chipset_disk_sense below; no medium and no ADF layer, still.]
 *
 * WHY THEY ARE FUNCTIONS AND NOT A PASSIVE FIELD, since the CIA's own
 * `port_x_input` is the nearest in-house alternative and was considered
 * (ADR-0031 Sec 7.5): a word's ARRIVAL is an EVENT. It must set DSKBYT,
 * update WORDEQUAL's basis and fire DSKSYN, and a passive field cannot
 * do any of that without a polling step somewhere. And a necessary
 * caller IS a real caller - the read engine is entirely input-driven, so
 * without this entry the release's own acceptance suite could not exist,
 * which is why this is not ADR-0008's rejected speculative generality.
 *
 * THE INPUT PATH IS NOT GATED BY ARMING OR BY DMACON (M-6, sourced): any
 * arriving word sets DSKBYT and DATA, updates WORDEQUAL, and fires
 * DSKSYN on a DSKSYNC match - node0193's own stated use ("DSKBYTR may be
 * used to synchronize the processor to the disk rotation BEFORE issuing
 * a read or write under DMA control") and node0195's independence
 * sentence. Only the TRANSFER is gated. Because it can raise an
 * interrupt from OUTSIDE am_chipset_tick, this function re-derives the
 * presented level itself when it does - a new CALLER of ADR-0023
 * Decision 3's second derivation point, not a third point.
 *
 * WHAT A WORD IS ACCEPTED FOR TRANSFER (R0476, ADR-0031 Amendment A2 -
 * THIS PARAGRAPH PREVIOUSLY STATED THE OPPOSITE and is the public
 * contract R0476's own first sweep missed, caught at its Gate 2 review):
 * with ADKCON.WORDSYNC clear, every word. With it set, the GATE opens
 * ONCE - "no data is transferred until a word is found in the input
 * stream that matches the word in the DSKSYNC register" (node0195), and
 * the word that opens it is not itself transferred because "DMA will
 * start with the following word from the disk" (node0195). ONCE OPEN,
 * EVERY WORD IS TRANSFERRED, A FURTHER MATCH INCLUDED: node0195's third
 * clause says only that the controller "will resync", which is
 * word-framing alignment, and never that a matching word is withheld.
 * RKM Devices Appendix C settles it without interpretation - the Amiga
 * "does a full track read ... The data buffer is examined ... It can
 * then search past the gap for the next sync byte" - a search of the
 * DMA buffer for a $4489 that must therefore be in it.
 *
 * WHERE AN ACCEPTED WORD GOES (R0464, ADR-0031 Amendment A1, A1.2 item
 * 4): into the THREE-WORD FIFO, when the controller is armed in the READ
 * direction with both DMACON bits set and words left to admit. CC-26's
 * one-word overrun is RETIRED with the buffer it described. What
 * replaces it:
 *
 *   - a word arriving with the FIFO FULL is NOT admitted, and is counted
 *     in `dsk_overflows` (C-F1, disclosed);
 *   - a word arriving while DMAEN or DSKEN is CLEAR is NOT admitted, and
 *     is LOST - queued words stay and move when the bits return. This is
 *     M-11 CHANGED: the ratified controller kept the LAST arrival across
 *     a suspend, and now up to three words queued BEFORE the suspend
 *     survive and nothing from during it;
 *   - a word arriving while the controller is DISARMED is NOT admitted,
 *     so it no longer reaches RAM at the first slot after an arming
 *     (also changed, and also disclosed).
 *
 * NONE of that touches the serializer side above: DSKBYT, DATA,
 * `dsk_dat`, WORDEQUAL and DSKSYN are unchanged and ungated, which is
 * what keeps M-6 the model's ONLY ungated path.
 *
 * ABSENT-DRIVE POSTURE: with no caller, a read DMA waits indefinitely
 * and DSKBYTR stays empty. That is faithful - no medium, no data - and
 * it is the posture this release actually ships with. [R0452, ADR-0055
 * D1: the posture STANDS unchanged with DF0 present and empty - it is
 * the absent MEDIUM that delivers no words.]
 *
 * THE OUTPUT SIDE IS A QUERY (R0464, A1.2 item 6), and the ratified
 * sentence "the drive TAKES the word" is REPLACED by "the controller
 * PRESENTS a word for one serializer period". `out_present` reports
 * whether a word is presented; when it is 0, `*out_word` is untouched -
 * the ratified half of the contract, and unchanged. NOTHING IS CONSUMED
 * EITHER WAY, so calling it twice in a period answers twice, and not
 * calling it at all changes nothing:
 *
 *   - the CONTROLLER clocks the write serializer, one word per 112 CCK,
 *     whatever the drive does. A write armed with no drive selected,
 *     stopped, empty or ejected still completes and still raises DSKBLK;
 *   - a presented word lasts EXACTLY ONE PERIOD, and the drive's own
 *     word period is the same 112 CCK, so exactly one drive boundary
 *     falls inside each presentation at every phase. THE TWO PERIODS
 *     MUST STAY EQUAL: a drive sampling faster duplicates words, one
 *     sampling slower drops them;
 *   - CHANGED: the ratified entry presented a pending write word even
 *     after a DISARM. A disarm now stops further takes, and only the
 *     word already presented finishes its period.
 *
 * Because it consumes nothing and raises nothing, no DSKBLK and no
 * chipset mutation happens at a drive call: every DSKBLK stays inside
 * am_chipset_tick, so ADR-0023 Decision 3 gains no derivation point and
 * Manifest Sec 16.3 is untouched.
 *
 * am_chipset_disk_write_state answers the drive layer's other question,
 * and answers it without the drive holding state of its own: `writing`
 * is true while the transfer is armed in the write direction OR a word
 * is still presented, and `pending` equals `writing` because under these
 * rules no write word can be queued while `writing` is false. Read words
 * in the FIFO are never pending.
 *
 * Params: chipset - must be initialized. word - the arriving word.
 *         out_word / out_present, out_writing / out_pending - MANDATORY
 *         (never NULL), untouched on error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_disk_input(am_chipset_t *chipset, uint16_t word);
am_status_t am_chipset_disk_output(const am_chipset_t *chipset, uint16_t *out_word,
                                   int *out_present);
am_status_t am_chipset_disk_write_state(const am_chipset_t *chipset,
                                        int *out_writing, int *out_pending);

/*
 * THE DISK SENSE LINES (R0452, ADR-0055 D2/D3) - the internal drive DF0,
 * present and empty (D1, a ratified machine configuration: no diskette,
 * no external drives), answering on CIA-A PA2-PA5.
 *
 * Reads CIA-B PB3's PIN (SEL0*, through am_cia_port_b_pin) and writes
 * CIA-A's port_a_input bits 2-5 through am_cia_port_a_input_bits with the
 * literal mask 0x3Cu: with DF0 SELECTED the caller's `sense_bits`, and
 * $3C (1111, the pull-ups) otherwise. Nothing else is touched; no state
 * of its own.
 *
 * R0462 (ADR-0061 D3.6) - THE SENSE VALUE IS NOW A PARAMETER, and that
 * one change is what lets a real drive answer without this function
 * knowing a drive exists. The ratified entry composed the constant $38
 * (PA5..PA2 = 1110: CHNG* low, the rest high) from ADR-0055's table;
 * the value now comes from the DRIVE, through the bus
 * (am_bus_drive_sense_bits), and the chipset keeps doing the one thing
 * that is genuinely its own - applying SEL0*. THE CHIPSET READS NO
 * am_drive_t FIELD and the drive reads no chipset field (D4.4); the
 * value crosses as a byte.
 *
 * WITH NO DRIVE ATTACHED the bus returns exactly $38, so a bench bus
 * behaves precisely as it did before this release.
 *
 * Params: chipset - must be initialized.
 *         sense_bits - CHNG*, WPRO*, TK0* and RDY* in ADR-0055 D2's own
 *         PA2-PA5 positions. Bits outside the literal mask 0x3Cu cannot
 *         reach CIA-A: am_cia_port_a_input_bits confines the write, which
 *         is why no second mask is applied here.
 *
 * WHEN IT RUNS: immediately before every guest read of CIA-A PRA, from
 * am_memory.c's CIA read dispatch - the one site in the model
 * (tests/check_disk_sense_structure.sh). Between two such reads CIA-A's
 * bits 2-5 hold the value derived at the last one, so a stale answer can
 * be stored but never reach a program (D3, C-1). A reader OUTSIDE the
 * guest - a debugger, a state dump, a future drive-layer diagnostic -
 * must call this first, the rule ADR-0054 D4 set for
 * am_chipset_denise_sync. It MUTATES CIA-A, so the pointer is not const.
 *
 * Params: chipset - must be initialized.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL),
 *          AM_ERROR_NOT_INITIALIZED (CIA-A is then untouched).
 */
am_status_t am_chipset_disk_sense(am_chipset_t *chipset, uint8_t sense_bits);

/*
 * R0462 (ADR-0061 D4.4) - THE DRIVE'S OTHER TWO BOUNDARY ENTRIES, and
 * they exist so that the drive layer selects NO CHIP INTERNALS from
 * outside the boundary (ADR-0023 D6's rule, applied to a new caller).
 *
 * am_chipset_disk_drive_pins - CIA-B's PB0-PB3 and PB7 PIN levels, in
 *   their own bit positions, with the other three bits zero: PB4-PB6 are
 *   SEL1*-SEL3*, which are no business of DF0's (ADR-0055 D1 - no
 *   external drives). It is am_cia_port_b_pin five times and nothing
 *   else, so a step, a select or a motor latch is judged on the PIN, not
 *   on the latch - a PRB write with PB3 still an input selects nothing.
 *   TOTAL, in am_cia_port_b_pin's own defensive shape: a NULL or
 *   uninitialized chipset reads $8F, every line at its pull-up (nothing
 *   selected, motor off, no step edge).
 *   R0570 (ADR-0091 D4.5; spec 5.1), AM_EXT_DRIVES: PB4-PB6 (SEL1*-SEL3*,
 *   $10/$20/$40) are returned too, PB6 with PBON's override; the floating
 *   read is then $FF. Its callers are the drives (through the bus) and the
 *   bus (the sense composition, DF3's live select).
 *
 * am_chipset_disk_index - a negative edge on CIA-B's FLAG, which is
 *   where DSKINDEX* is wired (Table 8-5: "Can be used to create a level
 *   6 interrupt"). It is am_cia_flag_input and nothing else, so the
 *   DRIVE NEVER TOUCHES A CIA. DISCLOSED: the CIA-B PORTS/EXTER block
 *   inside am_chipset_tick has already run by the time the drive ticks,
 *   so EXTER is seen ONE COLOUR CLOCK LATER than the pulse.
 *
 * Returns: am_chipset_disk_index - AM_OK, AM_ERROR_INVALID_ARGUMENT
 *          (NULL), AM_ERROR_NOT_INITIALIZED.
 */
uint8_t     am_chipset_disk_drive_pins(const am_chipset_t *chipset);
am_status_t am_chipset_disk_index(am_chipset_t *chipset);

/*
 * THE SERIAL BOUNDARY (R0417, ADR-0032 Decisions 3 and 5) - two
 * entries, and the model's FIRST CHARACTER-STREAM BOUNDARY to the
 * outside world.
 *
 * am_chipset_serial_rx - "the RXD pin is at this level now".
 * am_chipset_serial_tx - "what level is the TXD pin at now".
 *
 * WHAT THEY ARE: PINS, and no more than that. Unlike the drive boundary
 * one screen above, neither of these is an EVENT: a pin level is state
 * (ADR-0032 Alternative E - the CIA's own `port_x_input` field is the
 * nearest in-house precedent and is SUBSTANTIALLY ADOPTED here). So
 * am_chipset_serial_rx is semantically a field-set: it stores the level
 * and does NOTHING ELSE - it raises no interrupt, composes nothing, and
 * ADDS NO DERIVATION POINT. RBF is raised inside am_chipset_tick, where
 * the receiver's own machinery lives and where it folds into the tick's
 * existing `changed` flag. The function wrapper exists for
 * encapsulation, so that the field stays the chipset's (Manifest
 * Sec 15.6) and callers do not reach into the struct.
 *
 * R0434 (ADR-0043 D2) ADDS ONE LINE TO IT AND CHANGES NEITHER OF THOSE
 * SENTENCES: the seam also clears `ser_quiet` bit 1, because it is the
 * only writer of `ser_rxd` outside reset and init and that field is an
 * input of the receiver's quiescence predicate. Clearing a DERIVED flag
 * is not raising an interrupt, composing a register or adding a
 * derivation point - nothing outside the chipset can observe it - so
 * "it stores the level and does nothing else" stays true of everything
 * a caller can see. Several calls between two ticks each clear the bit;
 * the next tick's arc compares the FINAL level with `ser_rx_prev`,
 * exactly as the ungated model did.
 *
 * WHY THE BOUNDARY IS BIT-LEVEL AND NOT WORD-LEVEL (F-SR6, ADR-0032
 * Alternative A rejected): the UART's own documented semantics are
 * bit-level. SERDATR bit 11 is RXD's live level for a DIRECT BIT TEST
 * (node01A3), UARTBRK is defined as holding a PIN low (node0012), and
 * the receiver samples "every N+1 color clocks" (node01A1). A
 * word-granular seam would erase all three.
 *
 * BYTE DECODE IS THE HARNESS'S, NOT THE MODEL'S (Manifest Sec 14.2,
 * ADR-0032 D5/Alternative B): the model has pins; turning a bit stream
 * back into characters is done tools-side, at the rate the harness
 * reads out of the MODELLED SERPER rather than at an assumed constant.
 *
 * THE POLLING CONTRACT, and it is what makes a single sample per bit
 * well-defined (ADR-0032 D5): the consumer polls TXD ONCE PER COLOUR
 * CLOCK, AFTER am_chipset_tick, and the level is STABLE ACROSS THE
 * WHOLE BIT INTERVAL. At RATE = 0 - one CCK per bit, the fastest the
 * register can express - the interval IS one colour clock, and without
 * the "after the tick" half of the contract a poller could see each bit
 * once, twice or not at all.
 *
 * THE HOST BRIDGE IS NOT HERE AND IS NOT PROMISED (D10, Manifest
 * Sec 4.6): a real serial console will bring its own buffering and rate
 * adaptation, and this seam carries neither. It is defined so that
 * layer can plug in later without re-deciding anything - and ADR-0032
 * D9 records that this release does NOT fire ADR-0008's HAL trigger,
 * because nothing here calls a platform service.
 *
 * am_chipset_serial_tx RETURNS THE LEVEL DIRECTLY, 0 or 1, and takes
 * the am_cia_port_a_pin shape rather than this file's usual
 * status-plus-out-parameter one: it is a PIN READ, the same thing that
 * function is, and the house already has exactly one such reader. A
 * NULL or uninitialized chipset returns 1 - the MARK level an undriven
 * serial line idles at, and the same level `ser_tsr`'s own reset
 * posture produces - a defensive read of a line nobody is driving,
 * never a crash path. That is am_cia_port_a_pin's own sentence, applied
 * to the other end of the machine.
 *
 * Params: chipset - must be initialized (am_chipset_serial_rx);
 *         am_chipset_serial_tx tolerates NULL as described above.
 *         level - any nonzero stores 1, the am_memory_set_overlay
 *         convention.
 * Returns: am_chipset_serial_rx - AM_OK, AM_ERROR_INVALID_ARGUMENT,
 *          AM_ERROR_NOT_INITIALIZED. am_chipset_serial_tx - 0 or 1.
 */
am_status_t am_chipset_serial_rx(am_chipset_t *chipset, int level);
int am_chipset_serial_tx(const am_chipset_t *chipset);

/*
 * R0418 (ADR-0033 D1/D3/D4) - THE THREE CONTROLLER-PORT SEAMS.
 *
 * `count` in 0..255 is a real crossing count and clears the channel's
 * open bit; AM_CHIPSET_POT_OPEN sets it and zeroes the target (the
 * canonicalisation). `levels` carries the four pot pins in bits 3-0.
 *
 * am_chipset_joy_pins SETS THE PINS AND PERFORMS THE STEP, because the
 * pins can only change through it, so the call IS the pin-change
 * event - the am_chipset_disk_input shape rather than
 * am_chipset_serial_rx's, and for the reason that discriminates them:
 * a quadrature counter has no model-side timebase for a caller's rate
 * to override. The pins ARE its clock (node0038: "Each counter is
 * clocked by signals from two controller pins").
 *
 * THE CONTRACT THAT CREATES, stated here because a host-input bridge
 * will read this and not the ADR: the caller must present each
 * DISTINCT pin state once, or transitions are lost.
 *
 * THE REAL BOUND, computed rather than gestured at. node0181 and
 * node010A both give 200 count pulses per inch, and node010A's own
 * worked maximum is 38 in/s, so the seam must absorb 200 x 38 =
 * 7,600 phase transitions per second at the documented maximum.
 * This machine runs 15,734 scan lines per second, so a bridge
 * sampling ONCE PER SCAN LINE clears the requirement by about 2x -
 * comfortably, but only just. Sampling once per VERTICAL BLANK does
 * NOT: 60 calls/s against 7,600 transitions/s is short by ~127x,
 * sufficient only up to about 0.3 in/s. (An earlier draft of this
 * comment claimed three orders of magnitude of margin and blessed
 * vblank sampling; both were wrong, the first by ~500x.)
 *
 * Any nonzero level stores 1 (the am_chipset_serial_rx convention).
 */
#define AM_CHIPSET_POT_OPEN ((uint16_t)0x0100u)

am_status_t am_chipset_pot_target(am_chipset_t *chipset, uint8_t index,
                                  uint16_t count);
am_status_t am_chipset_pot_pins(am_chipset_t *chipset, uint8_t levels);
am_status_t am_chipset_joy_pins(am_chipset_t *chipset, uint8_t port,
                                uint8_t x, uint8_t xq,
                                uint8_t y, uint8_t yq);

/*
 * R0471 (ADR-0055 Amendment A1) - the fire buttons on CIA-A PA6/PA7.
 * `value` carries the two pins in bits 7-6, active low (0 = pressed);
 * every other bit is masked away. The one entry through which a controller
 * -port device may reach port A, and the only caller besides
 * am_chipset_disk_sense - each pinned to its own literal mask.
 */
am_status_t am_chipset_fire_pins(am_chipset_t *chipset, uint8_t value);

/*
 * THE BEAM READ (R0409, ADR-0025 Decision 2) - VPOSR $DFF004 and VHPOSR
 * $DFF006, composed from the master clock's own counters.
 *
 * A THIRD entry point, and A STATED DEPARTURE from ADR-0023 Decision 2's
 * single custom-read function: that one cannot carry the clock without
 * the chipset storing a pointer to it, and no pointer may enter
 * am_chipset_t (the memcmp constraint - ADR-0022 D2, re-argued as
 * ADR-0025 Alternative B). So the clock arrives as a CALL ARGUMENT, the
 * same shape am_chipset_tick already uses (ADR-0015 Alternative E3), and
 * neither the counters nor a pointer to them is duplicated anywhere.
 * Memory obtains its own const arrow through am_memory_attach_timing.
 *
 * THE COMPOSITIONS, F-AG7's bit layouts exactly:
 *
 *   VHPOSR = (vpos & $FF) << 8 | (hpos & $FF)
 *            bits 15-8 are V7-V0 and bits 7-0 are H8-H1. H8-H1 IS the
 *            colour-clock index: the register's stated resolution is
 *            "1/160th of the screen width" = 280 ns = one CCK, there is
 *            no H0 bit, and timing.hpos counts exactly that. The NTSC
 *            long line's slot 227 encodes with no special case.
 *   VPOSR  = (LOF << 15) | (chip_id << 8) | ((vpos >> 8) & 1)
 *            with LOF read from the master clock's FIELD FLOP through
 *            am_timing_field_is_long (R0431/ADR-0040 D4 - this said
 *            "constant 0 (interpretation I-6)", and I-6 is discharged:
 *            its value survives as the flop's reset and forced value),
 *            chip_id derived PER READ from the clock's video standard
 *            (I-8), and bit 0 the V8 overflow of the line counter -
 *            which a long PAL field's line 312 finally makes
 *            load-bearing.
 *
 * `chipset` is currently consulted for the INITIALIZED CHECK ONLY - a
 * forward provision for BPLCON0 and the light-pen latch (with LPEN set,
 * "the value in VPOSR is frozen" - F-AG10), said rather than left silent
 * (Manifest Sec 7.2). It is const, and reading the beam has no
 * documented side effect.
 *
 * `timing` is const for ADR-0013 Decision 3(d)'s reason: a participant
 * READS machine time and never advances it. Which colour clock the value
 * describes is therefore the caller's question, not this function's -
 * for a CPU access it is the CCK the bus granted, which under the R0356
 * parity rule is always an EVEN hpos.
 *
 * Params: chipset - must be initialized. timing - non-NULL; the clock
 *         the value is composed from. reg - AM_CHIPSET_CUSTOM_VPOSR or
 *         AM_CHIPSET_CUSTOM_VHPOSR; anything else is a caller routing
 *         defect. out_value - MANDATORY (never NULL), untouched on any
 *         error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_beam_read(const am_chipset_t *chipset,
                                 const struct am_timing *timing,
                                 uint8_t reg, uint16_t *out_value);

/*
 * THE DISPLAY REPRESENTATION'S ONE ACCESSOR (R0427, ADR-0037 D5;
 * a THIRD POINTER since R0428, ADR-0038 D5).
 *
 * Hands back the LAST COMPLETED scan line: THREE pointers into the
 * buffer den_tick is not currently writing - colour, planar code and
 * sprite presence - the number of periods that line actually emitted,
 * and the line's own vpos. It RECOMPUTES NOTHING -
 * ADR-0026 Decision 3's "READS the fact" discipline, the same one
 * am_chipset_bitplane_claims keeps - so no consumer can ever see a
 * prediction instead of what the machine did.
 *
 * THE POINTERS ARE BORROWED, and the contract is C-DN8's: valid only
 * until the machine's NEXT LINE BOUNDARY. Copy inside that window or
 * read the line before advancing the machine past it; nothing here
 * defends a caller that does neither, because a defence would need a
 * copy this model refuses to make (no allocation, Manifest Sec 7.3).
 *
 * BEFORE THE FIRST LINE BOUNDARY the reset state is reported honestly:
 * units = 0 and vpos = 0, with all three pointers into buffer 1
 * (den_cur is 0 at reset, so the "completed" buffer is the one never
 * written). A
 * caller that respects `units` reads nothing at all, which is the truth
 * - no line has completed yet.
 *
 * Params: chipset - must be initialized. out - MANDATORY (never NULL),
 *         untouched on any error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */

/*
 * R0446 (ADR-0054 D4) - THE DEFERRED DENISE'S OBSERVATION HOOK.
 *
 * Flushes the pending run: every colour clock appended since the last
 * flush is replayed, in order, so that Denise's internal state is the
 * state the per-clock engine would hold at this instant.
 *
 * THE MODEL NEVER CALLS IT. Its own consumers - the CLXDAT read, the
 * line-boundary publication, every Denise input write - flush
 * internally, which is what makes the deferral invisible to a program.
 * This entry point exists for OBSERVERS OUTSIDE THE MODEL that read
 * Denise pipeline state directly: the acceptance suites that hash
 * den_sr/den_out/den_hist/clxdat and the converter arrays, and any
 * future instrument that does the same. check 17 of
 * tests/check_denise_structure.sh asserts that src/ contains no caller,
 * because "the model never calls it" is a property to enforce rather
 * than to remember.
 *
 * IT IS OBSERVATIONALLY NEUTRAL, which is what lets a harness call it
 * freely: replaying [a,b) and then [b,c) is replaying [a,c), so a flush
 * at an instant the model would never flush changes no later observable.
 * That is also why ADR-0054 D4 can keep the twenty-four per-clock
 * denise_state_* goldens - produced by the PER-CLOCK engine - as the
 * oracle: a value that reproduces after a sync is the value the
 * per-clock engine held at that instant.
 *
 * It MUTATES the chipset (that is its purpose), so the pointer is not
 * const - the reason ADR-0054 rejected making am_chipset_display_line
 * itself sync.
 *
 * Params: chipset - must be initialized.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */

/*
 * R0437 (ADR-0045) - PAULA'S AUDIO OUTPUT REPRESENTATION, the audio
 * analogue of am_display_line: the machine-side, consumable per-channel
 * output sample and its fixed stereo side. A later Platform Output
 * release's HAL audio sink and Pi 4 audio device consume it and fire
 * the ADR-0008 audio HAL trigger - NOT here (D5).
 *
 * `sample[x]` is the signed DAC output: aud_outsample[x] (the penhi-
 * selected 8-bit signed byte, D1) times the volume read LIVE from
 * AUDxVOL at call time (D2/D3), clamped to Paula's 0..64 range. The
 * clamp min(AUDxVOL & 0x7F, 64) IS node0017's bit-6 decode - bit 6
 * forces 64, bits 5-0 give 0..63 - equal for every input (No Magic
 * Sec 7.2). Range -128*64 = -8192 .. +127*64 = +8128, which cannot
 * overflow int16, so no saturation (alt D). Reading the volume live is
 * what makes volume envelopes/tremolo (node00E7, RKM node0035
 * ADCMD_PERVOL) track without a DMA restart.
 *
 * `side[x]` is the FIXED Amiga stereo assignment (SRC-4, node00D9 as
 * adjudicated on Historical Fidelity, Sec 7.3 #1): channels 0 and 3 ->
 * LEFT, channels 1 and 2 -> RIGHT. The web AHRM's R-L-L-R is a recorded
 * web-edition error; the printed manual (HRM 1e, 6th print, 1988,
 * p.136) and real hardware are 0,3 = LEFT. A later mixing/sink release
 * consumes this and MUST NOT re-decide it (ADR-0029).
 *
 * This is a PURE READ: it mutates no machine state and recomputes no
 * arc (the am_chipset_display_line "READS the fact" discipline). An
 * idle/disabled channel reports its held byte times the live volume -
 * never a forced zero (C6); whether an off channel's DAC gates to
 * silence is a disclosed residual for the audible-output release.
 *
 * Params: chipset - must be initialized. out - MANDATORY (never NULL),
 *         untouched on any error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
typedef enum am_audio_side {
    AM_AUDIO_SIDE_LEFT  = 0,
    AM_AUDIO_SIDE_RIGHT = 1
} am_audio_side_t;

typedef struct am_chipset_audio_output {
    int16_t sample[4];   /* signed DAC output, -8192..+8128           */
    uint8_t side[4];     /* am_audio_side_t: 0,3 = LEFT; 1,2 = RIGHT  */
} am_chipset_audio_output_t;

/*
 * THE AUDIO OUTPUT STAGE'S CADENCE, in colour clocks (ADR-0045 A1, R0498).
 *
 * It is ADR-0046 D2's tap cadence, and since A1 it is ALSO the machine's
 * output stage's own clock: the low-pass filter's coefficients are a
 * function of the colour clock over this number, so it may no longer be
 * changed as a Platform Output parameter alone. `am_bus.c` taps on it and
 * `am_paula.c` (since R0519, ADR-0067 D1; `am_chipset.c` before) asserts the
 * rate it derived the coefficients at against it, which is what keeps the
 * two from drifting apart silently (Sec 16.3).
 *
 * THREE HAL FIGURES RE-DERIVE THIS RATE and must move with it:
 * AM_AUDIO_RPI4_TAP_HZ_X100 and PWM_RANGE (src/hal/rpi4/am_audio_rpi4.c,
 * the two lines that set the device's actual rate) and the rate main.c
 * prints beside them. They are HARDCODED DUPLICATES, not references -
 * nothing pins them, and the static assertion below guarantees only that
 * THIS cadence cannot change silently. A developer stopped by that
 * assertion must then come here and move all three by hand. (The first
 * draft of this paragraph called them "consumers, not second
 * definitions", which is what a reference would be and they are not -
 * blind Gate 2 attempt 4, M-1.)
 */
#define AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK 64u

/*
 * R0519 (ADR-0067 D1) - am_chipset_audio_filter and am_chipset_audio_output
 * are RETIRED for the new machine (they remain in reference/): the stage's
 * clamp, side map, mix and low-pass filter moved, verbatim, into Paula's
 * output process (src/machine/am_paula.c), which computes the sample from
 * the TAP entries the bus appends to the line record. The type above stays:
 * Paula's stage fills it per TAP exactly as the accessor filled it.
 *
 * THE STAGE'S INPUTS (ADR-0067 D2): the eight raw values at a cadence clock -
 * aud_outsample[0..3] and aud_vol[0..3], the volumes UNCLAMPED - copied out,
 * nothing mutated. The bus's only read of audio state; called from the TAP
 * append in am_bus.c alone (tests/check_bus_discipline.sh check (6)).
 * Params: chipset - must be initialized; outsample, vol - MANDATORY,
 *         untouched on any error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_audio_inputs(const am_chipset_t *chipset,
                                    int8_t outsample[4], uint16_t vol[4]);

/*
 * One colour clock of chipset participation - step (2) of the machine's
 * per-CCK order (ADR-0015 Decision 4). R0352 introduced it as a
 * deliberate NO-OP; R0406 gives it its first real work and consumes the
 * parameter R0352 parked (ADR-0022 Decision 4). The R0352 statement is
 * kept beneath its update rather than deleted, the way R0326's
 * quarantine trail is kept:
 *
 *   THE THREE DERIVED EVENT STREAMS (ADR-0022 D4). No new clock exists
 *   (ADR-0013's authority); all three are computed from the post-tick
 *   Master Machine Time this function is handed:
 *     - E period: one am_cia_e_tick on BOTH instances every 5 CCK,
 *       because E = CPU clock/10 = 2*CCK/10 = CCK/5 (node014D; F-CC1 is
 *       exact - 3,546,895*2/10 = 709,379 Hz, the AHRM's own PAL figure
 *       to the digit). The phase is fixed at cck % 5 == 0, derived
 *       STATELESSLY from the master clock - convention CC-3, licensed
 *       by the M68000 UM's own "impossible to guarantee phase
 *       relationship of E to CLK", and PERMANENT: no discharge trigger
 *       exists or is expected.
 *     - CIA-B TOD: one am_cia_tod_tick per horizontal line wrap
 *       (F-CC3 limb 1, verified).
 *     - CIA-A TOD: one am_cia_tod_tick per frame wrap - convention
 *       CC-2 under H-9 limb 2, whose OBSERVABLE consequence is stated
 *       because it is a modelling choice and not merely a phase:
 *       CIA-A TOD is beam-locked at 50.08 Hz PAL, where a
 *       mains-derived tick would be 50.00 Hz and independent of video.
 *
 *   TICK-PATH INFALLIBILITY, a stated rule (design Sec 3): enter_one_cck
 *   advances the clock BEFORE the chipset sees the CCK, so a chipset
 *   failure would lose that colour clock irrecoverably. NO NEW FAILURE
 *   MODE may be added to this function's real-work path. The two
 *   argument rejections below are host-API misuse, not runtime
 *   failures: with a live chipset and a live clock this returns AM_OK.
 *
 *   R0407 (ADR-0023 D5) adds ONE step after those three streams, under
 *   the same rule: the two CIA /IRQ lines are observed, a FALLING edge
 *   sets its INTREQ bit (CIA-A -> bit 3, CIA-B -> bit 13), and the
 *   presented level is re-derived if anything changed. All of it is
 *   arithmetic on this struct's own fields - no call that can fail, so
 *   no new failure mode reaches the real-work path.
 *
 *   R0409 (ADR-0025 D5) adds ONE compare-and-set, at the frame wrap this
 *   function already observes for CIA-A's TOD: INTREQ bit 5, VERTB. It
 *   FOLDS INTO THE SAME `changed` FLAG the CIA edges feed, so exactly
 *   one level derivation runs per colour clock and ADR-0023 D3's
 *   two-derivation-points statement stays true. Infallibility untouched:
 *   it is a bitwise OR on this struct's own field.
 *
 * It existed FIRST, empty, for one reason: the per-CCK order - Timing,
 * then every clocked participant in the AHRM's historical priority
 * order (F-6: fixed DMA channels, Copper, blitter), then the 68000 -
 * has to be STRUCTURAL CODE rather than a comment describing what a
 * later milestone will do (Manifest Sec 7.2). The Custom Chipset
 * milestone fills a call site that already runs in the right place,
 * instead of having to insert one and re-argue where it goes.
 *
 *   R0410 (ADR-0026 Decisions 2 and 4) adds THE FETCH ENGINE, and with
 *   it this function's third parameter. It is the largest thing the
 *   tick has ever done, and every part of it is still infallible:
 *     - the five-step gate (enables, BPU, the vertical window, the
 *       clamped-masked horizontal window, the cell's plane) is
 *       arithmetic on this struct's own fields and the clock's;
 *     - the fetch itself is ONE call, am_memory_storage_read16 on a
 *       pointer masked to bits 18:1 - which is inside the 512 KB chip
 *       window BY CONSTRUCTION, so the accessor's only failure modes
 *       (a NULL or uninitialized view, a non-storage target) are
 *       unreachable on a live machine and a NULL view is checked for
 *       explicitly instead of fetching;
 *     - the modulo boundary is masked addition.
 *   NO new failure mode reaches the real-work path, and the rule above
 *   is therefore intact rather than merely respected.
 *
 *   R0411 (ADR-0027 Decisions 3/4/5) adds THE COPPER STAGE, after the
 *   fetch engine and for a stated reason: display DMA outranks the
 *   Copper (F-AG1), and the Copper's slot test READS the claim the
 *   engine has just recorded, so the engine must have decided this
 *   colour clock first. The ORDERING CONTRACT that falls out of it is
 *   named rather than discovered: a Copper MOVE to a fetch register at
 *   colour clock N is first seen by the engine at N+1.
 *
 *   Infallibility holds unchanged, and for the same three reasons: the
 *   gate and the comparison are arithmetic on this struct's own fields
 *   and the clock's; the fetch is ONE am_memory_storage_read16 on a
 *   pointer masked to bits 18:1, on a view checked for NULL; and the
 *   MOVE's dispatch reaches am_chipset_custom_write, whose failure mode
 *   is a bad select and which is handed one the decode table produced.
 *   A Copper MOVE into INTREQ runs that function's existing derivation
 *   tail - a new CALLER of ADR-0023 Decision 3's second derivation
 *   point, not a third point.
 *
 *   R0412 (ADR-0028 Decisions 2 and 4) adds THE EIGHT SPRITE CHANNELS,
 *   LAST, and the ordering is a CONSTRAINT in one direction and FREE in
 *   the other (Manifest Sec 16.4, both facts stated):
 *     - AFTER bpl_tick, necessarily: display DMA takes precedence over
 *       sprite DMA (F-BP12), and the channels read the `bpl_claimed`
 *       the fetch engine has just recorded for THIS colour clock. Run
 *       the other way round they would consult last clock's answer.
 *     - RELATIVE TO cop_tick, free: the Copper acts only on EVEN
 *       colour clocks (F-CP11) and a sprite channel only on the sixteen
 *       ODD positions of $15-$33, so within one colour clock at most
 *       one of them can act at all. Placed after it because that is
 *       where the last-added engine goes, not because it must be.
 *   Infallibility holds on the same three arguments as its two
 *   predecessors: the gate, the slot arithmetic and the beam
 *   comparisons are arithmetic on this struct's own fields and the
 *   clock's; the fetch is ONE am_memory_storage_read16 on a pointer
 *   masked to bits 18:1, on a view checked for NULL; and a fetched word
 *   is delivered through am_chipset_custom_write with a select this
 *   file composes, whose only failure mode is a select it cannot
 *   produce.
 *
 *   R0413 (ADR-0029 Decisions 3 and 7) adds THE FOUR AUDIO CHANNELS,
 *   and it is the FIRST STAGE THAT DOES NOT GO LAST. Manifest Sec 16.4
 *   asks for both halves of the ordering; here one half is a genuine
 *   constraint and the other is genuinely free:
 *
 *     BEFORE THE CIA/VERTB DERIVE BLOCK IS A CONSTRAINT, and it is the
 *     whole of ADR-0029 D7. The audio channels are the first source
 *     that both WRITES and READS the interrupt latch. Writing: an
 *     AUDxIR raised at colour clock N must enter the SAME colour
 *     clock's derived IPL, so aud_tick has to run while `changed` is
 *     still open - which keeps ADR-0023 Decision 3's "exactly two
 *     derivation points" TRUE AND UNAMENDED, because audio feeds the
 *     first point instead of adding a third. Reading: AUDxIP is the
 *     live INTREQ bit at aud_tick's own point, so a Copper MOVE into
 *     INTREQ (which lands later in the colour clock, through the write
 *     path after cop_tick) or a CPU write is first seen by the machine
 *     at N+1 - the same N+1 shape the sprite and Copper register
 *     contracts already have, and it applies to every audio register
 *     too.
 *
 *     RELATIVE TO THE CIA STREAMS AND THE VERTB LATCH IT IS FREE: the
 *     channels touch INTREQ bits 7-10 only, and the CIA edges touch
 *     bits 3 and 13 and the frame wrap bit 5 - disjoint bits, disjoint
 *     state, and audio reads no CIA field. Placed after them because
 *     that keeps the frame-wrap block whole, not because it must be.
 *
 *   It needs no `bpl_claimed`, and that absence is D6 rather than an
 *   oversight: the audio slots are the four ODD positions $0D-$13,
 *   which the 68000 and the Copper never had (F-6/F-CP11) and which sit
 *   structurally below any DDF program's first fetch cell ($13 < $18 -
 *   R0414's clamp invariant), so no bitplane claim can ever reach them
 *   and running before bpl_tick disturbs nothing.
 *
 *   Infallibility holds on the same three arguments as its three
 *   predecessors: the arcs, the counters and the slot arithmetic are
 *   arithmetic on this struct's own fields and the clock's; the fetch
 *   is ONE am_memory_storage_read16 on a pointer masked to
 *   AM_CHIPSET_BPL_PT_MASK, on a view already tested for NULL (a NULL
 *   view leaves the request PENDING rather than inventing a word); and
 *   the delivery is am_chipset_custom_write on a select this file
 *   composes.
 *
 * `timing` is the clock the machine has just arrived at, const because
 * a participant reads machine time and never advances it (ADR-0013
 * Decision 3(d): initiation is not ownership). R0406 reads it; it must
 * therefore be non-NULL, where R0352 accepted anything and looked at
 * nothing.
 *
 * `storage` IS THE RELEASE'S ARCHITECTURAL CENTRE (ADR-0026 D4), and
 * three properties of it are decisions rather than convenience:
 *
 *   IT IS THREADED, NEVER STORED. A back-pointer in am_chipset_t would
 *   break nine test files' cross-instance memcmp by construction
 *   (ADR-0022 D2's standing constraint), and a stored wire would
 *   re-create the Memory -> Bus -> Chipset -> Memory cycle ADR-0015's
 *   structural rules ban. Threaded, the chain FORMS on every fetch and
 *   TERMINATES, because the untimed storage sextet cannot re-enter the
 *   bus - which is precisely what ADR-0015 Decision 3 / Alternative A3
 *   built that sextet for ("DMA participants" consuming no bus slot and
 *   no machine time of their own: the slot IS the time, and the grid
 *   already charges it).
 *
 *   IT IS NO LONGER CONST (R0416, ADR-0031 Decision 9 - Francesco's
 *   option (A), in writing, 2026-08-28). R0410 shipped this paragraph
 *   as "IT IS CONST. The fetch reads and never writes", and that was
 *   true of every participant this model had: bitplanes, the Copper,
 *   the sprites and the audio channels all READ chip RAM. The disk
 *   controller is the model's FIRST MEMORY-WRITING DMA CHANNEL, so the
 *   type had to give way. What replaces it is not a weaker claim but a
 *   differently-held one:
 *
 *     THE STORAGE IS STILL WRITTEN BY EXACTLY ONE PARTICIPANT, and it
 *     is now held BY DISCIPLINE rather than by the type system.
 *     am_memory_storage_write* is permitted in am_chipset.c and nowhere
 *     else in src/machine/, and tests/check_bus_discipline.sh's FOURTH
 *     check is what makes that a guard rather than a promise (M-12,
 *     built not stated). ADR-0026 D4, ADR-0015 D2 obligation (b) and
 *     ADR-0022's Consequences restatement are amended in place to say
 *     so; the residual is numbered, owned by the milestone release
 *     flow, and its trigger is a SECOND storage-writing participant -
 *     the blitter - which re-argues D9 rather than inheriting it.
 *
 *     RE-ENTRANCY IS STILL SAFE BY ARGUMENT, and the argument is now
 *     the WRITER's (M-13). am_memory_storage_write16 decodes through
 *     resolve_cycle, which is bus-blind, chipset-blind and
 *     overlay-blind (ADR-0016 U10) - WHICH IS WHY it cannot re-enter:
 *     there is no chipset dispatch, no derivation and no CIA on that
 *     path. Its only participant caller is the disk engine, the
 *     pointer it writes through is masked to AM_CHIPSET_BPL_PT_MASK
 *     and therefore resolves inside the 512 KB chip window infallibly,
 *     and ADR-0015 D2's ordering means a nested access can never
 *     observe a partial accessor. The read side's argument is
 *     unchanged and still holds for the other four engines, which
 *     still take a const view of their own.
 *
 *     THE NEW VISIBILITY IS DECLARED RATHER THAN DISCOVERED (M-13's
 *     second half): am_memory_read16 runs its bus cycle BEFORE
 *     path_word_read, so a disk word written during that cycle IS
 *     VISIBLE to the outer CPU access of the same address. That was
 *     impossible while the view was const. It is defensible - on
 *     hardware the DMA slot precedes the granted cycle - and it is
 *     stated here so nobody has to find it.
 *
 *   THE COST, stated once: FOURTEEN SIGNATURES lose their const
 *   (ADR-0031 D9 enumerates them) across four translation units and
 *   four public headers, and R0103's conclusion - "am_cpu_reset,
 *   resolve_conditional_branch, and resolve_dbcc correctly remain
 *   const am_memory_t * - they genuinely only read Memory" - is
 *   RETIRED BY NAME, because after D9 those paths can, through
 *   arbitration, cause a DMA write to chip RAM.
 *
 *   IT MAY BE NULL, and then NOTHING IS FETCHED - the bench posture, a
 *   chipset ticking with no machine around it, which is what several
 *   existing suites do. Stated rather than left to a crash. R0411 gives
 *   the view a SECOND reader on identical terms: a NULL-storage Copper
 *   fetches nothing AND CLAIMS NOTHING, so bench CPU timing is exactly
 *   what it was before the Copper existed.
 *
 * The fetch is also OVERLAY-BLIND, and correctly so: the storage sextet
 * never consults OVL (ADR-0016 U10), and the overlay is a
 * PROCESSOR-address-space decode property. Agnus fetches physical chip
 * RAM, whatever the 68000 currently sees at $000000.
 *
 * Params: chipset - must be initialized. timing - the machine's clock,
 *         non-NULL, already advanced to the CCK being announced.
 *         storage - the chip-storage view the engines reach through
 *         (R0416: four of them read it, the disk engine also WRITES
 *         it), or NULL for the bench posture.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing,
                            struct am_memory *storage);

#endif /* AMINDS_AM_CHIPSET_H */
