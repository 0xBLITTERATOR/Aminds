/*
 * am_bus.h
 *
 * The Machine Bus: the subsystem ADR-0004/ADR-0005 deferred and
 * ADR-0013 designed. R0352 - Machine Timing: The Timed Bus Path makes
 * it real (ADR-0015, Decision 1).
 *
 * am_bus_t owns exactly three things, and nothing else:
 *
 *   1. the ARBITRATION POLICY - which colour clock a pending CPU access
 *      may be granted at;
 *   2. the PER-CCK CATCH-UP LOOP - the fixed order in which the machine
 *      enters each colour clock;
 *   3. the CPU's TIME-DEBT BOOKKEEPING - how many word bus cycles have
 *      been granted since the last instruction boundary, and whether
 *      the most recent grant's own colour clocks have been paid.
 *
 * It owns no memory, no CPU state and no chipset state (Manifest
 * Sec 15.6, one owner per state element).
 *
 * WHAT A GRANT COSTS. The 68000 clock is exactly 2 x CCK (ADR-0013
 * Decision 1), and one 16-bit bus cycle is four 68000 clock periods
 * (research finding F-9) - so one granted word bus cycle is exactly
 * 2 CCK. A denial costs exactly one CCK. R0408 (ADR-0024) adds the one
 * exception, and it is a class rather than a special case: an ESYNC
 * cycle - a CIA-window access - costs 5..9 CCK by the E phase it starts
 * at, because the peripheral cycle it models ends where E does. See
 * am_bus_access_class_t below for the whole of it.
 *
 * WHEN A GRANT IS POSSIBLE. A slot is CPU-eligible if and only if
 * `hpos` is EVEN. ONE EXCEPTION since R0496 (ADR-0036 A2, C-BL22): an ODD
 * slot the blitter RELEASED under the nasty-off rule is CPU-eligible for
 * that colour clock (am_chipset_blitter_released; cpu_slot_is_eligible
 * is the only site that tests it); every other odd slot is the grid's.
 * That parity is read from the STRUCTURE of the Amiga
 * Hardware Reference Manual's Figure 6-9 - every fixed DMA channel sits
 * on an odd position, leaving the alternate slots to the 68000 - and
 * deliberately not from the chapters' inconsistent slot labels (finding
 * F-13, discipline). It is a property of `hpos`, never of `cck`,
 * because line lengths are odd: absolute-CCK parity flips every line
 * while the slot grid does not. Hypothesis H-3 (the one-CCK wait a
 * mis-phased access pays) is unchanged and still a hypothesis.
 *
 * THE PER-CCK ORDER, and no other (ADR-0015 Decision 4, AMENDED BY
 * ADR-0040 D3 at R0431 - the step (0) below is the amendment):
 *   (0) the bus publishes BPLCON0's LACE to the master clock, on a
 *       change (R0431: the clock's first input from a participant - one
 *       bit, consulted by the clock only at the field wrap);
 *   (1) Timing - am_timing_tick advances cck/hpos/vpos/frame, and since
 *       R0431 the two flops that carry the field and line lengths;
 *   (2) every clocked participant, in the AHRM's historical priority
 *       order (F-6: fixed DMA channels, Copper, blitter) - today the
 *       single no-op hook am_chipset_tick, present so the order is
 *       STRUCTURAL CODE rather than a comment;
 *   (3) the CPU's pending access is tested against the slot.
 * A pending access is tested FIRST against the CCK the machine is
 * already at - its start CCK - whose participants' state is current by
 * construction, established either by the tick that arrived there or,
 * at the origin, by reset itself. Step (0) does not weaken that
 * convention: nothing observes the machine between (0) and (1), and the
 * register value it reads was final at the end of the previous colour
 * clock, because every writer - the CPU's granted access, or a Copper
 * MOVE inside the previous am_chipset_tick - ran before this entry.
 *
 * STRUCTURAL RULES (ADR-0015 Decision 1, adopted from Alternative E3 as
 * decision text - they are what makes the Memory -> Bus -> Chipset ->
 * Memory call cycle TERMINATE):
 *   - this header includes NOTHING of Memory or Chipset; the two wiring
 *     targets are forward declarations only;
 *   - the untimed storage path (am_memory_storage_*) NEVER consults the
 *     bus;
 *   - all wiring is performed by am_machine_init, and by nothing else.
 *
 * THAT FIRST SENTENCE USED TO SAY "BREAKS", AND R0410 AMENDS IT
 * (ADR-0026's Amends record, a Manifest Sec 24.2 controlled
 * redefinition). Until this release the cycle could not form at all,
 * because no chipset participant had any reason to reach storage. The
 * bitplane fetch engine gives it one: the chain now FORMS on every
 * fetch - Memory's accessor calls the bus, the bus ticks the chipset,
 * the chipset reads storage - and it is safe because the third edge
 * lands in the UNTIMED sextet, which cannot re-enter the bus. So the
 * property is termination, not impossibility, and the difference is
 * worth the two words: an impossible cycle needs no guard, a
 * terminating one does. Its guard is the THIRD CHECK in
 * tests/check_bus_discipline.sh, added by this release for exactly this
 * reason - the participant translation units may call
 * am_memory_storage_* and nothing else.
 *
 * THE TYPE-LEVEL half of the old claim is untouched and still true: no
 * header includes another's, and am_chipset.h forward-declares
 * `struct am_memory` rather than including am_memory.h.
 *
 * Per releases/R0001_Project_Foundation/specs/coding_standard.md, no
 * dynamic allocation is used: the caller owns am_bus_t's storage and
 * passes a pointer to every function here.
 *
 * Full reasoning: docs/adr/0015-timed-bus-path.md and
 * releases/R0352_Machine_Timing_Timed_Bus_Path/specs/timed_bus_path_semantics.md.
 */
#ifndef AMINDS_AM_BUS_H
#define AMINDS_AM_BUS_H

#include <stdint.h>
#include "aminds/am_status.h"
#ifdef AM_CORES
#include "aminds/am_cores.h"   /* R0541 (ADR-0080): am_cores_t, the stall record */
#endif

/*
 * Forward declarations ONLY. am_bus.h must not depend on the TYPE
 * content of Timing or Chipset - see the structural rules above.
 * am_timing_t is a typedef for struct am_timing, and am_chipset_t for
 * struct am_chipset, so a caller holding either typedef can pass it
 * here without a cast.
 */
struct am_timing;
struct am_chipset;
/*
 * R0436 (ADR-0044 D1/D2): the HAL display sink. FORWARD-DECLARED for the
 * same reason Timing and Chipset are above - am_bus.h carries only the
 * POINTER (the optional hook field below and the attach signature), never
 * the type content. am_display_sink is defined in its own pure type
 * header (am_display_sink.h), which pulls in am_chipset.h for
 * am_display_line_t; forward-declaring it here keeps that dependency in
 * am_bus.c, where the hook is actually dereferenced, and leaves this
 * header's strict no-type-content discipline (§16.2/§16.3) intact.
 */
struct am_display_sink;
/*
 * R0438 (ADR-0046 D1/D2): the HAL audio sink. FORWARD-DECLARED for the
 * same reason the display sink above is - am_bus.h carries only the
 * POINTER (the optional hook field below and the attach signature), never
 * the type content. am_audio_sink is defined in its own pure type header
 * (am_audio_sink.h), which needs nothing but <stdint.h>; forward-declaring
 * it here keeps even that dependency in am_bus.c, where the hook is
 * actually dereferenced, and leaves this header's strict no-type-content
 * discipline (§16.2/§16.3) intact.
 */
struct am_audio_sink;
/*
 * R0410 (ADR-0026 Decision 4): the chip-storage view every entry point
 * below now threads down to am_chipset_tick's engines. A forward
 * declaration for the same reason the two above are: the bus does not
 * depend on Memory's TYPE CONTENT, it only carries the pointer through.
 *
 * R0416 (ADR-0031 Decision 9) DROPS THE `const` from all four of them,
 * and nothing else about the threading changes. R0410 could type the
 * view read-only because every participant then existing only READ chip
 * RAM; the disk controller is the model's first memory-WRITING DMA
 * channel, so the type had to go. The bus still consults nothing, still
 * stores nothing, and still owns no memory - it carries a pointer that
 * is now writable by the one participant licensed to write through it
 * (am_chipset.c, guarded by tests/check_bus_discipline.sh's FOURTH
 * check). Four of the FOURTEEN signatures ADR-0031 D9 enumerates are
 * here.
 *
 * NOTE, so Gate 3 does not "fix" it into inconsistency:
 * am_bus_trace_attach already has a function-scoped parameter named
 * `storage` - the trace record array. Parameter names are
 * function-scoped, so the two are homonyms and not a collision; each is
 * named for what it is at its own call site.
 */
struct am_memory;

