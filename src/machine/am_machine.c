#include "aminds/am_machine.h"
#include <stddef.h>
#include <string.h>
/* Research instrument, OFF by default: the AM_ENGINE_PROF_* pair around the
 * instruction execution below expands to nothing unless AM_ENGINE_PROFILE
 * is defined (the build-rpi4-pmu research build only), leaving this
 * translation unit byte-identical. See that header. */
#include "aminds/am_engine_profile.h"

/*
 * The M68000 User's Manual Table 8-14, row RESET: 40(6/0). The machine
 * charges it as an instruction-boundary remainder at the end of
 * am_machine_reset, exactly as it charges an instruction's own
 * published cost - which is what makes reset end at cck == 20, the
 * documented 40 clocks at 2 clocks per colour clock (ADR-0015
 * Decision 9; Decision 4's worked example is normative).
 *
 * It lives here rather than in am_cpu.c on purpose: the CPU publishes
 * nothing for reset (R0326's decision, unchanged), because the
 * component that knows a reset happened is the machine.
 */
#define AM_MACHINE_RESET_SEQUENCE_CLOCKS 40u

/*
 * R0394 / ADR-0020. The two profiles that ship. Both describe machines
 * that existed; neither is a settings object a caller assembles.
 */
const am_machine_profile_t am_machine_profile_a500_pal = {
    AM_TIMING_STANDARD_PAL
};
const am_machine_profile_t am_machine_profile_a500_ntsc = {
    AM_TIMING_STANDARD_NTSC
};

am_status_t am_machine_init(am_machine_t *machine)
{
    /* THE reference machine, and the only place that names it. */
    return am_machine_init_with_profile(machine, &am_machine_profile_a500_pal);
}

