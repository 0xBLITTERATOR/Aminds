#include "aminds/am_machine.h"
#include <stddef.h>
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

    /*
     * The order is ADR-0015 Decision 9's, and every position in it is
     * load-bearing - see am_machine.h for the full statement.
     */
    status = am_timing_reset(&machine->timing);
    if (status != AM_OK) {
        return status;
    }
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
    return am_bus_instruction_boundary(&machine->bus,
                                       (uint16_t)AM_MACHINE_RESET_SEQUENCE_CLOCKS,
                                       &machine->memory);
}

am_status_t am_machine_step(am_machine_t *machine)
{
    am_status_t status;
    am_status_t settle_status;
    uint16_t kind;
    uint8_t level;
    uint64_t sample;   /* R0563 (ADR-0023 A2): the 68000's sample CCK */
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
     * (1b) THE TRACE ENTRY, R0565 (ADR-0087 D4, RATIFIED 2026-11-22;
     *      convention CC-48 (2)): when the instruction the previous step
     *      executed began with SR.T set and was not dropped (D2, D8), THIS
     *      STEP IS ITS TRACE - "After the execution of the instruction is
     *      complete and before the start of the next instruction, exception
     *      processing for a trace begins" (UM 6.3.8) - and it is taken
     *      BEFORE the boundary poll below, because "Within group 1, trace
     *      has priority over external interrupts" (UM 6.2.3): a pending
     *      interrupt is taken at the next step's poll, its frame above the
     *      trace frame, and its handler returns to the trace handler.
     *      Placed immediately after clause (1)'s zeroing, so the trace step
     *      never charges the previous step's word cycles to its own
     *      boundary. The entry's vector read and pushes are timed bus cycles
     *      (CC-41's next sample is its last, D5); the boundary charges the
     *      published Trace 34(4/3) exactly as clause (ii) charges the
     *      interrupt's cell; the step-end stamp follows (R0563 D-A2.2). A
     *      failure follows clause (ii)'s contract: settle, return the
     *      status; am_cpu_take_trace left the trace pending, so the next
     *      step retries it. The flag is READ here and written nowhere in
     *      this file: the CPU module is its only writer (Sec 15.6).
     */
    if (machine->cpu.trace_pending) {
        status = am_cpu_take_trace(&machine->cpu, &machine->memory);
        if (status != AM_OK) {
            settle_status = am_bus_settle(&machine->bus, &machine->memory);
            if (settle_status != AM_OK) {
                return settle_status;
            }
            return status;
        }
        status = am_bus_instruction_boundary(&machine->bus,
                                             machine->cpu.last_instruction_timing.n,
                                             &machine->memory);
        machine->bus.cpu_req_end = machine->timing.cck;   /* R0563 (ADR-0023 A2, D-A2.2): the step-end stamp */
        return status;
    }

    /*
     * (2) THE BOUNDARY POLL, at the START of the step - the MC68000
     *     samples interrupts "between instruction executions" (User's
     *     Manual Sec 6.3.2); Figure 5-11 (UM p.5-10) places the sample
     *     at the falling edge that ends S4 of the instruction's LAST BUS
     *     CYCLE. R0563 (ADR-0023 Amendment A2, convention CC-41): for a
     *     level a REGISTER WRITE changed, the sample is the request CCK
     *     of that last bus cycle and a write is not seen before its CCK
     *     + 3; for a level a chipset EVENT changed, the sample stays the
     *     boundary CCK (H-7 restated). The poll still runs exactly once
     *     per boundary, at the step's start (ADR-0012, ADR-0013 D2).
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
     *     [R0565 (ADR-0087 D4): DISCHARGED FOR TRACE - a pending trace is
     *     the step's clause (1b) above, taken before this poll, so trace
     *     precedes the interrupt as Table 6-3 and UM 6.2.3 order them. The
     *     external reset stays named.]
     *
     *     R0407 CHECKED THAT TRIGGER AND DID NOT TRIP IT (ADR-0023 D7,
     *     finding F-19): Paula's arrival brings real interrupt SOURCES,
     *     and the expansion connector brings a second driver of the same
     *     three wires - but both compose into the one boundary-pending
     *     exception this poll already handles. The set is still
     *     one-element; the obligation above stands, unconsumed.
     */
    /*
     *     THE SAMPLE CCK, R0563 (ADR-0023 Amendment A2, D-A2.2): the
     *     request CCK of the CPU's last bus cycle if the clock still
     *     reads the CCK the last executed step ended at; otherwise (a
     *     stopped CPU, the first step after a reset, a caller that moved
     *     the clock between steps) the poll's own CCK. The level is READ
     *     first and only THEN does the poll record its CCK, which also
     *     retires a finished window: the order is load-bearing (retiring
     *     first would drop a window this sample still needs, M14).
     */
    sample = (machine->bus.cpu_req_end == machine->timing.cck) ? machine->bus.cpu_req_cck
                                                                : machine->timing.cck;
    status = am_chipset_ipl_at(&machine->chipset, sample, &level);
    if (status != AM_OK) {
        return status; /* nothing has moved yet: no time charged, no state touched */
    }
    status = am_chipset_ipl_polled(&machine->chipset, machine->timing.cck);
    if (status != AM_OK) {
        return status; /* unreachable after the read above succeeded; no time charged */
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
            status = am_bus_instruction_boundary(&machine->bus,
                                                 machine->cpu.last_instruction_timing.n,
                                                 &machine->memory);
            machine->bus.cpu_req_end = machine->timing.cck;   /* R0563 (ADR-0023 A2, D-A2.2): the step-end stamp */
            return status;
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
         *     [R0565 (ADR-0087 D6): a third, am_cpu_take_trace - a STOP
         *     that began with T = 1 leaves the stopped state through
         *     clause (1b)'s trace entry, not through clause (ii).]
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
    status = am_bus_instruction_boundary(&machine->bus,
                                         machine->cpu.last_instruction_timing.n,
                                         &machine->memory);
    machine->bus.cpu_req_end = machine->timing.cck;   /* R0563 (ADR-0023 A2, D-A2.2): the step-end stamp */
    return status;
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