/*
 * The width of one bus cycle. The MC68000's data bus is 16 bits wide,
 * so a cycle transfers a byte or a word and never more: a 32-bit access
 * is TWO cycles (ADR-0013 Decision 3(a)).
 *
 * The arbiter ignores the width today - every CPU cycle costs the same
 * 2 CCK. It is carried because byte-versus-word is NOT recoverable from
 * the address, and dropping it would orphan ADR-0013 Decision 6's
 * bus-cycle vocabulary (time, address, direction, size) that the
 * eventual trace hook (Manifest Sec 23.2) and region model (F-8) both
 * need.
 */
typedef enum am_bus_width {
    AM_BUS_WIDTH_BYTE = 0,
    AM_BUS_WIDTH_WORD = 1
} am_bus_width_t;

/*
 * The access class of one bus cycle (R0356, ADR-0016 Decision 3; the
 * third class is R0408, ADR-0024 Decision 1) - the region model F-8
 * promised:
 *
 *   - ARBITRATED: the cycle contends for the CPU's even slot (H-3; or
 *     the one odd slot a nasty-off blitter released - C-BL22, R0496)
 *     exactly as R0352 built it, and costs its two CCK once granted.
 *     Chip RAM, slow RAM, and the custom-register window by inference
 *     H-M7.
 *   - UNCONDITIONED: no slot-eligibility test - the grant is
 *     immediate, and the cycle still costs its two CCK. ROM (H-4's
 *     convention), every placeholder device, and unmapped space.
 *   - ESYNC: the cycle synchronizes to the 68000's E clock, and its
 *     DURATION is therefore a function of the E phase it starts at,
 *     not a constant. The two CIA windows - and, since R0451 (ADR-0024
 *     A1), the autovectored interrupt acknowledge: one CPU-space word
 *     read, VPA-terminated like a CIA access, issued by
 *     am_memory_iack_cycle outside the window table (its class is fixed
 *     by the cycle's termination, not by an address window). Nothing
 *     else.
 *
 * WHAT ESYNC IS (ADR-0024 Decisions 1, 2 and 4). A CIA-window access is
 * a VPA peripheral cycle: the processor asserts VPA, waits for the E
 * clock, and "the cycle length is entirely dependent on the
 * relationship of the assertion of VPA to the E clock" (M68000 User's
 * Manual Appendix B, finding F-ES3). The cycle completes at the next
 * E-period ANCHOR, so its duration in CCK is
 *
 *     AM_TIMING_E_PERIOD_CCK
 *       + ((AM_TIMING_E_PERIOD_CCK - (cck % AM_TIMING_E_PERIOD_CCK))
 *          % AM_TIMING_E_PERIOD_CCK)
 *
 * = 5, 9, 8, 7 or 6 CCK by start phase = 10, 18, 16, 14 or 12 68000
 * clocks. The best case, 10 clocks, is printed twice (Figure 10-6's 20
 * half-states, F-ES1; Figure B-4's axis, F-ES4). Hardware's worst case
 * is 19 clocks, printed in Figure B-5 (F-ES5); the model's reachable
 * worst is 18, and the missing clock is convention CC-11 - machine time
 * is quantised to CCK = 2 clocks by ADR-0013 Decision 1, so every bus
 * cycle starts on the even clock grid and only 5 of E's 10 clock phases
 * exist. CC-11 fixes E's edges on that grid, which makes those five
 * durations EXACT realizations of one physical alignment rather than
 * approximations of both. It is permanent, and that is its strength:
 * Sec 3.7's ring counter "may come up in any state" at every power-on,
 * so no historical software can depend on any particular phase.
 *
 * AND WHERE ITS TRANSFER HAPPENS: at the anchor, i.e. at the END of the
 * cycle. An ESYNC cycle elapses its WHOLE duration before
 * am_bus_cpu_cycle returns, leaving cycle_cck_debt at 0, so the
 * caller's transfer lands where the hardware's does - "the data is
 * latched as E goes low internally" (F-ES2). A CIA read therefore
 * returns the value as of the cycle's end, and a write takes effect
 * there.
 *
 * WHAT THE CLASS DOES NOT CHANGE (U5/C4): the grant's accounting.
 * Every class increments cpu_word_cycles, because the instruction
 * boundary's remainder charge is published_n/2 - 2*cpu_word_cycles over
 * GRANTED word cycles, not arbitrated ones - a class that did not count
 * would charge its own CCK and then the full remainder again, doubling
 * the cost of every ROM-resident instruction. That is also what keeps
 * an ESYNC cycle's extra time composing ON TOP of a documented total
 * and never inside it: `granted_cck` at the boundary stays the NOMINAL
 * 2 CCK per granted cycle, so an instruction costs its documented n
 * plus (duration - 2) of E wait.
 *
 * ADR-0016 Decision 3's original invariant - "what the class changes is
 * only whether the eligibility loop runs; the debt, the transfer and
 * the accounting are identical" - is REDEFINED here under Manifest
 * Sec 24.2, in the controlled shape ADR-0016 Decision 2 itself used: it
 * holds for THE TWO ORIGINAL CLASSES, and ESYNC derives its debt from
 * the master clock's E phase and settles it before the transfer. The
 * accounting clause survives for all three.
 */
typedef enum am_bus_access_class {
    AM_BUS_ACCESS_ARBITRATED = 0,
    AM_BUS_ACCESS_UNCONDITIONED = 1,
    AM_BUS_ACCESS_ESYNC = 2
} am_bus_access_class_t;

/*
 * THE BUS TRACE INSTRUMENT (R0396).
 *
 * A per-cycle record of what the bus actually did, so that hypotheses
 * H-2, H-3, H-6 and H-7 (R0563, ADR-0023 A2: H-7 now covers chipset-event
 * level changes only; register-write changes are sampled per CC-41 at the
 * request CCK of the last bus cycle, cpu_req_cck below) - every one of which reads "event-accurate
 * until bus-trace evidence exists" - can eventually be settled by
 * evidence instead of convention, and so that a run can be compared
 * against a reference trace cycle by cycle. (R0451, ADR-0024 A1: H-6 is
 * REPAID by modelling - the entry performs the E-synchronized
 * acknowledge - and what trace evidence must now settle in its place is
 * convention C-IA1, the acknowledge's placement, with HYP-VPA1. The
 * acknowledge's record is identified by the pair (address $FFFFFx,
 * class ESYNC), A1.2.8.)
 *
 * THREE PROPERTIES IT MUST HAVE, and each shapes the design:
 *
 * 1. OFF BY DEFAULT. am_bus_init leaves the hook NULL. Nothing traces
 *    unless a caller attaches storage.
 * 2. ZERO COST WHEN OFF. One NULL test on the grant path, which
 *    predicts perfectly after the first execution - the same shape
 *    ADR-0018's index-built check uses, measured there as below this
 *    host's timer resolution. No trace-specific work is done, and no
 *    branch is added inside the denial loop.
 * 3. NO ALLOCATION. Storage is the caller's, passed in at attach time,
 *    exactly as this project requires everywhere else.
 *
 * WHY WAITS ARE RECORDED PER GRANT rather than one record per denied
 * CCK: the denial count IS what H-3 is a hypothesis about ("how long is
 * the wait when mis-phased?"). Recording it against the grant that
 * suffered it answers that question directly and keeps the trace one
 * record per bus cycle, which is the unit a reference trace speaks in.
 *
 * WHY INSTRUCTION BOUNDARIES ARE IN THE STREAM: without them a
 * divergence report can say "the 400th cycle differs" but not which
 * instruction contained it, and locating a divergence is the entire
 * purpose of a comparison mode.
 */
typedef enum am_bus_trace_kind {
    AM_BUS_TRACE_CYCLE = 0,     /* one granted CPU bus cycle */
    AM_BUS_TRACE_BOUNDARY = 1   /* an instruction boundary settled */
} am_bus_trace_kind_t;