am_status_t am_machine_init_with_profile(am_machine_t *machine,
                                         const am_machine_profile_t *profile)
{
    am_status_t status;

    if (machine == NULL || profile == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (machine->initialized) {
        return AM_ERROR_ALREADY_INITIALIZED;
    }

    status = am_cpu_init(&machine->cpu);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_init(&machine->memory);
    if (status != AM_OK) {
        return status;
    }
    status = am_timing_init(&machine->timing, profile->video_standard);
    if (status != AM_OK) {
        return status;
    }
    status = am_chipset_init(&machine->chipset);
    if (status != AM_OK) {
        return status;
    }
    /*
     * THE ONLY WIRING SITE IN THE CODEBASE (ADR-0015 Decision 1,
     * Alternative E3). am_machine_init is the one component that
     * already sees every subsystem, so concentrating the wiring here is
     * what keeps the dependency graph acyclic: am_bus.h knows nothing
     * of Memory or Chipset at type level, am_memory.h only
     * forward-declares the bus, and nothing wires itself.
     *
     * The bus is wired first because Memory's attachment needs a bus
     * that already exists and is initialized. Obligation (f): from this
     * point on, a composed machine ALWAYS has its bus attached - the
     * no-bus posture exists only on the bench, and a test asserts it.
     */
    status = am_bus_init(&machine->bus, &machine->timing, &machine->chipset);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_attach_bus(&machine->memory, &machine->bus);
    if (status != AM_OK) {
        return status;
    }
    /*
     * R0406 (ADR-0022 Decision 3): and the chipset, so memory can route
     * its two CIA windows. AFTER the bus attachment, and after
     * am_chipset_init above - which is what makes "an attached chipset
     * is an initialized chipset" a fact of this one wiring site rather
     * than a check repeated on every access. The arrow is one-way:
     * memory calls into the CIA, the CIA never calls memory.
     */
    status = am_memory_attach_chipset(&machine->memory, &machine->chipset);
    if (status != AM_OK) {
        return status;
    }
    /*
     * R0409 (ADR-0025 Decision 2): and the master clock, so memory can
     * compose the beam registers $DFF004/$DFF006 from hpos and vpos.
     * THE SAME CLOCK THE BUS ARBITRATES ON - the pointer identity the
     * suites' machine_wiring_is_sound predicate asserts, because the
     * hazard is not an absent clock but a divergent one. Const on
     * memory's side: memory READS machine time and never advances it
     * (ADR-0013 Decision 3(d)). Reached explicitly rather than through
     * `bus->timing`, which would be the two-hop implicit path Manifest
     * Sec 16.3 prohibits (ADR-0025 Alternative F).
     */
    status = am_memory_attach_timing(&machine->memory, &machine->timing);
    if (status != AM_OK) {
        return status;
    }

    /*
     * R0462 (ADR-0061 D3.1) - THE INTERNAL DRIVE, and its wire, at the
     * same single wiring site. The order is forced: am_drive_init first
     * (power-up posture - no diskette, change latch set, head at cylinder
     * 0), then am_bus_drive_attach, which is also where the drive learns
     * THIS machine's track length from the clock the bus is wired to.
     *
     * A MEDIUM IS INSERTED AFTER THIS (D1.6), never during composition:
     * am_drive_init sets the pointer to NULL, and a diskette arrives
     * through am_machine_disk_insert between two steps.
     */
    status = am_drive_init(&machine->drive);
    if (status != AM_OK) {
        return status;
    }
    status = am_bus_drive_attach(&machine->bus, &machine->drive);
    if (status != AM_OK) {
        return status;
    }

    /* Recorded LAST, alongside `initialized`: a machine that failed to
     * compose must not look like one that knows what it is. */
    /* R0518 (ADR-0066): Denise's process and the records; PAL only */
    if (profile->video_standard != AM_TIMING_STANDARD_PAL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    status = am_denise_init(&machine->denise);
    if (status != AM_OK) {
        return status;
    }
    status = am_bus_den_start(&machine->bus, &machine->denise, machine->den_rec, 2u,
                              machine->den_closed, (unsigned)(sizeof machine->den_closed / sizeof machine->den_closed[0]));
    if (status != AM_OK) {
        return status;
    }
    /* R0519 (ADR-0067): Paula's output process, on the bus composed with
     * Denise's (her entries ride in the same records); the reset-only digest
     * list starts empty */
    status = am_paula_init(&machine->paula);
    if (status != AM_OK) {
        return status;
    }
    status = am_bus_paula_start(&machine->bus, &machine->paula);
    if (status != AM_OK) {
        return status;
    }
    machine->n_reset_digests = 0u;
    machine->profile = profile;
    machine->initialized = 1;
    return AM_OK;
}

am_status_t am_machine_reset(am_machine_t *machine)
{
    am_status_t status;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /* R0519 (ADR-0067 D3): never from inside on_sample - a sample would be
     * delivered twice or skipped. A reset from on_frame is admitted. */
    if (machine->bus.paula_delivering) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    /*
     * The order is ADR-0015 Decision 9's, and every position in it is
     * load-bearing - see am_machine.h for the full statement.
     */
    am_bus_den_machine_reset_begin(&machine->bus);   /* R0518: the reset-only record, stamped before the rewind */
    status = am_timing_reset(&machine->timing);
    if (status != AM_OK) {
        return status;
    }
    am_bus_den_machine_reset_end(&machine->bus);     /* the next record: (frame, vpos) after the rewind, clock 1 */
    status = am_chipset_reset(&machine->chipset);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_reset(&machine->memory);
    if (status != AM_OK) {
        return status;
    }
    status = am_bus_reset(&machine->bus);
    if (status != AM_OK) {
        return status;
    }
    /*
     * R0462 (ADR-0061 D3.2) - THE DRIVE RETURNS TO ITS POWER-UP POSTURE,
     * except that the diskette stays in it: motor off, head at cylinder 0,
     * change latch set, rotation rewound. A DIRTY TRACK IS DECODED FIRST,
     * so a reset in the middle of a guest's write loses nothing.
     *
     * It goes here, after the bus, for the same reason `last_write_cck`
     * is zeroed rather than kept: am_timing_reset has already rewound
     * machine time, so a kept stamp would lie in the future.
     *
     * R0467: THIS ENTRY NEEDS NO PIN EVENT AND NO CLOCK. am_drive_reset
     * restores the whole power-up posture - `prev_pins` to $8F included -
     * and DISARMS the word-boundary schedule, in the same call that
     * rewinds the master clock. So the hazard I-4 would otherwise raise,
     * a drive left armed at a colour clock that no longer exists, cannot
     * arise here.
     */
    status = am_drive_reset(&machine->drive);
    if (status != AM_OK) {
        return status;
    }

    /*
     * The CPU's two reset vector fetches are four word bus cycles,
     * timed naturally through the path every other CPU access now
     * takes: granted at hpos 0, 2, 4 and 6, they leave the machine at
     * cck 8 once the last one's own two colour clocks are settled.
     */
    status = am_cpu_reset(&machine->cpu, &machine->memory);
    if (status != AM_OK) {
        return status;
    }

    /*
     * Table 8-14's RESET row, charged through exactly the same engine
     * an instruction's cost is charged through: 40 clocks = 20 CCK,
     * minus the 8 CCK the four vector fetches already spent, is a
     * 12-CCK remainder. Reset ends at cck == 20.
     */
    status = am_bus_instruction_boundary(&machine->bus,
                                         (uint16_t)AM_MACHINE_RESET_SEQUENCE_CLOCKS,
                                         &machine->memory);
    if (status != AM_OK) {
        return status;
    }
    /*
     * R0519 (ADR-0067 D3 (iv)) - every pending record (the reset-closed one
     * included) and the open prefix, processed and delivered, on both
     * schedules; then the two capacity flags (the reset appends, the ring).
     */
    am_bus_paula_sync(&machine->bus);
    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;
}

static am_status_t machine_step(am_machine_t *machine);

/*
 * R0519 (ADR-0067 D3 (ii)) - THE END OF EVERY SUCCESSFUL STEP, on the host
 * schedule: Paula processes the open record's entries appended so far and the
 * bus delivers them, so every tap's sample reaches the sink by the end of the
 * step that executed the tap - the Reference's timing, which the exporter's
 * field partition (refexport.c) and the board's per-field audio controller
 * (ADR-0056 A3.5) both rest on. The always-paid cost is the three compares of
 * machine_paula_idle. A failed step returns before this (its samples wait for
 * the next delivery point). The deferred schedule skips it (am_machine_line's
 * boundary processes - R0520: am_machine_line_advance's). The two capacity flags are returned here too: the
 * RESET instruction's appends (ADR-0067 D2) and Paula's ring.
 */
static int machine_paula_idle(const am_machine_t *m)
{
    return m->paula.cursor.serial == m->bus.den_serial
        && m->paula.cursor.entry == m->bus.den_recs[m->bus.den_open].pa_n
        && m->paula.samples_produced == m->bus.paula_ring_r;
}

/*
 * R0520 (ADR-0068 D1) - THE MERGE, one implementation for both schedules: the
 * wait to S+k-2, then the accumulators up to S+k-2, each bit admitted only if
 * produced after the last reset (ADR-0066 D4, Erratum E1), ORed into the live
 * CLXDAT and into the accumulated mask the next barrier hashes. Called from
 * the step's boundary on the host schedule and from am_machine_line_advance
 * on the deferred schedule - one merge site per schedule.
 */
static void machine_merge(am_machine_t *machine, uint64_t s_first, uint64_t k)
{
    am_den_key_t keys[16];
    unsigned b;
    uint64_t upto = (s_first + k) - 2u;   /* S+k-2 */
    uint16_t pre, mask = 0u;

    am_bus_den_wait(&machine->bus, upto);
    pre = am_denise_take_merge(&machine->denise, upto, keys);
    for (b = 0u; b < 16u; b++) {
        if ((pre & (1u << b)) && keys[b] > machine->bus.den_last_reset_key) mask = (uint16_t)(mask | (1u << b));
    }
    machine->chipset.clxdat = (uint16_t)(machine->chipset.clxdat | mask);
    machine->chipset.clx_merged = (uint16_t)(machine->chipset.clx_merged | mask);
}

am_status_t am_machine_step(am_machine_t *machine)
{
    am_status_t status;

    /* R0520 (ADR-0068 D1): the step's close counters start from zero (a count
     * left by am_bus_elapse outside a step, or by a reset between steps, is
     * discarded here); am_bus_reset never touches them */
    if (machine != NULL) {
        machine->bus.step_close_first = 0u;
        machine->bus.step_close_k = 0u;
        machine->bus.step_close_any = 0u;
    }
    status = machine_step(machine);
    if (status != AM_OK) {
        return status;
    }
    if (!machine->bus.den_defer && !machine_paula_idle(machine)) {
        am_bus_paula_sync(&machine->bus);
    }
    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {
        return AM_ERROR_CAPACITY;
    }
    /* R0520 (ADR-0068 D1): the boundary's machine-side duties, on the host
     * schedule, at the end of the step that closed the line(s) - for every
     * driver. The deferred schedule keeps them in am_machine_line_advance. */
    if (!machine->bus.den_defer) {
        if (machine->bus.step_close_k > 0u) {
            machine_merge(machine, machine->bus.step_close_first, machine->bus.step_close_k);
        }
        if (machine->bus.step_close_any) {
            am_bus_deliver_rows(&machine->bus);   /* the bus delivers at every boundary (ADR-0066 D3 as amended) */
        }
    }
    return AM_OK;
}

static am_status_t machine_step(am_machine_t *machine)
{
    am_status_t status;
    am_status_t settle_status;
    uint16_t kind;
    uint8_t level;
    int present;
    int taken;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * ADR-0013 Decision 2's three clauses, complete from R0353. See
     * am_machine.h for the full definition and for every disclosed
     * posture this implements.
     *
     * (1) The bus-cycle accounting starts from zero (ADR-0015
     *     Decision 5). It is zeroed HERE, ahead of the poll, because
     *     clause (ii)'s entry performs real bus cycles and is charged
     *     through exactly the same boundary as clause (iii) - one
     *     charging path, no special case. Zeroing at the START of the
     *     step, not only at a successful boundary, is also what makes a
     *     FAILED step deterministic on retry: the same work is
     *     attempted again and charges the same time again, instead of
     *     accumulating the previous attempt's cycles.
     */
    machine->bus.cpu_word_cycles = 0u;

    /*
     * (2) THE BOUNDARY POLL, at the START of the step - the MC68000
     *     samples interrupts "between instruction executions" (User's
     *     Manual Sec 6.3.2), and the sample is taken at the boundary
     *     CCK (H-7's convention, unchanged and still a hypothesis: the
     *     sample point within the last bus cycle, Figure 5-11, is not
     *     legible in the sources on hand).
     *
     *     EXCEPTION PRIORITY (Table 6-3), documented where the poll
     *     lives: at a boundary the only externally pending exception is
     *     the interrupt. The instruction's own exceptions - Address
     *     Error, TRAP, Privilege Violation, Divide by Zero - arise
     *     INSIDE clause (iii) and publish through the central
     *     publisher, so they are never simultaneously pending with
     *     this one. There is nothing to arbitrate until a SECOND
     *     boundary-pending source exists, and inventing an arbiter for
     *     a one-element set would be machinery without a case to decide
     *     (Manifest Sec 6.5). THE OBLIGATION TO REVISIT IS NAMED HERE,
     *     where it will be needed: the Custom Chipset milestone brings
     *     Paula, hence real sources; whoever adds a second
     *     boundary-pending source (trace, or an external reset) must
     *     implement Table 6-3's ordering at this point and must not
     *     assume this code already does.
     *
     *     R0407 CHECKED THAT TRIGGER AND DID NOT TRIP IT (ADR-0023 D7,
     *     finding F-19): Paula's arrival brings real interrupt SOURCES,
     *     and the expansion connector brings a second driver of the same
     *     three wires - but both compose into the one boundary-pending
     *     exception this poll already handles. The set is still
     *     one-element; the obligation above stands, unconsumed.
     */
    status = am_chipset_ipl(&machine->chipset, &level);
    if (status != AM_OK) {
        return status; /* nothing has moved yet: no time charged, no state touched */
    }

    /*
     *     THE COMPOSITION, R0407 (ADR-0023 Decision 4, convention
     *     CC-9). Two drivers share IPL2-IPL0: Paula, whose derived level
     *     the accessor above reports, and the EXPANSION CONNECTOR, whose
     *     drive "does not pass through the 4703 interrupt controller
     *     circuitry" (RKM node0305) and therefore lives on the bus
     *     rather than in the chipset. What the CPU sees is the two
     *     composed - the bitwise OR of their 3-bit encodings, the
     *     wired-lines reading.
     *
     *     COMPOSED HERE, AT THE READ POINT, AND NOWHERE ELSE. Not at
     *     either derivation point: composing eagerly would make the
     *     stored level stale for exactly one step whenever a driver
     *     changed between two steps, which is a real defect and not a
     *     theoretical one - the Gate 2 reviewer measured the eager shape
     *     at 31 broken assertions in the R0353 suite and this one at 1.
     *     Composing two already-eager values at a read is not caching
     *     (ADR-0023 Alternative B, rejected narrowly).
     *
     *     The disclosed consequences of OR - level 7 synthesisable from
     *     two sub-7 drivers, and a held 7 masking Paula - are recorded
     *     at am_bus_t::external_ipl, where the field a future driver
     *     would write is declared.
     */
    level = (uint8_t)(level | machine->bus.external_ipl);

    /*
     *     THE LEVEL-7 EDGE RULE. Level 7 is presented only on a
     *     TRANSITION to it: hardware generates a level 7 interrupt
     *     "each time the interrupt request level changes from some
     *     lower level to level 7" (Sec 6.3.2), so a HELD 7 must not
     *     retrigger - NMI is edge-sensitive. Levels 1-6 are
     *     level-sensitive and are presented every step; the CPU's own
     *     mask gating decides them, inside the primitive, on CPU-owned
     *     state, which is where real hardware decides it.
     *
     *     The history is then updated with what was PRESENTED ON THE
     *     PINS - unconditionally, whether or not it reached the CPU and
     *     whether or not the CPU took it. That is what makes a
     *     withdrawal (7 -> 0) arm the next rise as a genuine edge.
     *
     *     R0407: both mechanics operate on the COMPOSED level and are
     *     otherwise unchanged - the wires are what the CPU samples, so
     *     the history records the wires. A 7 reached by composition is a
     *     7 in every respect, including not retriggering while it is
     *     held (ADR-0023 D4's consequence (ii)).
     */
    present = (level != 7u) || (machine->bus.prev_ipl != 7u);
    machine->bus.prev_ipl = level;

    if (present) {
        taken = 0;
        status = am_cpu_request_autovector_interrupt(&machine->cpu, &machine->memory,
                                                     level, &taken);
        if (status != AM_OK) {
            /*
             * ADR-0015 Decision 6's failure contract, unchanged and
             * applied to the entry exactly as it is applied to an
             * instruction: no remainder is charged, and every
             * already-granted cycle stays charged - a grant that
             * happened cannot be uncharged.
             */
            settle_status = am_bus_settle(&machine->bus, &machine->memory);
            if (settle_status != AM_OK) {
                return settle_status;
            }
            return status;
        }
        if (taken) {
            /*
             * (3) CLAUSE (ii): the entry IS the whole step. Its frame
             *     pushes and vector read already ran as timed bus
             *     cycles through the six accessors - nothing new was
             *     wired for them - and, since R0451 (ADR-0024 A1), so
             *     did its interrupt ACKNOWLEDGE, one ESYNC cycle at the
             *     entry's start through the seventh timed entry,
             *     am_memory_iack_cycle. Nothing new is wired here for
             *     that either: the boundary now charges the remainder
             *     of what the entry PUBLISHED, read from
             *     last_instruction_timing.n exactly as clause (iii)
             *     reads it. The published value is Table 8-14's
             *     Interrupt 44(5/3) - convention X-C7 until R0451, kind
             *     EXACT since (X-C7 discharged) - and the remainder is
             *     computed from the NOMINAL granted time, so the
             *     acknowledge's E wait composes on top of the cell
             *     exactly as a CIA access's does (ADR-0024 D4): 20 +
             *     dur CCK plus any slot wait. Charging the published
             *     value as published is ADR-0013 Decision 3(c), never a
             *     discount applied here.
             */
            return am_bus_instruction_boundary(&machine->bus,
                                               machine->cpu.last_instruction_timing.n,
                                               &machine->memory);
        }
    }

    if (machine->cpu.stopped) {
        /*
         * (4) CLAUSE (i): one colour clock. A stopped CPU is never
         *     offered an instruction, and it leaves the stopped state
         *     only through clause (ii) above - which is why ADR-0012
         *     required a stopped state and a polling loop to arrive in
         *     the same Release: both halves are in this one function.
         *
         *     The flag is READ here and written nowhere in this file.
         *     Its two writers are handle_stop and
         *     am_cpu_request_autovector_interrupt, both inside the CPU
         *     module (Manifest Sec 15.6, ADR-0015 Decision 10).
         *
         *     R0410 (ADR-0026 D4): THIS SITE PASSES THE STORAGE VIEW
         *     LIKE THE OTHER SEVEN, and it is the one a reader would be
         *     most tempted to leave NULL - nothing is executing, so
         *     nothing seems to need memory. Left NULL, bitplane DMA
         *     would go dark for the whole of every STOP: a hole whose
         *     length is decided by the guest program, which is the
         *     worst kind of fidelity hole there is. The machine is not
         *     stopped, only the CPU is.
         */
        return am_bus_elapse(&machine->bus, 1u, &machine->memory);
    }

    /* (5) CLAUSE (iii), exactly as R0352 built it, with R0406's
     *     read-only consumption of the RESET pulse appended to its
     *     success path. */
    AM_ENGINE_PROF_BEGIN(CPU, 0u)
    status = am_cpu_execute_instruction(&machine->cpu, &machine->memory);
    AM_ENGINE_PROF_END(CPU)
    if (status != AM_OK) {
        /*
         * ADR-0015 Decision 6: the step returns THAT status, charges no
         * remainder, and leaves every already-granted cycle charged -
         * settling here pays the last grant's own colour clocks,
         * because a grant that happened cannot be uncharged.
         *
         * The settle's own status is checked rather than discarded (the
         * coding standard's no-silent-failure rule). It can only fail
         * on a machine whose clock itself is broken - in which case the
         * cycles are NOT charged and Decision 6's contract cannot be
         * honoured, so reporting that failure is the only honest
         * answer. On any well-formed machine this branch is
         * unreachable and `status` is what the caller receives.
         */
        settle_status = am_bus_settle(&machine->bus, &machine->memory);
        if (settle_status != AM_OK) {
            return settle_status;
        }
        return status;
    }

    /*
     * (5b) THE RESET RE-ROUTE (R0406, ADR-0022 Decision 6, discharging
     *      ADR-0016 Decision 5). The instruction just executed may have
     *      pulsed the external RESET line; if it did, the peripherals
     *      it pulses are reset HERE, by the machine, because the
     *      machine is the component that has them.
     *
     *      node0171: "The 68000 RESET instruction works much like
     *      external reset or power on"; node0153 for what a RES pulse
     *      does to an 8520. The overlay is then RE-APPLIED FROM THE
     *      CHIP - am_cia_port_a_pin reads 1 because a reset CIA has
     *      DDRA = 0 and port A bit 0 sits on its passive pull-up - so
     *      after RESET the overlay is asserted AND CIA-A agrees that it
     *      is. Revision 1's divergent state, where the overlay was on
     *      while CIA-A said off and the next PRA write would silently
     *      drop the ROM mid-boot, is unreachable by construction.
     *
     *      R0407 (ADR-0023 Decision 6) EXTENDS THE CLAUSE AND NARROWS
     *      THE CODE. The same node0171 sentence governs Paula's
     *      registers: an external reset clears INTENA, INTREQ, the
     *      derived level and the edge detector's memory exactly as
     *      power-on does, because a power-on machine cannot hold
     *      INTENA=$C000 with a latched request and neither can a
     *      post-RESET one. Rather than adding a third reach INTO the
     *      chipset, the two am_cia_reset calls this clause used to make
     *      are replaced by ONE am_chipset_reset: external reset resets
     *      the WHOLE chipset, and the machine stops selecting chip
     *      internals from outside the boundary (Manifest Sec 14.2 - the
     *      same discipline ADR-0023 D2 imposes on memory). Everything
     *      that follows, including the overlay re-derivation, is
     *      unchanged.
     *
     *      am_bus_t::external_ipl is deliberately NOT touched here. It
     *      is the expansion connector's, not the chipset's (Decision 4),
     *      and the RESET instruction does not reach across the
     *      connector; a MACHINE reset does clear it, in am_bus_reset,
     *      which is a different question with its own answer.
     *
     *      `reset_line` is READ here and written nowhere in this file,
     *      exactly like `stopped`: its two writers are handle_reset and
     *      am_cpu_execute_instruction, both inside the CPU module
     *      (Manifest Sec 15.6). It is a PULSE, not a level - it means
     *      "the instruction just executed pulsed RESET" and the CPU
     *      clears it when the next execution begins - so this clause
     *      consumes it by acting on it, never by clearing it.
     *
     *      Placed immediately after a successful execution and before
     *      the defensive contract below: the peripheral half of RESET
     *      is a real effect of an instruction that really ran, and must
     *      not be made conditional on the timing publication that
     *      follows.
     *
     *      The two failure exits are structurally unreachable on a
     *      composed machine (an initialized machine has an initialized
     *      chipset, hence two initialized CIAs, and an initialized
     *      memory), and are wired to ADR-0015 Decision 6's contract
     *      rather than discarded: settle what was granted, charge no
     *      remainder, report the status. R0407 leaves the two EXITS
     *      exactly where they were and lowers the FALLIBLE-OPERATION
     *      count on this path from three to two: the clause used to
     *      call am_cia_reset twice and am_memory_set_overlay once, and
     *      now calls am_chipset_reset once and am_memory_set_overlay
     *      once. (am_chipset_reset still performs the two CIA resets
     *      itself - they moved behind the boundary, they did not
     *      disappear.)
     */
    if (machine->cpu.reset_line) {
        am_bus_den_reset_instr(&machine->bus);   /* R0518 (ADR-0066 D1 (c)): the RESET instruction, at its clock */
        status = am_chipset_reset(&machine->chipset);
        if (status == AM_OK) {
            /*
             * R0462 (ADR-0061 D3.2) - DRESB-, AND ONLY THE MOTOR GOES
             * OFF: "External disk drives should respond to DRESB- by
             * shutting off their motor flip-flops" (node01AA), "All drive
             * motors turn off after system reset" (Table 8-5). The change
             * latch, the head and the diskette are untouched - a RESET
             * instruction moves no head and ejects nothing - which is
             * exactly why the drive is NOT chipset state (ADR-0023 D6
             * would have reset all three).
             *
             * AFTER am_chipset_reset, deliberately: CIA-B's reset makes
             * DDRB 0, so SEL0* reads high, and the drive's kept
             * `prev_pins` turns that into the run-ending edge it really
             * is. The track was already decoded here, so that second
             * decode finds nothing dirty and does nothing.
             *
             * R0467: it TAKES THE COLOUR CLOCK, because DRESB must
             * capture the rotation phase and disarm the schedule, which
             * needs next_boundary_cck - (now + 1); the drive no longer
             * has a clock of its own and this entry is handed neither the
             * chipset nor the bus (A1.2 item 7).
             *
             * This raises the clause's fallible-operation count from two
             * back to THREE (R0407 had lowered it from three to two), and
             * the new one cannot fail on a composed machine: am_drive_dresb
             * rejects only a NULL drive.
             */
            status = am_drive_dresb(&machine->drive, machine->timing.cck);
        }
        if (status == AM_OK) {
            /*
             * R0467 (ADR-0061 Amendment A1) - HOOK SITE B, AND IT IS NOT
             * OPTIONAL. The CIA reset just performed moves all five of
             * DF0's pins to their pull-ups WITH NO PRB OR DDRB WRITE
             * (node0153: "The port pins are set as inputs and port
             * registers to zero (although a read of the ports will return
             * all highs because of passive pull-ups)"), so hook site A -
             * which hangs off the register write - cannot see it.
             *
             * Without this call a RESET taken while DF0 is selected would
             * leave `prev_pins` saying "selected" until the guest's next
             * PRB write, and D5.2's run end on SEL0* rising would FIRE
             * LATE. That is the exact defect this release was opened to
             * avoid, and test_disk_drive.c's site-B case fails without it.
             *
             * It follows am_drive_dresb so the drive has already stopped
             * its motor and captured its phase when the edge arrives.
             *
             * THE CLAUSE'S FALLIBLE-OPERATION COUNT IS THEREFORE FOUR,
             * not three. The new operation cannot fail on a composed
             * machine: am_bus_drive_pins_event rejects nothing there.
             */
            status = am_bus_drive_pins_event(&machine->bus);
        }
        if (status == AM_OK) {
            status = am_memory_set_overlay(&machine->memory,
                                           am_cia_port_a_pin(&machine->chipset.cia_a, 0u));
        }
        if (status != AM_OK) {
            settle_status = am_bus_settle(&machine->bus, &machine->memory);
            if (settle_status != AM_OK) {
                return settle_status;
            }
            return status;
        }
    }

    /*
     * (6) The charging engine's defensive contract (ADR-0015 Decision
     *     5(i)). An execution that succeeded but published no usable
     *     cost would otherwise become a silent zero-cost instruction,
     *     and the clock would drift with nothing to say so. It is
     *     STRUCTURALLY UNREACHABLE today - all 1,165 dispatch rows
     *     publish - and exists so that a future Release adding an
     *     ungated row is caught by a failing test rather than by a
     *     drifting clock. Refusing to charge is disclosed; guessing a
     *     cost would not be (Manifest Sec 6.4).
     */
    kind = machine->cpu.last_instruction_timing.kind;
    if (kind == (uint16_t)AM_CPU_TIMING_KIND_NONE
        || kind == (uint16_t)AM_CPU_TIMING_KIND_UNAVAILABLE) {
        settle_status = am_bus_settle(&machine->bus, &machine->memory);
        if (settle_status != AM_OK) {
            return settle_status;
        }
        return AM_ERROR_INVALID_ARGUMENT;
    }

    /*
     * (7) The boundary charge. MAXIMUM and CONVENTION values are
     *     charged exactly as published (ADR-0013 Decision 3(c)) - the
     *     kind above is a disclosure to the reader, never a discount
     *     applied here.
     */
    return am_bus_instruction_boundary(&machine->bus,
                                       machine->cpu.last_instruction_timing.n,
                                       &machine->memory);
}

am_status_t am_machine_shutdown(am_machine_t *machine)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * R0462 (ADR-0061 D3.2) - THE DRIVE IS FLUSHED FIRST: a dirty track
     * is decoded into the medium, so a machine shut down with a guest's
     * write still in the track buffer loses nothing. This is the only
     * work am_machine_shutdown has ever had to do, and it is here because
     * a caller's next act is usually to write the image back.
     */
    (void)am_drive_flush(&machine->drive);

    machine->initialized = 0;
    return AM_OK;
}

/*
 * R0436 (ADR-0044 D2) - the display-sink wiring, the E3 site. It forwards
 * to am_bus_display_attach because the sink field is the bus's (the bus
 * owns the per-CCK loop that invokes it); the machine layer is where the
 * platform reaches it, so the bus field stays private and ADR-0015's
 * "one wiring site" principle holds for the display half too. No engine
 * (chipset/cpu/timing) is touched. A NULL machine or one not yet
 * composed is rejected before the bus is consulted.
 */
am_status_t am_machine_attach_display_sink(am_machine_t *machine,
                                           const am_display_sink_t *sink)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_bus_display_attach(&machine->bus, sink);
}

