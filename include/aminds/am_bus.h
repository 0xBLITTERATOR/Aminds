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
 *      the most recent grant's own two colour clocks have been paid.
 *
 * It owns no memory, no CPU state and no chipset state (Manifest
 * Sec 15.6, one owner per state element).
 *
 * WHAT A GRANT COSTS. The 68000 clock is exactly 2 x CCK (ADR-0013
 * Decision 1), and one 16-bit bus cycle is four 68000 clock periods
 * (research finding F-9) - so one granted word bus cycle is exactly
 * 2 CCK. A denial costs exactly one CCK.
 *
 * WHEN A GRANT IS POSSIBLE. A slot is CPU-eligible if and only if
 * `hpos` is EVEN. That parity is read from the STRUCTURE of the Amiga
 * Hardware Reference Manual's Figure 6-9 - every fixed DMA channel sits
 * on an odd position, leaving the alternate slots to the 68000 - and
 * deliberately not from the chapters' inconsistent slot labels (finding
 * F-13, discipline). It is a property of `hpos`, never of `cck`,
 * because line lengths are odd: absolute-CCK parity flips every line
 * while the slot grid does not. Hypothesis H-3 (the one-CCK wait a
 * mis-phased access pays) is unchanged and still a hypothesis.
 *
 * THE PER-CCK ORDER, and no other (ADR-0015 Decision 4):
 *   (1) Timing - am_timing_tick advances cck/hpos/vpos/frame;
 *   (2) every clocked participant, in the AHRM's historical priority
 *       order (F-6: fixed DMA channels, Copper, blitter) - today the
 *       single no-op hook am_chipset_tick, present so the order is
 *       STRUCTURAL CODE rather than a comment;
 *   (3) the CPU's pending access is tested against the slot.
 * A pending access is tested FIRST against the CCK the machine is
 * already at - its start CCK - whose participants' state is current by
 * construction, established either by the tick that arrived there or,
 * at the origin, by reset itself.
 *
 * STRUCTURAL RULES (ADR-0015 Decision 1, adopted from Alternative E3 as
 * decision text - they are what breaks the Memory -> Bus -> Chipset ->
 * Memory call cycle):
 *   - this header includes NOTHING of Memory or Chipset; the two wiring
 *     targets are forward declarations only;
 *   - the untimed storage path (am_memory_storage_*) NEVER consults the
 *     bus;
 *   - all wiring is performed by am_machine_init, and by nothing else.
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
 * The access class of one bus cycle (R0356, ADR-0016 Decision 3) - the
 * region model F-8 promised, delivered as exactly one bit of decode:
 *
 *   - ARBITRATED: the cycle contends for the CPU's even slot (H-3)
 *     exactly as R0352 built it. Chip RAM, and the custom-register
 *     window by inference H-M7.
 *   - UNCONDITIONED: no slot-eligibility test - the grant is
 *     immediate, and the cycle still costs its two CCK. ROM (H-4's
 *     convention), the CIA pages (H-M4, until the E clock exists),
 *     every placeholder device, and unmapped space.
 *
 * WHAT THE CLASS DOES NOT CHANGE (U5/C4): the grant's accounting.
 * UNCONDITIONED increments cpu_word_cycles exactly as ARBITRATED does,
 * because the instruction boundary's remainder charge is
 * published_n/2 - 2*cpu_word_cycles over GRANTED word cycles, not
 * arbitrated ones - a class that did not count would charge its own
 * two CCK and then the full remainder again, doubling the cost of
 * every ROM-resident instruction. Only the eligibility loop is
 * class-conditional; the debt, the transfer point and the accounting
 * are one engine.
 */
typedef enum am_bus_access_class {
    AM_BUS_ACCESS_ARBITRATED = 0,
    AM_BUS_ACCESS_UNCONDITIONED = 1
} am_bus_access_class_t;

/*
 * THE BUS TRACE INSTRUMENT (R0396).
 *
 * A per-cycle record of what the bus actually did, so that hypotheses
 * H-2, H-3, H-6 and H-7 - every one of which reads "event-accurate
 * until bus-trace evidence exists" - can eventually be settled by
 * evidence instead of convention, and so that a run can be compared
 * against a reference trace cycle by cycle.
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
 * EXACTLY 24 BYTES, laid out with no implicit padding and an explicit
 * reserved word that is always zero. Two traces can therefore be
 * compared byte-for-byte and the result means something - the same
 * byte-wise determinism ADR-0014 Decision 1 required of the timing
 * struct. A test asserts both the size and that reserved stays zero.
 */