/*
 * EXACTLY 24 BYTES, laid out with no implicit padding. Two traces can
 * therefore be compared byte-for-byte and the result means something -
 * the same byte-wise determinism ADR-0014 Decision 1 required of the
 * timing struct. A test asserts the size, and that the comparison can
 * see every field the record carries.
 *
 * R0410 (ADR-0026 Decision 3, declared in that ADR's Amends record)
 * CONSUMES THE RESERVED HALF ENTIRELY. R0408's split left exactly one
 * uint16_t of reserve, and `steal_wait` takes all of it - so the record
 * still does not grow, and the byte-comparison contract is untouched.
 * There is no reserve left: the next field this record needs is a
 * decision about its size, which is the honest place for that decision
 * to be made rather than a slot quietly waiting to be used up.
 * `test_bus_trace.c`'s `r.reserved` assertion changes with it - the one
 * test-SEMANTICS change of this release, named in the ADR.
 *
 * R0408 (ADR-0024, re-attempt condition 4) SPLIT the old 32-bit
 * reserved word into `e_wait` and a 16-bit reserved half, and the three
 * contracts that shaped it are architectural, not incidental:
 *
 *   (i)  `waits` is NOT overloaded. It is hypothesis H-3's observable -
 *        "how long is the wait when mis-phased?" - and the instrument
 *        R0396 built to settle H-3 would have been destroyed by making
 *        it mean two different waits at once. E time gets a SIBLING
 *        field.
 *   (ii) The record stays exactly 24 bytes. The sibling comes OUT of
 *        the reserved word rather than growing the struct, so the
 *        byte-comparison determinism contract is untouched.
 *   (iii)`cck` keeps its documented meaning - machine time AT THE
 *        TRANSFER. Under ADR-0024 Decision 4 an ESYNC cycle transfers
 *        at its anchor, so am_bus.c writes the record AFTER the wait.
 *        That is also why e_wait carries the FULL duration rather than
 *        the excess over a nominal cycle: `cck - e_wait` recovers the
 *        instant the cycle STARTED, which is otherwise unrecoverable,
 *        and the excess that composes on top of a documented total is
 *        the derived quantity (e_wait - 2), not the primitive one.
 */
typedef struct am_bus_trace_record {
    uint64_t cck;          /* machine time AT the transfer */
    uint32_t address;      /* CYCLE: the access address. BOUNDARY: 0 */
    uint16_t waits;        /* CYCLE: CCK spent denied before the grant */
    uint16_t published_n;  /* BOUNDARY: the instruction's published n */
    uint8_t  kind;         /* am_bus_trace_kind_t */
    uint8_t  is_write;     /* CYCLE only */
    uint8_t  width;        /* CYCLE only: am_bus_width_t */
    uint8_t  cls;          /* CYCLE only: am_bus_access_class_t */
    uint16_t e_wait;       /* CYCLE: an ESYNC cycle's FULL duration in CCK
                            * (5..9); 0 for every other class and for
                            * boundary records (R0408) */
    /*
     * R0410: CCK this cycle spent denied because AGNUS held the slot -
     * an even slot the CPU was entitled to by parity and did not get.
     *
     * A SIBLING FIELD, NOT AN OVERLOAD, for exactly the reason R0408
     * gave `e_wait` one: `waits` is hypothesis H-3's observable - "how
     * long is the wait when mis-phased?" - and an instrument that
     * counted two different waits in one field could no longer settle
     * H-3 at all. The two are disjoint by construction: a denial is
     * counted here if the slot was CPU-eligible by parity, and in
     * `waits` if it was not.
     *
     * H-2 and H-3 acquire their first real competitor with this field:
     * before R0410 nothing but phase could ever deny the 68000 a slot.
     *
     * R0411 (ADR-0027's Amends record) WIDENS THIS FIELD'S DEFINITION
     * and changes nothing else: it now counts a CPU-eligible slot taken
     * by ANY Agnus DMA claimant - a bitplane cell, or the Copper, which
     * shares the same even class and outranks the 68000 in it (F-CP8).
     * The discrimination the field exists for is untouched, because it
     * was never bitplane-versus-something: it is THEFT versus MIS-PHASE,
     * and both claimants are theft. PER-THIEF ATTRIBUTION IS DEFERRED,
     * named here rather than left as an omission: the record is exactly
     * 24 bytes with no reserve left, so a second counter is a decision
     * about the record's size, to be taken when evidence needs it.
     */
    uint16_t steal_wait;   /* CYCLE: CCK spent denied by an Agnus DMA claimant */
} am_bus_trace_record_t;

typedef struct am_bus_trace {
    am_bus_trace_record_t *records; /* CALLER-OWNED. Never allocated here. */
    uint32_t capacity;
    uint32_t count;
    /*
     * Events that did not fit. R0387's rule, applied to a new
     * instrument on the day it is built rather than years later: an
     * instrument that drops a record silently makes every count taken
     * from it wrong, so the drop is counted and every reader of this
     * struct can see it.
     */
    uint32_t dropped;
} am_bus_trace_t;