am_status_t am_machine_detach_display_sink(am_machine_t *machine)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_bus_display_detach(&machine->bus);
}

/*
 * R0438 (ADR-0046 D2) - the audio-sink wiring, the E3 site. It forwards to
 * am_bus_audio_attach because the sink field is the bus's (the bus owns the
 * per-CCK loop that taps it); the machine layer is where the platform
 * reaches it, so the bus field stays private and ADR-0015's "one wiring
 * site" principle holds for the audio half too. No engine (chipset/cpu/
 * timing) is touched. A NULL machine or one not yet composed is rejected
 * before the bus is consulted.
 */
am_status_t am_machine_attach_audio_sink(am_machine_t *machine,
                                         const am_audio_sink_t *sink)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_bus_audio_attach(&machine->bus, sink);
}

am_status_t am_machine_detach_audio_sink(am_machine_t *machine)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_bus_audio_detach(&machine->bus);
}

/*
 * R0462 (ADR-0061 D6, D5.4) - THE DISKETTE'S THREE ENTRIES, the E3 site
 * for storage. Each forwards to the drive, exactly as the four sink
 * entries above forward to the bus: the platform reaches the drive
 * THROUGH the machine, and am_drive_t's fields stay the drive's
 * (Manifest §15.6). No engine is touched, and a NULL or uncomposed
 * machine is rejected before the drive is consulted.
 */