typedef struct am_bus_trace_record {
    uint64_t cck;          /* machine time AT the event */
    uint32_t address;      /* CYCLE: the access address. BOUNDARY: 0 */
    uint16_t waits;        /* CYCLE: CCK spent denied before the grant */
    uint16_t published_n;  /* BOUNDARY: the instruction's published n */
    uint8_t  kind;         /* am_bus_trace_kind_t */
    uint8_t  is_write;     /* CYCLE only */
    uint8_t  width;        /* CYCLE only: am_bus_width_t */
    uint8_t  cls;          /* CYCLE only: am_bus_access_class_t */
    uint32_t reserved;     /* always 0 - see the byte-comparison note above */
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
     * 0 or 2: the colour clocks the most recent grant still owes.
     *
     * ADR-0015 Decision 4 says a granted word cycle "performs its
     * transfer at the grant CCK and then elapses two CCK". This field
     * is the DEFERRED-ELAPSE form of exactly that: the transfer happens
     * at the grant, and the two CCK are consumed the moment before
     * anything could observe the machine again - the next eligibility
     * test, an idle elapse, or the instruction boundary. Paying them
     * lazily rather than eagerly is what leaves the machine sitting ON
     * the grant slot while its own transfer is performed by the caller,
     * which is what "at the grant CCK" means. The observable trace is
     * identical either way, and Decision 4's worked reset example is
     * the binding check on that claim.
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
     * R0396 - the trace hook. NULL means off, which is the state
     * am_bus_init leaves it in and the state every existing test
     * therefore runs in. Identity-like in that reset does not clear it:
     * a trace attached across a reset is still attached, because a
     * reset is part of what someone tracing a boot wants to see.
     */
    am_bus_trace_t *trace;
} am_bus_t;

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
 * Machine time advances inside this call: one CCK per denial while the
 * slot is not CPU-eligible, plus the previous grant's outstanding two
 * CCK, all of it through the per-CCK order documented at the top of
 * this file. All argument validation completes BEFORE any CCK is
 * consumed, so a rejected request advances no machine time.
 *
 * `address`, `is_write` and `width` are carried, not consulted: they
 * are ADR-0013 Decision 6's bus-cycle vocabulary, the attachment point
 * Manifest Sec 23.2's future trace hook was promised. `cls` (R0356) is
 * the first of them to be CONSULTED - the promised region decode,
 * arrived as ADR-0016 Decision 3's access class: it selects whether
 * the slot-eligibility loop runs, and nothing else (see
 * am_bus_access_class_t above for what deliberately does not change).
 *
 * Params: bus - must be initialized.
 *         address - the byte address of the transfer.
 *         is_write - 0 for a read cycle, non-zero for a write cycle.
 *         width - AM_BUS_WIDTH_BYTE or AM_BUS_WIDTH_WORD; any other
 *                 value is rejected, never defaulted or clamped.
 *         cls - AM_BUS_ACCESS_ARBITRATED or AM_BUS_ACCESS_UNCONDITIONED;
 *               validated exactly as width is (ADR-0016 D3/C7).
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED,
 *          or whatever status a participant's own tick reported.
 */
am_status_t am_bus_cpu_cycle(am_bus_t *bus, uint32_t address,
                             int is_write, am_bus_width_t width,
                             am_bus_access_class_t cls);

/*
 * Pays any outstanding cycle debt, and nothing else: after this returns
 * AM_OK the machine has caught up to the end of the most recent granted
 * cycle. Idempotent - with no debt outstanding it consumes no time.
 *
 * Callers: the instruction boundary below, and am_machine_step's own
 * failure path, where a grant that happened cannot be uncharged
 * (ADR-0015 Decision 6).
 */
am_status_t am_bus_settle(am_bus_t *bus);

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
 */
am_status_t am_bus_elapse(am_bus_t *bus, uint32_t cck);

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
 */
am_status_t am_bus_instruction_boundary(am_bus_t *bus, uint16_t published_n);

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

#endif /* AMINDS_AM_BUS_H */