typedef struct am_bus {
    int initialized;

    /*
     * Wiring: IDENTITY, NOT STATE (ADR-0015 Decision 8). Set once by
     * am_machine_init and never written again - not by reset, not by
     * any step. Two machines at different addresses necessarily hold
     * different values here, which is exactly why cross-instance
     * whole-struct comparisons of am_machine_t are replaced by a
     * state-equality helper that excludes these two fields and asserts
     * their topology separately.
     */
    struct am_timing  *timing;
    struct am_chipset *chipset;

    /*
     * Word bus cycles granted to the CPU since the last instruction
     * boundary. Single owner (ADR-0013 obligation (g)); its only
     * consumer is the boundary charge below. It is deliberately NOT
     * CPU state: the CPU publishes DOCUMENTED r/w counts, and the
     * number of cycles actually granted is a bus quantity, so the one
     * quantity keeps one owner (Manifest Sec 15.6).
     */
    uint16_t cpu_word_cycles;

    /*
     * The colour clocks the most recent grant still owes. 0 or 2 for an
     * ARBITRATED or UNCONDITIONED cycle; ALWAYS 0 once an ESYNC cycle
     * has returned, and transiently 5..9 while one is being paid.
     *
     * ADR-0015 Decision 4 says a granted word cycle "performs its
     * transfer at the grant CCK and then elapses two CCK". For the two
     * original classes this field is the DEFERRED-ELAPSE form of
     * exactly that: the transfer happens at the grant, and the two CCK
     * are consumed the moment before anything could observe the machine
     * again - the next eligibility test, an idle elapse, or the
     * instruction boundary. Paying them lazily rather than eagerly is
     * what leaves the machine sitting ON the grant slot while its own
     * transfer is performed by the caller, which is what "at the grant
     * CCK" means. For those two classes the observable trace is
     * identical either way, and Decision 4's worked reset example is
     * the binding check on that claim - a check ADR-0024 does not
     * disturb, because reset fetches ROM and ROM is UNCONDITIONED.
     *
     * R0408 REDEFINES BOTH OF THOSE CLAUSES FOR ESYNC CYCLES, under
     * Manifest Sec 24.2 and named in ADR-0024's Amends record as a
     * controlled redefinition of ADR-0015 Decision 4. An ESYNC cycle
     * sets its whole duration as debt and settles it INSIDE
     * am_bus_cpu_cycle, before returning - so the caller's transfer
     * lands at the anchor, and no residue is left for a later settle to
     * pay. And the observable trace is NOT identical either way there:
     * moving the elapse from after the transfer to before it is
     * precisely what makes a CIA read return the post-tick value
     * (ADR-0024 Decision 4; the acceptance suite asserts the
     * difference). This is an obligation revision 2 CREATED with its
     * own fidelity fix, not one it inherited.
     */
    uint8_t cycle_cck_debt;

    /*
     * R0353: the interrupt level the machine's boundary poll saw at the
     * PREVIOUS step (ADR-0015 Decision 10). 0 at init and at reset.
     *
     * OWNER: the bus. ADR-0012 deliberately took no position on where a
     * "previously presented level" belongs - "that Release should decide
     * whether it belongs on am_cpu_t or on the sampler" - and ADR-0015
     * Decision 10 closes it: THE SAMPLER IS THE MACHINE'S, SO THE
     * HISTORY IS TOO. It is not CPU state, because the CPU never sees
     * it; real hardware's IPL2-IPL0 pins carry a level, and remembering
     * what the level was is a property of whatever samples them.
     *
     * SOLE CONSUMER: level-7 EDGE detection. Real hardware generates a
     * level 7 interrupt "each time the interrupt request level changes
     * from some lower level to level 7" (M68000 User's Manual
     * Sec 6.3.2) - a TRANSITION, so a held 7 must not retrigger. Levels
     * 1-6 are level-sensitive and are gated by the CPU's own mask
     * alone, which is why nothing else reads this field.
     *
     * WRITER: am_machine_step, once per step, with the level it just
     * sampled - whether or not that level was presented to the CPU and
     * whether or not the CPU took it. The history records what was
     * PRESENTED ON THE PINS, never what was acknowledged.
     */
    uint8_t prev_ipl;
    /*
     * R0407: the EXPANSION CONNECTOR's raw drive of IPL2-IPL0
     * (ADR-0023 Decision 4). 0-7, and 0 - no line pulled - at init and
     * at reset.
     *
     * OWNER: the bus, and the reason is a source rather than a
     * preference. RKM node0305 says the connector's interrupt "does not
     * pass through the 4703 interrupt controller circuitry": it is a
     * SECOND DRIVER of the same three wires, not chipset state, so
     * Sec 15.6 gives the chipset no claim to it and am_chipset_ipl must
     * not report a level the chipset is not presenting. The bus already
     * owns the wires' sampling history in `prev_ipl`, which is why the
     * drive lives beside it.
     *
     * SOLE CONSUMER: am_machine_step's boundary poll, which composes
     * `chipset level | external_ipl` - CONVENTION CC-9, the bitwise OR
     * of two 3-bit encodings, applied AT THE READ POINT and at no
     * derivation point, so a level written between two steps is seen by
     * the very next poll.
     *
     * TWO DISCLOSED CONSEQUENCES (Sec 24.3), recorded where the field
     * is, so that whoever gives it a real driver meets them. (i) OR
     * makes level 7 - the unmaskable exception - SYNTHESISABLE from two
     * sub-7, individually maskable drivers: Paula 3 with connector 4
     * composes to 7 and takes the NMI. A Zorro card or a debug fixture
     * could therefore manufacture NMIs that violate DISABLE critical
     * sections, which is exactly node0305's own warning. (ii) A
     * connector level held at 7 forces the wires to 7 regardless of
     * Paula and, after the first NMI entry, the level-7 edge rule
     * presents nothing further - so Paula's pending levels are masked
     * while the hold lasts. That is the faithful behaviour of holding
     * all three lines low.
     *
     * PREMISE HONESTY: the wired composition of Paula's own output stage
     * with the connector's is UNSOURCED - node0152's open-drain
     * statement is about the 8520's /IRQ pin, not Paula's outputs -
     * which is precisely why CC-9 is a numbered convention and not an
     * inference. Discharge: A500 schematics or connector drive
     * documentation.
     *
     * NO DRIVER EXISTS YET. Until one does this is deterministic
     * INTERFACE STATE that tests drive directly, which is what the R0353
     * boundary-poll suites migrated onto when `ipl` became Paula's.
     */
    uint8_t external_ipl;
    /*
     * R0563 (ADR-0023 Amendment A2, D-A2.2; ADR-0015 D10 AMENDED IN PLACE)
     * - THE 68000's SAMPLE POINT. Figure 5-11 (MC68000 User's Manual
     * p.5-10) samples IPL2-IPL0 in the instruction's LAST BUS CYCLE.
     *
     *   cpu_req_cck  the REQUEST CCK of the CPU's last bus cycle: the CCK
     *                at which the access first asks for the bus, written by
     *                am_bus_cpu_cycle after settle_debt and BEFORE any slot
     *                wait (the sample ignores wait states: R-IPL-REQPOINT).
     *   cpu_req_end  the CCK at which the last EXECUTED step ended, written
     *                by am_machine_step after am_bus_instruction_boundary.
     *
     * The poll samples at cpu_req_cck only if timing.cck still equals
     * cpu_req_end; otherwise (a stopped CPU, the first step after a reset,
     * a caller that moved the clock between steps) it samples at its own
     * CCK. Nothing may advance timing.cck between a step's end stamp and the
     * next poll inside am_machine_step (G2 N-4). am_bus_reset zeroes both;
     * am_bus_init's memset covers them. Hashed in the barrier's group 1.
     */
    uint64_t cpu_req_cck;
    uint64_t cpu_req_end;
    /*
     * R0396 - the trace hook. NULL means off, which is the state
     * am_bus_init leaves it in and the state every existing test
     * therefore runs in. Identity-like in that reset does not clear it:
     * a trace attached across a reset is still attached, because a
     * reset is part of what someone tracing a boot wants to see.
     */
    am_bus_trace_t *trace;
    /*
     * R0436 (ADR-0044 D2) - the DISPLAY SINK hook, the R0396 trace hook's
     * exact shape and posture. NULL means off, which is the state
     * am_bus_init leaves it in (the same memset that NULLs `trace`), so
     * every existing host suite and the R0375 guest run bit-identically
     * with no sink attached. Identity-like across reset for the trace
     * hook's reason: a platform that has wired its framebuffer keeps it
     * wired through a machine reset.
     *
     * WHAT IT COSTS OFF-PATH: one predictable NULL compare in
     * enter_one_cck per colour clock. That is hotter than the trace
     * hook's per-bus-cycle branch and correctly so - a completed line is
     * a per-CCK event (ADR-0044 review O2) - but it touches no machine
     * state, which is what keeps off-by-default bit-identical.
     *
     * CONST: the bus only READS the callbacks and hands out `ctx`; it
     * never writes the sink. The platform owns the struct's lifetime.
     */
    const struct am_display_sink *display;
    /*
     * R0438 (ADR-0046 D2) - the AUDIO SINK hook, the display hook's exact
     * shape and posture. NULL means off, which is the state am_bus_init
     * leaves it in (the same memset that NULLs `trace` and `display`), so
     * every existing host suite and the R0375 guest run bit-identically
     * with no sink attached. Identity-like across reset for the display
     * hook's reason: a platform that has wired its audio device keeps it
     * wired through a machine reset.
     *
     * WHAT IT COSTS OFF-PATH, SINCE ADR-0045 A1 (R0498): more than the one
     * predictable NULL compare it used to be. The mix and the machine's
     * audio output stage now run on the tap's cadence WHETHER OR NOT a
     * sink is attached - an A500 carries that network whatever it is
     * plugged into, and the machine's state may not depend on who is
     * listening - and only the sink CALL is behind the NULL compare. What
     * that keeps is the property that mattered: attached and unattached
     * runs are bit-identical in machine state, now of MORE of the machine
     * than before. The cost is R0498's Gate 4 obligation to read the R-PO
     * ladder once on the board (ADR-0052's busy+output >= 1.15x).
     *
     * THE TAP IS STATELESS (ADR-0046 D2/C2). It fires on the predicate
     * `timing->cck % 64 == 0`, a property of the master clock the bus
     * already carries - NOT a tap-counter field, so the bus gains no new
     * state and an unattached run is byte-identical. K = 64 colour clocks
     * is a TIME-DOMAIN guarantee (C4): 64 CCK is shorter than the Amiga's
     * minimum output sample period (~124 CCK at the fastest AUDxPER), so
     * every distinct output sample the model produces is tapped at least
     * once. It is a point-sample of a value that may change between taps;
     * true rate-matching/resampling is the elastic release's (§A.3).
     *
     * CONST: the bus only READS the callback and hands out `ctx`; it never
     * writes the sink. The platform owns the struct's lifetime.
     */
    const struct am_audio_sink *audio;
    /*
     * R0462 (ADR-0061 D3.1) - THE DRIVE, and it is WIRING in exactly the
     * sense `timing` and `chipset` above are: am_machine_t owns the
     * am_drive_t, am_machine_init sets this pointer through
     * am_bus_drive_attach, and nothing writes it again - not
     * am_bus_reset, whose bookkeeping-only contract is unchanged.
     *
     * NULL IS THE BENCH POSTURE, not an error: a bus composed without a
     * machine has no drive, enter_one_cck's scheduled compare can never
     * match one (am_drive_next_boundary_cck answers UINT64_MAX for a NULL
     * drive), am_bus_drive_pins_event returns AM_OK, and
     * am_bus_drive_sense_bits answers with ADR-0055's ratified $38 - so
     * every existing suite behaves exactly as it did.
     *
     * WHY THE DRIVE IS NOT IN THE CHIPSET and not by value here: a
     * drive's change latch and head must survive the RESET instruction,
     * which resets the WHOLE chipset (ADR-0023 D6); and the bus is the
     * arbitration component, so a 12.8 KB device inside it would widen
     * its responsibility (§14.2, §15.6). The machine owns the device;
     * the bus holds the wire.
     */
    struct am_drive *drive;
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D4.1, D4.5-D4.7, D5.3; RATIFIED by Francesco 2026-11-24,
     * "a: sì, ratifico (Recommended)"; spec 3.3, 6, 7.2, 5.5b.3).
     *   ext[0..2] - the wires to DF1..DF3, WIRING like `drive` (ADR-0015 D8):
     *       set by am_bus_drive_attach_unit at am_machine_init_with_profile for
     *       the units the profile attaches, NULL for the others, never written
     *       again; host pointers, excluded from the barrier hash by name (the
     *       units they wire are hashed by content, ADR-0091 D7.2).
     *   drv_next - THE MERGED EARLIEST-BOUNDARY WORD. Invariant: the minimum of
     *       next_boundary_cck over the attached drives (DF0 included),
     *       UINT64_MAX with none, at every colour clock; recomputed after a
     *       match, a pins event, a reset or DRESB of the units, an attach, an
     *       insert or an eject; a recompute or a match REFUSES
     *       (AM_ERROR_NOT_INITIALIZED) an attached drive whose boundary is
     *       below the current colour clock. UINT64_MAX at am_bus_init.
     *   twosel - boundaries at which a SERVING unit was called with deliver 0
     *       (two drives selected at once, M4 a's convention); saturating;
     *       zeroed by am_bus_reset.
     *   pbon_sel3 - CIA-B CRA writes with PBON set while DF3 is attached
     *       (D-PBON (b)'s alarm, R-XD-PBON); saturating; zeroed only by
     *       am_bus_init [spec silent on resets; the alarm keeps its count
     *       across a machine reset, as fields_closed does].
     * drv_next, twosel and pbon_sel3 are hashed when an external drive is
     * attached (ADR-0091 D7.2).
     */
    struct am_drive *ext[3];
    uint64_t drv_next;
    uint32_t twosel;
    uint32_t pbon_sel3;
#endif
    /*
     * R0518 (ADR-0066 D1, D3, D4): the bus-side Denise state - pointers to
     * the process and to the records (the machine's two, used in turn), the
     * line serial (never rewound, never reset), the key of the last reset
     * the bus executed, and the closed-record FIFO the barriers consume
     * (R0520, ADR-0068 D1: pushed only while a line is attached, den_retain).
     * den_pending/den_n_pending: records closed and not yet processed by
     * Denise - always 0 on the host schedule, where a record is replayed
     * at its close; non-zero only under the TEST-ONLY deferred schedule
     * (am_bus_den_defer, spec section 6 T5), which processes them at the
     * boundary's wait as a core would.
     */
    struct am_denise *denise;
    struct am_den_record *den_recs;   /* den_n records, used round-robin */
    unsigned den_n;
    unsigned den_open;
    unsigned den_pending, den_n_pending;
    uint8_t  den_defer;
    uint64_t den_serial;              /* the OPEN record's serial */
    uint64_t den_last_reset_key;
    struct am_den_closed *den_closed; /* ring of closed records' digests */
    unsigned den_closed_cap, den_closed_head, den_closed_tail;
    uint8_t  den_closed_overflow;
    uint64_t den_rows_delivered;
    /*
     * R0519 (ADR-0067 D2, D3): Paula's output process, wired by
     * am_bus_paula_start (NULL on a bench bus: no TAP, no sample); the
     * sample ring's READ count (the bus owns it, Paula the slots - ADR-0066
     * D3's split); and the delivering flag, set only inside
     * am_bus_deliver_samples, so it is zero at every barrier. All three are
     * outside the barrier hash and untouched by am_bus_reset and
     * am_chipset_reset (ADR-0067 D2, extending ADR-0066 D1's by-name list).
     */
    struct am_paula *paula;
    uint64_t paula_ring_r;
    uint8_t  paula_delivering;
    /*
     * R0520 (ADR-0068 D1). den_retain: 1 while a line is attached to the
     * machine (am_line_attach/am_line_detach mirror am_machine_t's
     * line_attached here, because the decision to push a closed record is
     * the bus's own, bus_den_hand_over); with no line attached no closed
     * record is retained, no barrier hashes anything, and (R0562, ADR-0066
     * Amendment A2) bus_rec_close does not compute the record's two digests
     * but seals it (am_den_record_seal: closed = 1, digests absent). The
     * step's close counters:
     * step_close_first (S) and step_close_k (k) count the non-reset-only
     * records the current step closed, step_close_any records that it
     * closed any (the serial changed) - all the boundary's merge needs.
     * am_machine_step zeroes the three at its start; am_bus_reset touches
     * none of the four, so a machine reset inside a step (admitted from
     * on_frame) loses no count; outside the barrier hash. Lines closed by
     * am_bus_elapse outside a step leave counts the next step discards.
     */
    uint8_t  den_retain;
    uint8_t  step_close_any;
    uint32_t step_close_k;
    uint64_t step_close_first;
    /*
     * R0521 (ADR-0069 D6, ratified 2026-10-03): the fields the bus process has
     * closed - incremented ONLY in enter_one_cck's line-close block, at the
     * clock where the beam is at (0,0) after the wrap, unless the closing
     * record contains a RESET_INSTR entry stamped 226 (ADR-0066 D3's
     * predicate: the case in which the Reference delivers no row and raises
     * no on_frame). Zero at am_bus_init; touched by no reset (it joins
     * ADR-0066 D1's by-name list beside den_serial), so a /KBRST rewinds
     * timing.frame without a spurious field. am_line_watch_step's FIELD keys
     * on it (ADR-0068 D5 as amended). Machine state on every schedule:
     * hashed, in group 1 (ADR-0069 D1, D2).
     */
    uint64_t fields_closed;
    /*
     * R0528 (ADR-0072 D1): the presentation log, or NULL. A bus given one
     * (am_bus_present_start) appends rows and samples to it instead of calling
     * the sinks inside the clock, and am_bus_present drains it. Host pointer:
     * output, not state - excluded from the barrier hash by name (am_machine.c's
     * HASH-EXCLUSIONS). Written only by am_bus_present_start.
     */
    struct am_present_log *pres;
#ifdef AM_CORES
    /*
     * R0541 (ADR-0080 D3.4, D7.4, D9, D10.4, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the cores
     * schedule's core-0 words - written and read by core 0 only, schedule-dependent or instruments, every one EXCLUDED from the barrier
     * hash by name (am_machine.c's HASH-EXCLUSIONS). den_cores: Denise's replay is the worker's (1) or inline (0: the serial schedule, an
     * S field); exclusive with den_defer. cores: the shared object, set by am_bus_cores_start and KEPT after the stop (the window call's
     * refusal keys on it, D8.4 site 8). wrap_pending: a record with the end-of-field mark closed and the wrap wait has not run yet (kept
     * across a failed step); wrap_serial: its serial, a debug copy (the wait's target is den_serial - 1, D7.4). step_wrapped: a mark closed
     * in the current step (the class switch's field boundary, AM_CORES_SWITCH). stall: the stall record (D10.4), name 0 = none.
     * fqw, ww, mw: the full-queue, wrap and merge waits (counts: fq and merge when they had to wait, wrap every one, N-9) and their ticks
     * of the clock hook; wait_n / wait_spun: entries and real waits per name; spins and wait_max: the spin count and the longest wait in
     * ticks; wait_active: the wait core 0 is inside (0 none), read by a host watchdog to name a FAIL (D10.6 (d)).
     */
    uint8_t  den_cores;
    struct am_cores *cores;
    uint8_t  wrap_pending;
    uint64_t wrap_serial;
    uint8_t  step_wrapped;
    am_cores_stall_t stall;
    uint64_t fqw, ww, mw;
    uint64_t fqw_t, ww_t, mw_t;
    uint64_t wait_n[AM_CORES_W_N], wait_spun[AM_CORES_W_N];
    uint64_t spins, wait_max;
    uint8_t  wait_active;
#endif
} am_bus_t;

/* R0518: a closed record as the barriers see it. R0519 (ADR-0067 D4) adds
 * Paula's digest, hashed after Denise's; the fields are ordered so the entry
 * stays 32 bytes (the two flags after the stamps). */
typedef struct am_den_closed {
    uint64_t serial;
    uint64_t digest;
    uint64_t paula_digest;
    uint32_t frame;
    uint16_t vpos;
    uint8_t  reset_only;
    uint8_t  reset_at_226;   /* R0518: a RESET_INSTR stamped 226 (a row of zero periods, no on_frame).
                              * R0521 (ADR-0069 D6): written 0 and read nowhere - the predicate is
                              * computed in the line-close block for the record closed at the wrap
                              * (bus.fields_closed); the field stays so the struct does not change */
} am_den_closed_t;

/* R0518 (ADR-0066): wiring and the bus's duties */
am_status_t am_bus_den_start(am_bus_t *bus, struct am_denise *denise, struct am_den_record *recs, unsigned n_recs,
                             am_den_closed_t *closed, unsigned closed_cap);
/* The boundary's wait (ADR-0066 D4): every closed record with serial <=
 * upto is processed by Denise before the merge. A no-op on the host
 * schedule. Under the deferred schedule it replays them in serial order
 * and delivers each row (the bus delivers at every barrier, D3). */
void am_bus_den_wait(am_bus_t *bus, uint64_t upto);
/* TEST ONLY (spec section 6 T5): switch to the deferred schedule over a
 * caller-owned pool of n_recs records - replays held back until the wait.
 * Call between am_machine_init/reset and the first step. A pool slot still
 * pending when the bus needs it is AM_ERROR_CAPACITY at the step, never a
 * dropped record. */
am_status_t am_bus_den_defer(am_bus_t *bus, struct am_den_record *pool, unsigned n_recs);
void am_bus_den_reset_instr(am_bus_t *bus);           /* the RESET instruction, before am_chipset_reset */
void am_bus_den_machine_reset_begin(am_bus_t *bus);   /* before am_timing_reset */
void am_bus_den_machine_reset_end(am_bus_t *bus);     /* after am_timing_reset */
void am_bus_deliver_rows(am_bus_t *bus);              /* every produced, undelivered row, serial order (ADR-0044 D2 as amended) */
int  am_bus_den_closed_pop(am_bus_t *bus, am_den_closed_t *out);
unsigned am_bus_den_closed_count(const am_bus_t *bus);

/*
 * R0519 (ADR-0067) - Paula's output, on a bus composed with Denise's process.
 *
 * am_bus_paula_start wires the process (after am_bus_den_start; refused on a
 * bus without Denise's process, whose records Paula's entries ride in).
 *
 * am_bus_paula_sync: Paula processes every pending record and the open
 * record's prefix, from her cursor, and the bus delivers each record's
 * samples before the next is processed (ADR-0067 D3's alternation). Called at
 * the end of every successful am_machine_step on the host schedule (D3 (ii)),
 * at the end of am_machine_reset (iv), at the sink's attach and detach (iii),
 * and at am_machine_line's boundary on the deferred schedule (R0520, ADR-0068
 * D2: am_machine_line_advance's boundary).
 *
 * am_bus_deliver_samples: every produced, undelivered sample, in order, to
 * the attached sink's on_sample (released undelivered with no sink). Called
 * from am_bus.c (the hpos-0 hook, before am_bus_deliver_rows; the wait) and
 * am_machine.c alone (tests/check_bus_discipline.sh check (6)).
 */
am_status_t am_bus_paula_start(am_bus_t *bus, struct am_paula *paula);
void am_bus_paula_sync(am_bus_t *bus);
void am_bus_deliver_samples(am_bus_t *bus);

/*
 * R0528 (ADR-0072) - the presentation log's two bus functions (the log itself
 * is include/aminds/am_present.h).
 *
 * am_bus_present_start: attach a caller-owned log. Refused
 * (AM_ERROR_INVALID_ARGUMENT) for a NULL bus or log, a bus not initialised, a
 * log already attached (which also refuses the call from inside a logged
 * machine's callback) and a bus on the deferred schedule (R-PRES-DEFER);
 * otherwise Paula's pending samples are first delivered to the sink in the
 * clock (the synchronisation an audio-sink attach runs), then the log is
 * zeroed and attached. The log is opt-in: a bus without one delivers in the
 * clock exactly as before.
 *
 * am_bus_present: THE DRAIN. Calls the sinks from the log in log order: every
 * sample, then every row (each row's on_frame immediately after its on_line
 * when the row is the field's marker), the log's read index advancing AFTER
 * the callback returns, so inside a callback the log's own index names the
 * item being delivered. Returns at once with no log or while a drain runs. It
 * is called by am_machine_step (last statement), am_machine_reset (last
 * statement), the display and audio attach and detach, and - the one call
 * inside the clock, E-PRES-FULL - by the producer when a ring is full. A
 * harness that advances the bus without a step (am_bus_elapse) calls it itself.
 */
am_status_t am_bus_present_start(am_bus_t *bus, struct am_present_log *log);

/*
 * R0555 (ADR-0085, RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a") - Denise behind by the queue.
 *
 * am_bus_clx_read_sync (D2.2): collision bits enter CLXDAT at the read. Called by the memory's custom-read dispatch immediately before
 * am_chipset_custom_read_effect for the CLXDAT select, and by nothing else: it is the merge's one call site. With den_serial >= 3 it waits
 * until Denise has replayed line bound = den_serial - 2 (cores: the `merge` wait; deferred: the replay; serial: nothing to wait for), takes
 * her accumulators up to bound (under core 0's collision lock on cores), drops each bit produced before the last reset and ORs the rest
 * into CLXDAT and clx_merged (Erratum E1). A stall raises den_record_overflow and merges nothing (D2.6).
 *
 * am_bus_present_mark (D4.3): the producer's push of the step's group mark, at the end of every successful step while a cores machine
 * is started, immediately before am_bus_present; a no-op otherwise. It never calls the drain.
 *
 * am_bus_pres_entry (D4.5; the ADR's bus_pres_entry): entry_epoch's one writer, called by the seven entry points after their refusals
 * (the step when not inside a line advance, the line advance, the reset, the display and audio attach and detach); releases the hold.
 */
void am_bus_clx_read_sync(am_bus_t *bus);
#ifdef AM_CORES
void am_bus_present_mark(am_bus_t *bus);   /* the drain behind Denise exists on a cores machine only (D4.2) */
void am_bus_pres_entry(am_bus_t *bus);
#endif

/*
 * R0532 (ADR-0072 A1.D1): declare the log's copy range (lines first_line ..
 * first_line + lines - 1, periods first_period .. first_period + periods - 1).
 * The only writer of the log's win_* words. Refused (AM_ERROR_INVALID_ARGUMENT,
 * nothing changed) for a NULL or uninitialised bus, no log attached, a call from
 * inside a sink callback (draining), rows pending in the log, lines or periods
 * zero, first_line + lines above 65535, first_period + periods above 912.
 */
am_status_t am_bus_present_window(am_bus_t *bus, unsigned first_line, unsigned lines,
                                  unsigned first_period, unsigned periods);
void am_bus_present(am_bus_t *bus);

#ifdef AM_CORES
/*
 * R0541 (ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi.") - the cores schedule's bus functions.
 *
 * am_bus_cores_start (D3.4, D4.2): attach the shared object and switch Denise's replay to the worker. Refused
 * (AM_ERROR_INVALID_ARGUMENT, nothing changed) for a bus without Denise, a pool that is not AM_DEN_POOL records
 * [Amended by ADR-0081 Amendment A1 (R0542), RATIFIED 2026-10-12, D18: AM_DEN_DEPTH records - AM_DEN_POOL unless the build defines it], a bus with no log
 * (a cores machine is logged: D7, gate 5), a deferred bus, an already-started bus and a bus with records pending; also when a closed
 * record is unreplayed (the serial schedule replays at the close, so it cannot be). Copies the clock, publishes pub = replayed_serial.
 * am_bus_cores_lock0 (D5.2): core 0's acquisition of the collision lock under delta_lock (the `lock` wait); AM_OK or
 *   AM_ERROR_WORKER_STALLED with the stall record (name lock, the holder read).
 * am_bus_cores_step_end (D8.2 gate 3): after the merge, the wrap wait to the step's last close when wrap_pending (D7.4), then the read
 *   of Denise's ring_overflow (acquire, D4.7): AM_OK, AM_ERROR_WORKER_STALLED or AM_ERROR_CAPACITY.
 * am_bus_cores_quiesce (D8.4 site 9): the `quiesce` wait for replayed_serial >= pub; not a drain.
 * am_bus_cores_drain_switch (D8.4 site 1, AM_CORES_SWITCH): the P -> S drain - every closed record replayed, its row delivered.
 */
am_status_t am_bus_cores_start(am_bus_t *bus, struct am_cores *cores, const am_cores_clock_t *clock);
am_status_t am_bus_cores_lock0(am_bus_t *bus);
am_status_t am_bus_cores_step_end(am_bus_t *bus);
am_status_t am_bus_cores_quiesce(am_bus_t *bus);
#ifdef AM_CORES_SWITCH
am_status_t am_bus_cores_drain_switch(am_bus_t *bus);
#endif
#endif

/*
 * Initializes the bus and wires it to the machine's own clock and
 * chipset. Both wires are required and must already be initialized: a
 * bus with nothing to tick could never grant anything, so this is a
 * precondition, not a configuration.
 *
 * Params: bus - caller-owned storage; must be zero-filled or previously
 *               used (the whole struct is overwritten).
 *         timing, chipset - must be non-NULL and initialized.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (any NULL pointer),
 *          AM_ERROR_NOT_INITIALIZED (a wire that is not initialized).
 *          On any error the struct is left untouched.
 */
am_status_t am_bus_init(am_bus_t *bus, struct am_timing *timing,
                        struct am_chipset *chipset);

/*
 * Returns the bus's BOOKKEEPING to its reset state: no granted cycles,
 * no outstanding debt. The WIRING IS UNTOUCHED - it survives reset, in
 * the same way am_memory_reset preserves the backing store's contents
 * and am_timing_reset preserves the video standard. Idempotent.
 */
am_status_t am_bus_reset(am_bus_t *bus);

/*
 * Requests one CPU bus cycle, and returns once it has been GRANTED. The
 * caller performs its own 16-bit (or 8-bit) storage transfer
 * immediately after this returns AM_OK - the transfer belongs to the
 * grant CCK, before any other participant's next slot.
 *
 * Machine time advances inside this call: the previous grant's
 * outstanding CCK, one CCK per denial while the slot is not
 * CPU-eligible, and - for an ESYNC cycle only - its own WHOLE duration,
 * all of it through the per-CCK order documented at the top of this
 * file. All argument validation completes BEFORE any CCK is consumed,
 * so a rejected request advances no machine time.
 *
 * FOR AN ESYNC CYCLE THE CONTRACT ABOVE IS SHARPER, and the caller does
 * not have to know it to be correct - only to understand what it
 * measured: the cycle's whole duration is already elapsed when this
 * returns, cycle_cck_debt is 0, and the machine sits ON the E anchor
 * where the transfer belongs (ADR-0024 Decision 4).
 *
 * `address`, `is_write` and `width` are carried, not consulted: they
 * are ADR-0013 Decision 6's bus-cycle vocabulary, the attachment point
 * Manifest Sec 23.2's future trace hook was promised. `cls` (R0356) is
 * the first of them to be CONSULTED - the promised region decode,
 * arrived as ADR-0016 Decision 3's access class. R0356 could say it
 * selected "whether the slot-eligibility loop runs, and nothing else";
 * R0408 makes that two things - whether the eligibility loop runs, and
 * how long the granted cycle lasts - and no more than two (see
 * am_bus_access_class_t above for what deliberately does not change).
 *
 * Params: bus - must be initialized.
 *         address - the byte address of the transfer.
 *         is_write - 0 for a read cycle, non-zero for a write cycle.
 *         width - AM_BUS_WIDTH_BYTE or AM_BUS_WIDTH_WORD; any other
 *                 value is rejected, never defaulted or clamped.
 *         cls - AM_BUS_ACCESS_ARBITRATED, AM_BUS_ACCESS_UNCONDITIONED
 *               or AM_BUS_ACCESS_ESYNC; validated exactly as width is,
 *               and a value outside the enumeration is rejected, never
 *               defaulted or clamped (ADR-0016 D3/C7).
 *         storage - R0410 (ADR-0026 D4), non-const since R0416
 *               (ADR-0031 D9): the chip-storage view this call's
 *               per-CCK ticks hand to the chipset's engines - four of
 *               which read it and one of which, the disk controller,
 *               WRITES it. CARRIED, NEVER CONSULTED HERE and never
 *               stored on am_bus_t - the bus owns no memory (Sec 15.6),
 *               and a stored wire would recreate the very cycle
 *               ADR-0015's structural rules govern. NULL is legal and
 *               means the bench posture: participants tick, and nothing
 *               transfers. Not validated, because there is nothing to
 *               validate - NULL is a posture, not an error.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED,
 *          or whatever status a participant's own tick reported.
 */
am_status_t am_bus_cpu_cycle(am_bus_t *bus, uint32_t address,
                             int is_write, am_bus_width_t width,
                             am_bus_access_class_t cls,
                             struct am_memory *storage);

/*
 * Pays any outstanding cycle debt, and nothing else: after this returns
 * AM_OK the machine has caught up to the end of the most recent granted
 * cycle. Idempotent - with no debt outstanding it consumes no time.
 *
 * Callers: the instruction boundary below, and am_machine_step's own
 * failure path, where a grant that happened cannot be uncharged
 * (ADR-0015 Decision 6).
 *
 * `storage` on the same terms as am_bus_cpu_cycle's. R0410 threads it
 * HERE TOO, and that is not symmetry for its own sake: unthreaded, the
 * fetch engine would go dark through every end-of-instruction settle -
 * a hole whose size depends on what the program is doing, which is the
 * worst kind (ADR-0026 D4).
 */
am_status_t am_bus_settle(am_bus_t *bus, struct am_memory *storage);

/*
 * Advances the machine by `cck` IDLE colour clocks, each through the
 * same per-CCK order, with NO arbiter test: nothing is pending, so
 * there is nothing to grant. This is how an instruction's boundary
 * remainder - the part of its documented cost that is not bus time - is
 * charged, and how a caller re-phases the bus deliberately.
 *
 * Does NOT settle first: an outstanding debt stays outstanding and is
 * paid at the next settle. The total is the same either way; the
 * boundary charge below settles explicitly, so that the remainder is
 * computed against a machine that has finished its last cycle.
 *
 * `storage` on the same terms as am_bus_cpu_cycle's. This one call
 * DISCHARGES ADR-0015 Decision 5(iii) IN PLACE - "charge the boundary
 * remainder ... through the same catch-up loop (idle CCKs tick Timing
 * and participants; no arbiter test)": with the view threaded, every
 * idle colour clock a boundary remainder charges now ticks the fetch
 * engine, which is what that clause always demanded and could not have
 * until a participant existed to want it.
 */
am_status_t am_bus_elapse(am_bus_t *bus, uint32_t cck,
                          struct am_memory *storage);

/*
 * Closes one instruction's time accounting (ADR-0015 Decision 5).
 *
 * `published_n` is the instruction's DOCUMENTED total in 68000 clock
 * periods - the `n` of the M68000 User's Manual Section 8's own n(r/w)
 * vocabulary, exactly as the CPU published it. In CCK that is n/2.
 *
 * The charge is the REMAINDER: n/2 minus the 2 CCK already charged for
 * each granted word cycle. Bus cycles are charged when they occur and
 * the remainder at instruction end, so that the total machine time
 * charged for an instruction is exactly its documented n (ADR-0013
 * Decision 3(c)).
 *
 * Two branches are deliberate and disclosed, never silent:
 *
 *   - an ODD `published_n` is REFUSED with AM_ERROR_INVALID_ARGUMENT,
 *     never floored in n/2. No documented 68000 total is odd (asserted
 *     exhaustively at Gate 4 by a constant scan), so an odd value can
 *     only be a corrupted publication.
 *   - a NEGATIVE remainder charges NOTHING further, and the total
 *     stands at the time actually granted. This is numbered convention
 *     X-C6, the disclosed resolution of hypothesis H-8's named
 *     consequence: a Group-0-consumed execution with a deep effective
 *     address can out-spend the entry cost it publishes, and a grant
 *     that happened cannot be uncharged. It is the opposite of the
 *     silent clamp ADR-0013 Decision 3(c) forbids, and the invariant
 *     4*(r+w) <= n over every published cell - Gate-4-asserted - is
 *     what stops this branch from ever absorbing a non-trapped
 *     divergence.
 *
 * On AM_OK the granted-cycle count is zeroed, ready for the next
 * instruction. On either refusal nothing is zeroed: the instruction's
 * accounting was never closed.
 *
 * `storage` on the same terms as am_bus_cpu_cycle's, and threaded for
 * the same reason am_bus_settle's is: this function settles and then
 * elapses the remainder, so an unthreaded view would darken the fetch
 * engine for the largest single block of idle colour clocks the machine
 * ever charges.
 */
am_status_t am_bus_instruction_boundary(am_bus_t *bus, uint16_t published_n,
                                        struct am_memory *storage);

/*
 * R0396. Attaches caller-owned storage and turns tracing on. `trace`
 * and `storage` must outlive the attachment; nothing is copied and
 * nothing is allocated.
 *
 * Zeroes count and dropped, so an attach always starts a fresh trace -
 * a half-full buffer from a previous run silently continuing would make
 * a comparison meaningless.
 *
 * Returns AM_ERROR_INVALID_ARGUMENT for a NULL bus, trace or storage,
 * or a zero capacity. A trace with nowhere to write is refused rather
 * than accepted and then dropping everything.
 */
am_status_t am_bus_trace_attach(am_bus_t *bus, am_bus_trace_t *trace,
                                am_bus_trace_record_t *storage,
                                uint32_t capacity);

/* Turns tracing off. The trace struct keeps whatever it recorded. */
am_status_t am_bus_trace_detach(am_bus_t *bus);

/*
 * R0436 (ADR-0044 D2) - attach a HAL display sink. `sink` must outlive
 * the attachment; nothing is copied. From this point the bus calls
 * sink->on_line for every completed scan line (at the per-CCK hpos == 0)
 * and sink->on_frame at each field boundary (vpos == 0), on_line before
 * on_frame at the wrap. Attaching NULL is exactly am_bus_display_detach.
 *
 * The ordinary caller is am_machine_attach_display_sink (the E3 wiring
 * site, ADR-0015); the bus function exists so the field stays private to
 * the bus and the shape matches am_bus_trace_attach exactly. Returns
 * AM_ERROR_INVALID_ARGUMENT for a NULL bus, AM_ERROR_NOT_INITIALIZED for
 * an uninitialized one.
 */
am_status_t am_bus_display_attach(am_bus_t *bus,
                                  const struct am_display_sink *sink);

/* Turns the display sink off. Off by default; this restores that. */
am_status_t am_bus_display_detach(am_bus_t *bus);

/*
 * R0438 (ADR-0046 D2) - attach a HAL audio sink. `sink` must outlive the
 * attachment; nothing is copied. From this point the bus calls
 * sink->on_sample with ONE MIXED STEREO SAMPLE at the per-CCK tap rate
 * (timing->cck % AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK == 0, on a successful
 * tick), the four channels summed by am_chipset_audio_output's own side
 * map (0,3 = LEFT; 1,2 = RIGHT) AND THEN PUT THROUGH THE MACHINE'S AUDIO
 * OUTPUT STAGE (ADR-0045 A1.D1, R0498): what the sink receives is the
 * filtered pair, whose bound is +-23,363 (the cascade's l1 gain, 1.42595)
 * rather than the mix's +-16,384; a full-scale step peaks at 18,588.
 * Attaching NULL is exactly am_bus_audio_detach.
 *
 * R0519 (ADR-0067 D3 (iii), amending ADR-0046 D2): the sample is computed by
 * Paula's output process and the bus calls on_sample from its ring - at the
 * hpos-0 hook, at the end of every step, at the end of a machine reset and
 * here. Before the change this function (and detach) has Paula process
 * every pending record and the open prefix and delivers them to the CURRENT
 * sink, so the sink attached at a tap's clock is the one that receives it.
 * Called from inside on_sample, attach and detach return
 * AM_ERROR_INVALID_ARGUMENT and change nothing; with Paula's ring-overflow
 * flag set they return AM_ERROR_CAPACITY and leave the sink unchanged.
 *
 * The ordinary caller is am_machine_attach_audio_sink (the E3 wiring site,
 * ADR-0015); the bus function exists so the field stays private to the bus
 * and the shape matches am_bus_display_attach exactly. Returns
 * AM_ERROR_INVALID_ARGUMENT for a NULL bus, AM_ERROR_NOT_INITIALIZED for
 * an uninitialized one.
 */
am_status_t am_bus_audio_attach(am_bus_t *bus,
                                const struct am_audio_sink *sink);

/* Turns the audio sink off. Off by default; this restores that. */
am_status_t am_bus_audio_detach(am_bus_t *bus);

/*
 * Where two traces first differ - the comparison mode.
 *
 * `index` is the first record that differs, and `field` names WHICH
 * part of it did, because "record 4013 differs" is not a finding a
 * person can act on. A length mismatch with a common prefix reports
 * the index at which the shorter ran out.
 *
 * `diverged` is 0 when the traces are identical. A trace that DROPPED
 * records is reported as diverging at its own drop point rather than
 * being compared as if it were complete.
 */
typedef struct am_bus_trace_divergence {
    int diverged;
    uint32_t index;
    const char *field;
} am_bus_trace_divergence_t;

am_status_t am_bus_trace_compare(const am_bus_trace_t *a,
                                 const am_bus_trace_t *b,
                                 am_bus_trace_divergence_t *out);

/*
 * R0462 (ADR-0061 D3.1) - WIRE THE INTERNAL DRIVE, am_bus_display_attach's
 * shape with one difference that matters: `drive` is WIRING, so NULL is
 * REFUSED rather than treated as a detach. There is no detach - a machine
 * that lost its drive mid-run would be a machine whose diskette vanished
 * with nothing to say so.
 *
 * Its ordinary caller is am_machine_init, the one wiring site (ADR-0015
 * D1), immediately after am_bus_init. It also hands the drive the
 * composed machine's TRACK LENGTH, read from the clock this bus is
 * already wired to: the drive is ticked with the chipset, which carries
 * no video standard, so the wiring site is where a PAL drive and a NTSC
 * drive part company (specification Sec 1.3's Gate 3 amendment).
 *
 * Returns AM_ERROR_INVALID_ARGUMENT for a NULL bus or drive,
 * AM_ERROR_NOT_INITIALIZED for an uninitialized bus.
 */
am_status_t am_bus_drive_attach(am_bus_t *bus, struct am_drive *drive);
#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D4; spec 3.4, 6.2, 5.5b.3) - THE EXTERNAL DRIVES' WIRES AND
 * THE MERGED WORD.
 *
 * am_bus_drive_attach_unit: wire DF(unit), unit 1..3, at the one wiring site:
 *   the video standard (as am_bus_drive_attach), the wire, then the
 *   recompute. AM_ERROR_INVALID_ARGUMENT for a NULL bus or drive or a unit
 *   outside 1..3; AM_ERROR_NOT_INITIALIZED for an uninitialized bus.
 * am_bus_drive_recompute: drv_next := the minimum over the attached drives;
 *   AM_ERROR_NOT_INITIALIZED if an attached drive's boundary is below the
 *   current colour clock (it could never be served again). The machine calls
 *   it after an insert or an eject.
 * am_bus_drive_units_reset / am_bus_drive_units_dresb: am_drive_reset /
 *   am_drive_dresb on every attached drive, DF0 first, then the recompute
 *   (am_machine_reset; the RESET instruction's clause).
 * am_bus_drive_cra_pbon: hook site A's count of a CIA-B CRA write with PBON
 *   set; counts only while DF3 is attached; total.
 */
am_status_t am_bus_drive_attach_unit(am_bus_t *bus, unsigned unit, struct am_drive *drive);
am_status_t am_bus_drive_recompute(am_bus_t *bus);
am_status_t am_bus_drive_units_reset(am_bus_t *bus);
am_status_t am_bus_drive_units_dresb(am_bus_t *bus, uint64_t now);
void am_bus_drive_cra_pbon(am_bus_t *bus);
#endif

/*
 * R0462 (ADR-0061 D3.6) - the four disk sense lines as a VALUE, for
 * am_memory.c to hand to am_chipset_disk_sense before a guest read of
 * CIA-A PRA. It exists so that memory gains NO `bus->drive` dereference
 * and the chipset gains no am_drive_t field read: the value crosses as a
 * byte, through the component that owns the wire.
 *
 * WITH NO DRIVE ATTACHED it returns $38 - ADR-0055 D2's ratified
 * DF0-selected row, the constant the chipset passed itself until this
 * release - so a bench bus behaves exactly as before. Total: a NULL or
 * uninitialized bus answers the same $38.
 *
 * R0570 (ADR-0091 D4.4; spec 5.2), AM_EXT_DRIVES: the bus APPLIES THE
 * SELECTS: $3C, ANDed with the answer of every attached drive whose own
 * select is low on am_chipset_disk_drive_pins [two selected: INF]; with no
 * drive attached, $38 if SEL0* is low and $3C otherwise (the value the
 * chipset composed itself before); a NULL or uninitialized bus answers $38.
 */
uint8_t am_bus_drive_sense_bits(const am_bus_t *bus);

/*
 * R0467 (ADR-0061 Amendment A1) - RAISE THE DRIVE'S PIN EVENT, from the
 * two hook sites that can move CIA-B's port B: am_memory.c's
 * timed_byte_write after a SUCCESSFUL CIA-B PRB or DDRB write, and
 * am_machine.c's RESET clause after am_drive_dresb.
 *
 * It exists for the reason am_bus_drive_sense_bits exists: the drive is
 * reached through the component that owns the wire, so am_memory.c gains
 * no `bus->drive` dereference and no am_drive_t field read, and D3.6's
 * one-way arrow is untouched.
 *
 * SITE B IS NOT OPTIONAL. The CIA reset moves all five pins to their
 * pull-ups with no PRB or DDRB write (node0153), so a memory-side hook
 * alone would miss it and D5.2's run end on SEL0* rising would fire late.
 *
 * WITH NO DRIVE ATTACHED it returns AM_OK, not an error - a bus composed
 * without a machine has no drive, and every suite that predates R0462
 * writes CIA-B PRB through such a bus. Total: a NULL or uninitialized bus
 * answers AM_OK too. A drive that is present and refuses propagates its
 * status.
 *
 * R0570 (ADR-0091 D4.5, D4.7; spec 5.4, 6.2), AM_EXT_DRIVES: every attached
 * drive is told, DF0 first, even after one refuses; the first refusal is
 * returned; then the recompute. A REFUSING RECOMPUTE SETS drv_next TO
 * cck + 1 before returning, so the next enter_one_cck matches and its
 * match-time check refuses within one colour clock (hook site A discards
 * this status; site B propagates it).
 */
am_status_t am_bus_drive_pins_event(am_bus_t *bus);

/*
 * R0565 (ADR-0040 Amendment A1 G1, RATIFIED 2026-11-22) - VPOSW bit 15, the frame flop, written by a CPU word write to
 * $DFF02A. Memory calls it from its custom-register write branch (memory -> bus, the R0467 shape of
 * am_bus_drive_pins_event); it calls am_timing_set_field_long(bus->timing, is_long), the bus owning the clock's only
 * non-const pointer (ADR-0015 E3). Rejects NULL (AM_ERROR_INVALID_ARGUMENT) and an uninitialized bus
 * (AM_ERROR_NOT_INITIALIZED), as every bus entry does; the clock's own status otherwise.
 */
am_status_t am_bus_field_flop_write(am_bus_t *bus, int is_long);

#endif /* AMINDS_AM_BUS_H */