am_status_t am_machine_disk_insert(am_machine_t *machine,
                                   am_disk_medium_t *medium)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_drive_insert(&machine->drive, medium);
}

am_status_t am_machine_disk_eject(am_machine_t *machine)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_drive_eject(&machine->drive);
}

am_status_t am_machine_disk_writes_quiet(const am_machine_t *machine,
                                         int *out_quiet,
                                         uint64_t *out_last_write_cck,
                                         uint32_t *out_generation)
{
    am_status_t status;
    int writing = 0;
    int pending = 0;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * THE CONTROLLER IS ASKED HERE AND THE ANSWER IS HANDED DOWN, rather
     * than the drive reaching for it: the predicate has two halves owned
     * by two components - "is a write still outstanding in Paula?" is the
     * chipset's, "is the track buffer dirty?" is the drive's - and each
     * is read from its owner. That is also what keeps am_drive.c free of
     * any chipset field read (D4.4).
     *
     * `pending` ignores READ words in the FIFO (ADR-0031 A1), so a read
     * held up by DMACON cannot keep writes-quiet false.
     */
    status = am_chipset_disk_write_state(&machine->chipset, &writing, &pending);
    if (status != AM_OK) {
        return status;
    }
    return am_drive_writes_quiet(&machine->drive, pending, out_quiet,
                                 out_last_write_cck, out_generation);
}


/* ------------------------------------------------------------------------
 * R0517 - the line loop and its barrier (am_machine.h: the contract).
 * ------------------------------------------------------------------------ */

uint64_t am_line_fnv1a64(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

static am_line_t *g_line_attached;   /* process-wide, like the taps it owns */

static void line_mem_tap(void *ctx, int kind, uint32_t offset, uint8_t value)
{
    am_line_t *line = (am_line_t *)ctx;
    uint8_t rec[6];
    rec[0] = (uint8_t)kind;
    rec[1] = (uint8_t)(offset >> 16); rec[2] = (uint8_t)(offset >> 8); rec[3] = (uint8_t)offset;
    rec[4] = value; rec[5] = 0u;
    line->stream_hash = am_line_fnv1a64(line->stream_hash, rec, sizeof rec);
    line->writes++;
}

static void line_drive_tap(void *ctx, uint32_t medium_offset, const uint8_t *bytes, uint32_t len)
{
    am_line_t *line = (am_line_t *)ctx;
    uint8_t rec[5];
    rec[0] = 0xD5u;
    rec[1] = (uint8_t)(medium_offset >> 24); rec[2] = (uint8_t)(medium_offset >> 16);
    rec[3] = (uint8_t)(medium_offset >> 8); rec[4] = (uint8_t)medium_offset;
    line->stream_hash = am_line_fnv1a64(line->stream_hash, rec, sizeof rec);
    line->stream_hash = am_line_fnv1a64(line->stream_hash, bytes, len);
}

am_status_t am_line_attach(am_machine_t *machine, am_line_t *line)
{
    if (machine == NULL || line == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /* R0520 (ADR-0068 D1): the taps are process-wide - refused while any
     * line holds them, so at most one machine per process is attached */
    if (g_line_attached != NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    line->line_index = machine->bus.den_serial;   /* R0518: the serial, not cck/227 */
    line->stream_hash = AM_LINE_FNV_INIT;
    line->barrier_hash = AM_LINE_FNV_INIT;
    line->lines_ended = 0u;
    line->steps = 0u;
    line->barriers = 0u;
    line->writes = 0u;
    g_line_attached = line;
    am_memory_set_write_tap(line_mem_tap, line);
    am_drive_set_write_tap(line_drive_tap, line);
    /* R0520 (ADR-0068 D1): attached - the bus retains closed records from
     * here; and, by definition, nothing an earlier attachment left is hashed
     * by this one: the FIFO (records left by a detach between the two phases,
     * or by a CAPACITY return), the reset-only digest list and the mask */
    machine->line_attached = 1u;
    machine->bus.den_retain = 1u;
    machine->bus.den_closed_head = machine->bus.den_closed_tail;
    machine->n_reset_digests = 0u;
    machine->chipset.clx_merged = 0u;
    return AM_OK;
}

am_status_t am_line_detach(am_machine_t *machine, am_line_t *line)
{
    /* R0520 (ADR-0068 D1): matched against the taps' owner only, so a line
     * can be detached even after its machine was cleared by memset */
    if (line == NULL || g_line_attached != line) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    am_memory_set_write_tap(NULL, NULL);
    am_drive_set_write_tap(NULL, NULL);
    g_line_attached = NULL;
    if (machine != NULL) {
        machine->line_attached = 0u;
        machine->bus.den_retain = 0u;
    }
    return AM_OK;
}

/* R0520 (ADR-0068 D1): the line phases require the machine's attached line */
static int line_is_attached(const am_machine_t *machine, const am_line_t *line)
{
    return machine->line_attached && g_line_attached == line;
}

/*
 * The barrier's hash for one ended line (specs/line_loop.md, "the hash"):
 * the line index, the write stream since the previous barrier, the timing,
 * the 68000's registers, the chipset's and the drive's scalars. Fields are
 * hashed BY NAME, never as struct bytes, so no padding enters the hash.
 */
static void line_barrier(am_machine_t *m, am_line_t *line, const am_den_closed_t *rec, uint16_t mask)
{
    uint64_t h = AM_LINE_FNV_INIT;
    const am_cpu_t *c = &m->cpu;
    const am_chipset_t *cs = &m->chipset;
    const am_drive_t *d = &m->drive;
    uint32_t stopped = (uint32_t)c->stopped, reset_line = (uint32_t)c->reset_line;
    uint32_t blt_busy = (uint32_t)cs->blt_busy;
    uint32_t drive_scalars = ((uint32_t)d->cyl << 24) | ((uint32_t)d->side << 16) | ((uint32_t)d->motor << 8) | (uint32_t)d->trk_dirty;
    unsigned i;

#define LH(x) h = am_line_fnv1a64(h, &(x), sizeof (x))
    LH(rec->serial);
    for (i = 0u; i < m->n_reset_digests; i++) { LH(m->reset_digests[i]); }   /* reset-only records of lower serials, Denise's
                                                                             * then Paula's digest each (ADR-0066 D6, ADR-0067 D4) */
    LH(rec->digest);                                                    /* the record's digest, by named field          */
    LH(rec->paula_digest);                                              /* R0519: Paula's list's digest (ADR-0067 D4)  */
    LH(mask);                                                           /* the post-filter collision mask (first barrier; R0520: accumulated, chipset.clx_merged) */
    LH(line->stream_hash);
    LH(m->timing.cck); LH(m->timing.hpos); LH(m->timing.vpos); LH(m->timing.frame);
    LH(c->d); LH(c->a); LH(c->usp); LH(c->ssp); LH(c->pc); LH(c->sr); LH(stopped); LH(reset_line);
    LH(cs->intena); LH(cs->intreq); LH(cs->dmacon); LH(cs->cop_pc); LH(blt_busy); LH(cs->clxdat);
    LH(drive_scalars);
#undef LH
    m->n_reset_digests = 0u;            /* hashed: the persistent list empties (ADR-0067 D4) */
    line->barrier_hash = h;
    line->stream_hash = AM_LINE_FNV_INIT;
    line->barriers++;
    line->line_index = rec->serial;
    if (line->on_barrier != NULL) {
        line->on_barrier(line->on_barrier_ctx, rec->frame, rec->vpos, rec->serial, h);
    }
}

am_status_t am_machine_line_advance(am_machine_t *machine, am_line_t *line)
{
    uint64_t start_serial, s_first = 0u;
    uint32_t steps = 0u;
    unsigned q, k = 0u, n_fifo;

    if (machine == NULL || line == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!line_is_attached(machine, line)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /* R0518 (ADR-0066 D6): the loop runs over the bus's line SERIAL, which a
     * machine reset never rewinds; steps until the open serial changes. On
     * the host schedule the last step has already run the boundary's duties
     * (R0520, ADR-0068 D1). */
    start_serial = machine->bus.den_serial;
    do {
        am_status_t st = am_machine_step(machine);
        if (st != AM_OK) {
            return st;
        }
        steps++;
    } while (machine->bus.den_serial == start_serial);
    line->steps = steps;
    if (!machine->bus.den_defer) {
        return AM_OK;
    }
    /* The deferred schedule (test-only, R0518 rendering R3) keeps its
     * boundary here, unchanged in content (ADR-0068 D1, ADR-0067 D3). */
    if (machine->bus.den_closed_overflow) {
        return AM_ERROR_CAPACITY;
    }
    /* R0519 (ADR-0067 D3): on the deferred schedule Paula processes here,
     * unconditionally (even when the boundary closes only a reset-only
     * record) - every closed record, then the open prefix, each record's
     * samples delivered before the next, and before any row the wait below
     * delivers. */
    am_bus_paula_sync(&machine->bus);
    if (machine->paula.ring_overflow) {
        return AM_ERROR_CAPACITY;
    }
    /* The boundary closes serials S..S+k-1 (the non-reset-only records in
     * the FIFO). The wait: Denise has processed every serial <= S+k-2. The
     * merge, once, before the first barrier (D4). */
    n_fifo = am_bus_den_closed_count(&machine->bus);
    for (q = 0u; q < n_fifo; q++) {
        const am_den_closed_t *e = &machine->bus.den_closed[(machine->bus.den_closed_head + q) % machine->bus.den_closed_cap];
        if (!e->reset_only) { if (k == 0u) s_first = e->serial; k++; }
    }
    if (k > 0u) {
        machine_merge(machine, s_first, k);
    }
    am_bus_deliver_rows(&machine->bus);   /* the bus delivers at every boundary (D3) */
    return AM_OK;
}

am_status_t am_machine_line_barriers(am_machine_t *machine, am_line_t *line)
{
    int first = 1;
    am_den_closed_t c;

    if (machine == NULL || line == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!line_is_attached(machine, line)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    line->lines_ended = 0u;
    /* One barrier per non-reset-only serial, in order; a reset-only record's
     * two digests enter the next barrier's hash (ADR-0066 D6, ADR-0067 D4) -
     * in the next call's first barrier when this call has none left. R0519
     * (R-DN7): the list lives in am_machine_t and persists across calls (a
     * digest popped after the call's last barrier was discarded), and a full
     * list is AM_ERROR_CAPACITY with the record left in the FIFO (digests
     * past 64 were dropped silently). R0520 (ADR-0068 D1): the first barrier
     * hashes the mask the boundaries accumulated since the last barrier, and
     * clears it. */
    while (am_bus_den_closed_count(&machine->bus) != 0u) {
        const am_den_closed_t *head = &machine->bus.den_closed[machine->bus.den_closed_head];
        if (head->reset_only && machine->n_reset_digests + 2u > AM_MACHINE_RESET_DIGESTS) {
            return AM_ERROR_CAPACITY;
        }
        (void)am_bus_den_closed_pop(&machine->bus, &c);
        if (c.reset_only) {
            machine->reset_digests[machine->n_reset_digests++] = c.digest;
            machine->reset_digests[machine->n_reset_digests++] = c.paula_digest;
            continue;
        }
        line_barrier(machine, line, &c, first ? machine->chipset.clx_merged : 0u);
        if (first) {
            machine->chipset.clx_merged = 0u;
        }
        first = 0;
        line->lines_ended++;
    }
    return AM_OK;
}

/* R0520 (ADR-0068 D2): the line call is its two phases in sequence */
am_status_t am_machine_line(am_machine_t *machine, am_line_t *line)
{
    am_status_t st = am_machine_line_advance(machine, line);

    if (st != AM_OK) {
        return st;
    }
    return am_machine_line_barriers(machine, line);
}

/* R0520 (ADR-0068 D5): the line watch (am_machine.h) */
void am_line_watch_init(am_line_watch_t *w, const am_machine_t *m)
{
    w->serial = m->bus.den_serial;
    w->frame = m->timing.frame;
}

unsigned am_line_watch_step(am_line_watch_t *w, const am_machine_t *m)
{
    unsigned r = 0u;

    if (m->bus.den_serial != w->serial) {
        r = AM_LINE_WATCH_LINE;
        if (m->timing.frame != w->frame) {
            r |= AM_LINE_WATCH_FIELD;
        }
    }
    w->serial = m->bus.den_serial;
    w->frame = m->timing.frame;
    return r;
}

void am_line_watch_rebase(am_line_watch_t *w, const am_machine_t *m)
{
    am_line_watch_init(w, m);
}


/* R0518 (ADR-0066 R-DN2): test-only continuation and row reader (am_machine.h). */
am_status_t am_machine_denise_continue(am_machine_t *machine)
{
    am_den_record_t *rec;
    if (machine == NULL) return AM_ERROR_INVALID_ARGUMENT;
    if (!machine->initialized) return AM_ERROR_NOT_INITIALIZED;
    rec = &machine->bus.den_recs[machine->bus.den_open];
    if (rec == NULL || rec->closed) return AM_OK;
    /* up to the last clock the bus process has ticked (den_hpos), never the
     * beam's next clock: that clock's ENGINE entries do not exist yet */
    return am_denise_continue(&machine->denise, rec, (unsigned)machine->chipset.den_hpos);
}

am_status_t am_machine_last_row(const am_machine_t *machine, am_display_line_t *out)
{
    if (machine == NULL || out == NULL) return AM_ERROR_INVALID_ARGUMENT;
    if (!machine->initialized) return AM_ERROR_NOT_INITIALIZED;
    return am_denise_last_row(&machine->denise, out) ? AM_OK : AM_ERROR_INVALID_ARGUMENT;
}

int am_chipset_state_equal(const am_chipset_t *a, const am_chipset_t *b)
{
    size_t off = offsetof(am_chipset_t, den_rec);
    size_t after = off + sizeof(a->den_rec);
    if (a == NULL || b == NULL) return 0;
    return memcmp(a, b, off) == 0
        && memcmp((const unsigned char *)a + after, (const unsigned char *)b + after, sizeof(*a) - after) == 0;
}
