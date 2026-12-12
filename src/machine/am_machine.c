#include "aminds/am_machine.h"
#include "aminds/am_present.h"   /* R0528 (ADR-0072): the log's `draining` word, read by the step and the reset */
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
#ifdef AM_EXT_DRIVES
/* R0570 (ADR-0020 Amendment A1 = ADR-0091 D2.2; his M3 a): the four PAL objects and NTSC, each with its external drives */
const am_machine_profile_t am_machine_profile_a500_pal = {
    AM_TIMING_STANDARD_PAL, 0u
};
const am_machine_profile_t am_machine_profile_a500_ntsc = {
    AM_TIMING_STANDARD_NTSC, 0u
};
const am_machine_profile_t am_machine_profile_a500_pal_df1 = {
    AM_TIMING_STANDARD_PAL, 1u
};
const am_machine_profile_t am_machine_profile_a500_pal_df1_df2 = {
    AM_TIMING_STANDARD_PAL, 2u
};
const am_machine_profile_t am_machine_profile_a500_pal_df1_df3 = {
    AM_TIMING_STANDARD_PAL, 3u
};
#else
const am_machine_profile_t am_machine_profile_a500_pal = {
    AM_TIMING_STANDARD_PAL
};
const am_machine_profile_t am_machine_profile_a500_ntsc = {
    AM_TIMING_STANDARD_NTSC
};
#endif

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
#ifdef AM_EXT_DRIVES
    if (profile->ext_drives > 3u) {
        return AM_ERROR_INVALID_ARGUMENT;   /* R0570 (spec 2.3): refused before the machine is touched */
    }
#endif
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
     * R0563 (ADR-0023 Amendment A3, D-A3.3; RATIFIED by Francesco
     * 2026-11-21) - and the chipset's own view of the same clock, for the
     * register-write note's CCK (CC-41's t_w) and for nothing else. THE
     * SAME CLOCK the bus ticks the chipset with (bus->timing above), which
     * is the precondition under which the note's CCK equals A2's stored
     * copy; the suites' machine_wiring_is_sound asserts the identity.
     */
    status = am_chipset_attach_clock(&machine->chipset, &machine->timing);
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
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D2.1, D4.1-D4.2; spec 3.2) - DF1-DF3, at the same single
     * wiring site, after DF0: every unit initialised as itself (a defined,
     * idle drive on its own select line, whether or not it is attached), and
     * DF1..DF(ext_drives) wired - consecutive from DF1 [INF: node0110's
     * daisy chain]. Wiring only here (ADR-0015 D8).
     */
    {
        unsigned u;

        for (u = 1u; u <= 3u; u++) {
            status = am_drive_init_unit(&machine->ext[u - 1u], u);
            if (status != AM_OK) {
                return status;
            }
        }
        for (u = 1u; u <= (unsigned)profile->ext_drives; u++) {
            status = am_bus_drive_attach_unit(&machine->bus, u, &machine->ext[u - 1u]);
            if (status != AM_OK) {
                return status;
            }
        }
    }
#endif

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
#ifdef AM_CORES
    /* R0541 (ADR-0080 D3.2 b, D4.1): the pool of AM_DEN_POOL records, used round-robin on every schedule. R0542 A1 (ADR-0081 A1 D18): the
     * queue uses AM_DEN_DEPTH of them - AM_DEN_POOL unless the build defines it (image W: 32) */
    status = am_bus_den_start(&machine->bus, &machine->denise, machine->den_rec, AM_DEN_DEPTH,
                              machine->den_closed, (unsigned)(sizeof machine->den_closed / sizeof machine->den_closed[0]));
#else
    status = am_bus_den_start(&machine->bus, &machine->denise, machine->den_rec, 2u,
                              machine->den_closed, (unsigned)(sizeof machine->den_closed / sizeof machine->den_closed[0]));
#endif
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

/*
 * R0528 (ADR-0072 D3 (b)): am_machine_reset is a wrapper over this body, as am_machine_step is over machine_step - the public function
 * runs the boundary's duty after the body: the presentation log's drain, so that the reset's rows and samples reach the sinks at the
 * reset's end, outside the clock. The body is the reset as it was (R0519's sync, the capacity flags) with the one refusal added: from
 * inside a sink callback of a logged machine (the log's drain is running) nothing is reset (D4).
 */
static am_status_t machine_reset(am_machine_t *machine)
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
    /* R0528 (ADR-0072 D4): nor from inside any sink callback of a logged machine (the log's drain is running) */
    if (machine->bus.paula_delivering || (machine->bus.pres != NULL && machine->bus.pres->draining)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
#ifdef AM_CORES
    am_bus_pres_entry(&machine->bus);   /* R0555 (ADR-0085 D4.5, D4.6 (b)): the reset is a driver read: the hold is released at its entry */
#endif

    /*
     * The order is ADR-0015 Decision 9's, and every position in it is
     * load-bearing - see am_machine.h for the full statement.
     */
    am_bus_den_machine_reset_begin(&machine->bus);   /* R0518: the reset-only record, stamped before the rewind */
#ifdef AM_CORES
    if (machine->bus.stall.name != 0u) {
        return AM_ERROR_WORKER_STALLED;   /* R0541 (ADR-0080 D8.4 site 3, D10.4): the reset's drain expired */
    }
#endif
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
#ifdef AM_EXT_DRIVES
    status = am_bus_drive_units_reset(&machine->bus);   /* R0570 (ADR-0091 D4.8): every attached drive, DF0 first; then the recompute */
#else
    status = am_drive_reset(&machine->drive);
#endif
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

am_status_t am_machine_reset(am_machine_t *machine)
{
    am_status_t status = machine_reset(machine);

    if (status == AM_OK) {
        am_bus_present(&machine->bus);   /* R0528 (ADR-0072 D3 (b)): after the capacity check, before the return: a failed reset drains nothing */
    }
    return status;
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
 * [R0520 (ADR-0068 D1) - THE MERGE at the step's boundary (machine_merge) - was here. R0555 (ADR-0085 D2.1, RATIFIED by Francesco
 * 2026-11-09): removed with its call at the step's end; collision bits enter CLXDAT at a read, am_bus_clx_read_sync (am_bus.c), the
 * merge's one call site. The deferred schedule's boundary keeps its replay (am_machine_line_advance) and merges nothing.]
 */
am_status_t am_machine_step(am_machine_t *machine)
{
    am_status_t status;

    /* R0528 (ADR-0072 D4): a step from inside a sink callback of a logged machine is refused and changes nothing */
    if (machine != NULL && machine->bus.pres != NULL && machine->bus.pres->draining) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
#ifdef AM_CORES
    /* R0541 (ADR-0080 D8.4 site 9, N-6): a step after am_machine_cores_stop is refused - the machine is being dismantled */
    if (machine != NULL && machine->bus.cores != NULL && !machine->bus.cores->started) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (machine != NULL) {
        machine->bus.step_wrapped = 0u;
        /* R0555 (ADR-0085 D4.5): a step driver reads after every step - the hold is released at the step's entry, unless the step is one
         * of a line advance's (the exporter reads after the advance) */
        if (machine->bus.pres != NULL && !machine->bus.pres->in_adv) {
            am_bus_pres_entry(&machine->bus);
        }
    }
#endif
    /* R0520 (ADR-0068 D1): the step's close counters start from zero (a count
     * left by am_bus_elapse outside a step, or by a reset between steps, is
     * discarded here); am_bus_reset never touches them */
    if (machine != NULL) {
        machine->bus.step_close_first = 0u;
        machine->bus.step_close_k = 0u;
        machine->bus.step_close_any = 0u;
    }
    status = machine_step(machine);
#ifdef AM_CORES
    if (machine != NULL && machine->bus.stall.name != 0u) {
        return AM_ERROR_WORKER_STALLED;   /* R0541 (ADR-0080 D10.4): the stall before the capacity status (a full-queue wait expired) */
    }
#endif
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
#ifdef AM_CORES
        if (machine->bus.den_cores) {
            /* R0541 (ADR-0080 D8.2 gate 3): Denise's latch (D4.7). R0555 (ADR-0085 D2.1, D3): no merge and no wrap wait at the step's end */
            status = am_bus_cores_step_end(&machine->bus);
            if (status != AM_OK) {
                return status;
            }
        }
#endif
        if (machine->bus.step_close_any) {
            am_bus_deliver_rows(&machine->bus);   /* the bus delivers at every boundary (ADR-0066 D3 as amended) */
        }
    }
    /* R0528 (ADR-0072 D3 (a)): THE DRAIN, last statement of a successful step - the sinks run here, outside
     * enter_one_cck, so the exporter's field partition and the board's controller sample point are HEAD's.
     * A step that returned an error returned above: its rows and samples wait for the next drain (C-PRES-ERR). */
#ifdef AM_CORES
    am_bus_present_mark(&machine->bus);   /* R0555 (ADR-0085 D4.3): the step's group mark, immediately before the drain */
#endif
    am_bus_present(&machine->bus);
    return AM_OK;
}

static am_status_t machine_step(am_machine_t *machine)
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
     *     THE WINDOW TEST FIRST, R0563 (ADR-0023 Amendment A3, D-A3.1,
     *     D-A3.4; RATIFIED by Francesco 2026-11-21, his Q1 (a)): a window
     *     is open exactly when ipl_hold_until is non-zero. With none open
     *     (nearly every poll, and every poll of a stopped CPU that no
     *     Copper write has just reached) the level Paula presents to any
     *     sample is the eager `ipl`, read directly and nothing is stored:
     *     the shipped poll's one load, with its `initialized` test replaced
     *     by this one (it cannot fail here: this step returned above unless
     *     the machine is initialized, which am_machine_init sets only after
     *     am_chipset_init succeeded). With a window open, A2's code runs
     *     unchanged: THE SAMPLE CCK (D-A2.2), the request CCK of the CPU's
     *     last bus cycle if the clock still reads the CCK the last executed
     *     step ended at, otherwise (a stopped CPU, the first step after a
     *     reset, a caller that moved the clock between steps) the poll's
     *     own CCK; the level is READ first and only THEN is the window
     *     retired if it is over: the order is load-bearing (retiring first
     *     would drop a window this sample still needs, M14).
     */
    if (machine->chipset.ipl_hold_until == 0u) {
        level = machine->chipset.ipl;   /* no window open: the eager level; nothing stored */
    } else {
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
     *      derived level and the previous-level memory exactly as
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
#ifdef AM_EXT_DRIVES
            status = am_bus_drive_units_dresb(&machine->bus, machine->timing.cck);   /* R0570 (ADR-0091 D4.8): every attached drive; the recompute */
#else
            status = am_drive_dresb(&machine->drive, machine->timing.cck);
#endif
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
#ifdef AM_CORES
    /* R0541 (ADR-0080 D8.4 site 9): refused on a machine whose cores are started - am_machine_cores_stop is the precondition */
    if (machine->bus.cores != NULL && machine->bus.cores->started) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
#endif

    /*
     * R0462 (ADR-0061 D3.2) - THE DRIVE IS FLUSHED FIRST: a dirty track
     * is decoded into the medium, so a machine shut down with a guest's
     * write still in the track buffer loses nothing. This is the only
     * work am_machine_shutdown has ever had to do, and it is here because
     * a caller's next act is usually to write the image back.
     */
    (void)am_drive_flush(&machine->drive);
#ifdef AM_EXT_DRIVES
    {   /* R0570 (ADR-0091 D4: four drives of one code): every attached external drive is flushed as DF0 is */
        unsigned u;

        for (u = 1u; u <= (unsigned)machine->profile->ext_drives; u++) {
            (void)am_drive_flush(&machine->ext[u - 1u]);
        }
    }
#endif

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
#ifdef AM_EXT_DRIVES
    return am_machine_disk_insert_unit(machine, 0u, medium);   /* R0570 (spec 9.1): the unit-less entry is unit 0's */
#else
    return am_drive_insert(&machine->drive, medium);
#endif
}

am_status_t am_machine_disk_eject(am_machine_t *machine)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
#ifdef AM_EXT_DRIVES
    return am_machine_disk_eject_unit(machine, 0u);   /* R0570 (spec 9.1) */
#else
    return am_drive_eject(&machine->drive);
#endif
}

/* R0521 (ADR-0069 D4): the inserted medium's identity (am_machine.h) */
uint64_t am_machine_medium_id(const am_machine_t *machine)
{
    if (machine == NULL) {
        return 0u;
    }
    return machine->drive.medium_id;
}

/* R0528 (ADR-0072 D1): the presentation log (am_machine.h). There is no public drain: a harness that advances the
 * bus without a step calls am_bus_present(&machine->bus). */
am_status_t am_machine_present_start(am_machine_t *machine, struct am_present_log *log)
{
    if (machine == NULL || log == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_bus_present_start(&machine->bus, log);
}

/* R0532 (ADR-0072 A1.D1): the log's copy range (am_machine.h). */
am_status_t am_machine_present_window(am_machine_t *machine, unsigned first_line, unsigned lines,
                                      unsigned first_period, unsigned periods)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_bus_present_window(&machine->bus, first_line, lines, first_period, periods);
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

#ifdef AM_EXT_DRIVES
/* R0570 (ADR-0091 D6.1; spec 9.1): the entries with a unit. The drive of unit u, or NULL above the profile's ext_drives. */
static am_drive_t *machine_unit(am_machine_t *machine, unsigned unit)
{
    if (unit == 0u) {
        return &machine->drive;
    }
    if (unit > (unsigned)machine->profile->ext_drives) {
        return NULL;
    }
    return &machine->ext[unit - 1u];
}

am_status_t am_machine_disk_insert_unit(am_machine_t *machine, unsigned unit,
                                        am_disk_medium_t *medium)
{
    am_drive_t *d;
    am_status_t status;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    d = machine_unit(machine, unit);
    if (d == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    status = am_drive_insert(d, medium);
    if (status != AM_OK) {
        return status;
    }
    return am_bus_drive_recompute(&machine->bus);   /* ADR-0091 D4.7: after an insert */
}

am_status_t am_machine_disk_eject_unit(am_machine_t *machine, unsigned unit)
{
    am_drive_t *d;
    am_status_t status;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    d = machine_unit(machine, unit);
    if (d == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    status = am_drive_eject(d);
    if (status != AM_OK) {
        return status;
    }
    return am_bus_drive_recompute(&machine->bus);   /* ADR-0091 D4.7: after an eject */
}

am_status_t am_machine_disk_writes_quiet_unit(const am_machine_t *machine, unsigned unit,
                                              int *out_quiet,
                                              uint64_t *out_last_write_cck,
                                              uint32_t *out_generation)
{
    am_status_t status;
    int writing = 0;
    int pending = 0;
    const am_drive_t *d;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    d = machine_unit((am_machine_t *)machine, unit);
    if (d == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    status = am_chipset_disk_write_state(&machine->chipset, &writing, &pending);
    if (status != AM_OK) {
        return status;
    }
    return am_drive_writes_quiet(d, pending, out_quiet, out_last_write_cck, out_generation);
}

am_status_t am_machine_drive_light_unit(const am_machine_t *machine, unsigned unit, am_drive_light_t *out)
{
    const am_drive_t *d;
    am_status_t status;

    if (machine == NULL || out == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    d = machine_unit((am_machine_t *)machine, unit);
    if (d == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    status = am_drive_light(d, &out->motor, &out->last_write_cck);
    if (status != AM_OK) {
        return status;
    }
    out->now_cck = machine->timing.cck;
    return AM_OK;
}

am_status_t am_machine_xd_counters(const am_machine_t *machine, uint32_t *out_twosel, uint32_t *out_pbon_sel3)
{
    if (machine == NULL || out_twosel == NULL || out_pbon_sel3 == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    *out_twosel = machine->bus.twosel;
    *out_pbon_sel3 = machine->bus.pbon_sel3;
    return AM_OK;
}

uint64_t am_machine_medium_id_unit(const am_machine_t *machine, unsigned unit)
{
    const am_drive_t *d;

    if (machine == NULL || !machine->initialized) {
        return 0u;
    }
    d = machine_unit((am_machine_t *)machine, unit);
    return (d == NULL) ? 0u : d->medium_id;
}
#endif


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

/* R0521 (ADR-0069 D3): the track-write tap - each guest word stored into the
 * drive's track buffer, its index and value as two uint16_t (little-endian,
 * the static assertion beside line_barrier), folded into the track-write
 * stream; not counted in `writes`, so the exporter's footer keeps its meaning */
static void line_trk_tap(void *ctx, uint16_t word, uint16_t value)
{
    am_line_t *line = (am_line_t *)ctx;
    line->trk_stream = am_line_fnv1a64(line->trk_stream, &word, sizeof word);
    line->trk_stream = am_line_fnv1a64(line->trk_stream, &value, sizeof value);
    line->trk_writes++;
}

#ifdef AM_EXT_DRIVES
/* R0570 (ADR-0091 D6.3, ADR-0069 Amendment A1; spec 8.3): the unit taps. Unit 0 folds exactly as line_drive_tap and
 * line_trk_tap; units 1..3 fold their unit FIRST, as one byte, into the same stream. */
static void line_drive_tap_unit(void *ctx, unsigned unit, uint32_t medium_offset, const uint8_t *bytes, uint32_t len)
{
    am_line_t *line = (am_line_t *)ctx;
    if (unit != 0u) {
        uint8_t u8 = (uint8_t)unit;
        line->stream_hash = am_line_fnv1a64(line->stream_hash, &u8, sizeof u8);
    }
    line_drive_tap(ctx, medium_offset, bytes, len);
}

static void line_trk_tap_unit(void *ctx, unsigned unit, uint16_t word, uint16_t value)
{
    am_line_t *line = (am_line_t *)ctx;
    if (unit != 0u) {
        uint8_t u8 = (uint8_t)unit;
        line->trk_stream = am_line_fnv1a64(line->trk_stream, &u8, sizeof u8);
    }
    line_trk_tap(ctx, word, value);
}
#endif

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
    /* R0521 (ADR-0069 D5, D3): the driver's terms at their empty values, the
     * group hashes cleared, the track-write stream at the offset basis */
    line->model_hash = 0u;
    line->pub_digest = AM_LINE_FNV_INIT;
    line->pub_count = 0u;
    memset(line->group_hash, 0, sizeof line->group_hash);
    line->trk_stream = AM_LINE_FNV_INIT;
    line->trk_writes = 0u;
    g_line_attached = line;
    am_memory_set_write_tap(line_mem_tap, line);
#ifdef AM_EXT_DRIVES
    am_drive_set_write_tap_unit(line_drive_tap_unit, line);   /* R0570 (ADR-0091 D6.3): every drive, with its unit */
    am_drive_set_track_tap_unit(line_trk_tap_unit, line);
#else
    am_drive_set_write_tap(line_drive_tap, line);
    am_drive_set_track_tap(line_trk_tap, line);
#endif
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
#ifdef AM_EXT_DRIVES
    am_drive_set_write_tap_unit(NULL, NULL);
    am_drive_set_track_tap_unit(NULL, NULL);
#else
    am_drive_set_write_tap(NULL, NULL);
    am_drive_set_track_tap(NULL, NULL);
#endif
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
 *
 * R0521 (ADR-0069 D1-D5, ratified 2026-10-03; specs/complete_hash.md Sec 1.4)
 * - THE HASH IS A CHAIN OF EIGHT GROUP HASHES. Each group hash is FNV-1a 64
 * from the offset basis over its own fields; the barrier hash is FNV-1a 64
 * over the eight group hashes, each an 8-byte little-endian value:
 *   group 0  exactly R0520's sequence, unchanged in order and width (so group
 *            0 IS R0520's barrier hash - ADR-0069 D10's continuity check);
 *   group 1  am_timing_t's remaining fields; am_bus_t's value fields;
 *   group 2  am_cpu_t's remaining fields;
 *   group 3  am_chipset_t's remaining value fields, the CIAs excluded;
 *   group 4  cia_a, then cia_b, timers by their members;
 *   group 5  the drive's remaining scalars, the medium's presence and
 *            identity, the track-write stream;
 *   group 6  the memory overlay;
 *   group 7  the driver's terms: the models' hash at every barrier; the
 *            publication digest and count at a call's FIRST barrier only
 *            (then reset to (basis, 0)), (basis, 0) at the others (D7).
 * Every field at its declared width; an enum, a bool or an int-typed flag of
 * group 0 widened to uint32_t (LHW), as R0520 already did for its three. The
 * group hashes are written to line->group_hash before on_barrier.
 *
 * HASH-EXCLUSIONS (ADR-0069 D2) - every member of the covered structs that no
 * group hashes, one per line, with its reason; tests/check_hash_coverage.sh
 * fails on a member that is neither hashed nor listed here, or both.
 *   am_timing_t.initialized - lifecycle flag, not machine state
 *   am_timing_t.standard - constant; the new machine refuses NTSC (ADR-0066 D1)
 *   am_bus_t.initialized - lifecycle flag, not machine state
 *   am_chipset_t.ipl_clock_src - host pointer (wiring)
 *   am_bus_t.timing - host pointer (wiring)
 *   am_bus_t.chipset - host pointer (wiring)
 *   am_bus_t.trace - host pointer (an optional trace sink)
 *   am_bus_t.display - host pointer (the display sink)
 *   am_bus_t.audio - host pointer (the audio sink)
 *   am_bus_t.drive - host pointer (wiring)
 *   am_bus_t.ext - host pointers (wiring, R0570 ADR-0091 D4.1): the units they wire are hashed by content at the end of group 5 (D7.2)
 *   am_bus_t.denise - host pointer (wiring)
 *   am_bus_t.den_recs - host pointer (the record pool)
 *   am_bus_t.den_closed - host pointer (the closed-record FIFO)
 *   am_bus_t.paula - host pointer (wiring)
 *   am_bus_t.den_n - schedule-dependent (the record pool's size: 2 on the host, the pool on the deferred schedule)
 *   am_bus_t.den_open - schedule-dependent (an index into the pool)
 *   am_bus_t.den_pending - schedule-dependent (deferred schedule only)
 *   am_bus_t.den_n_pending - schedule-dependent (deferred schedule only)
 *   am_bus_t.den_defer - schedule-dependent (the schedule switch itself)
 *   am_bus_t.den_closed_cap - FIFO bookkeeping
 *   am_bus_t.den_closed_head - FIFO bookkeeping
 *   am_bus_t.den_closed_tail - FIFO bookkeeping
 *   am_bus_t.den_closed_overflow - FIFO bookkeeping (zero at every successful barrier)
 *   am_bus_t.den_rows_delivered - delivery bookkeeping (depends on the schedule's delivery points)
 *   am_bus_t.den_retain - attachment (ADR-0068 D1): whether a line is attached
 *   am_bus_t.step_close_first - step-local (ADR-0068 D1), zeroed at every step
 *   am_bus_t.step_close_k - step-local (ADR-0068 D1), zeroed at every step
 *   am_bus_t.step_close_any - step-local (ADR-0068 D1), zeroed at every step
 *   am_bus_t.paula_ring_r - the sample ring's read count, delivery bookkeeping (ADR-0067 D4)
 *   am_bus_t.paula_delivering - zero at every barrier (ADR-0067 Amends)
 *   am_bus_t.pres - host pointer (the presentation log, ADR-0072: output, not state)
 *   am_bus_t.den_cores - schedule-dependent (R0541, ADR-0080 D3.4: the cores schedule's switch, as den_defer)
 *   am_bus_t.cores - host pointer (R0541, ADR-0080 D4.2: the cores schedule's shared object)
 *   am_bus_t.wrap_pending - schedule-dependent (R0541, ADR-0080 D7.4: the wrap wait owed, core 0 only)
 *   am_bus_t.wrap_serial - schedule-dependent (R0541, ADR-0080 D7.4: a debug copy of the wrap record's serial)
 *   am_bus_t.step_wrapped - step-local (R0541, ADR-0080 D8.4: a mark closed in this step; the class switch's boundary), zeroed at every step
 *   am_bus_t.stall - instrument (R0541, ADR-0080 D10.4: the stall record; zero in every run that succeeds)
 *   am_bus_t.fqw - instrument (R0541, ADR-0080 SPEC 2.3: full-queue waits, a count)
 *   am_bus_t.ww - instrument (R0541, ADR-0080 D7.5: wrap waits, a count)
 *   am_bus_t.mw - instrument (R0541, ADR-0080 A-Q1 (xxxvii): merge waits, a count)
 *   am_bus_t.fqw_t - instrument (R0541: the full-queue waits' ticks of the clock hook)
 *   am_bus_t.ww_t - instrument (R0541: the wrap waits' ticks)
 *   am_bus_t.mw_t - instrument (R0541: the merge waits' ticks)
 *   am_bus_t.wait_n - instrument (R0541: entries per core-0 wait)
 *   am_bus_t.wait_spun - instrument (R0541: real waits per core-0 wait)
 *   am_bus_t.spins - instrument (R0541: spins of the core-0 waits)
 *   am_bus_t.wait_max - instrument (R0541: the longest core-0 wait, in ticks)
 *   am_bus_t.wait_active - instrument (R0541, ADR-0080 D10.6 (d): the wait core 0 is inside, zero between waits)
 *   am_cpu_t.initialized - lifecycle flag, not machine state
 *   am_chipset_t.initialized - lifecycle flag, not machine state
 *   am_chipset_t.den_rec - host pointer (the open line record)
 *   am_chipset_t.clx_merged - hashed in group 0 as the mask (first barrier), then cleared
 *   am_chipset_t.den_record_overflow - zero at every successful barrier
 *   am_chipset_t.den_hpos - a copy of timing.hpos written at every chipset tick; timing.hpos is hashed in group 0
 *   am_chipset_t.den_tick_phase - zero outside am_chipset_tick
 *   am_chipset_t.aud_percnt_stored - hashed through am_chipset_aud_percnt, the same 8 bytes (R0559, ADR-0041 A1 D5 O4: the exact counters, group 3)
 *   am_chipset_t.aud_lazy_debt - representation, not machine state (R0559, ADR-0041 A1 D6 (d)6): the value it stands for is hashed through am_chipset_aud_percnt
 *   am_chipset_t.aud_lazy_left - representation, not machine state (R0559, ADR-0041 A1 D6 (d)6): the horizon of the deferred countdown, a function of the exact state
 *   am_chipset_t.cia_lazy_debt - representation, not machine state (R0561, ADR-0022 A1 D6 (d)): the values it stands for are hashed through am_chipset_cia_exact (group 4)
 *   am_chipset_t.cia_lazy_left - representation, not machine state (R0561, ADR-0022 A1 D6 (d)): the horizon of the deferred E ticks, a function of the exact state
 *   am_cia_t.initialized - lifecycle flag, not machine state
 *   am_drive_t.trk - by its writes: the track-write stream of group 5 (D3)
 *   am_drive_t.medium - host pointer; replaced by the presence bit and medium_id (D4)
 *   am_memory_t.initialized - lifecycle flag, not machine state
 *   am_memory_t.bus - host pointer (wiring)
 *   am_memory_t.chipset - host pointer (wiring)
 *   am_memory_t.timing - host pointer (wiring)
 *   am_memory_t.chip - RAM reaches the hash through group 0's write stream (ADR-0063 D2 (e))
 *   am_memory_t.slow - RAM reaches the hash through group 0's write stream (ADR-0063 D2 (e))
 *   am_memory_t.rom - a read-only input the machine never writes, identified by the manifest's rom sha256 line
 *   am_machine_t.denise - Denise's process whole (ADR-0066 D6: its output is hashed as the record digests)
 *   am_machine_t.den_rec - record storage; its content reaches group 0 through the record digests
 *   am_machine_t.cores - the cores schedule's shared object (R0541, ADR-0080 D4.2): host pointers, pub (a copy of a serial), the hook
 *   am_machine_t.den_closed - record storage; its content reaches group 0 through the record digests
 *   am_machine_t.paula - Paula's output process whole (ADR-0067 D4)
 *   am_machine_t.reset_digests - hashed in group 0 by content (the reset-only records' digests)
 *   am_machine_t.n_reset_digests - hashed in group 0 by content (the reset-only records' digests)
 *   am_machine_t.line_attached - attachment (ADR-0068 D1)
 *   am_machine_t.initialized - lifecycle flag, not machine state
 *   am_machine_t.profile - host pointer to a constant descriptor
 *   am_kbd_model_t.cia - host pointer (the binding)
 *   am_pointing_model_t.chipset - host pointer (the binding)
 *   am_disk_medium_t.bytes - the caller's; reach the hash through medium_id and the decoded-write stream (D4)
 *   am_disk_medium_t.generation - the caller's write-back mark (ADR-0061 D6), incremented by the decoder
 * HASH-EXCLUSIONS-END
 */
_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,
               "the barrier hash takes every field's bytes as little-endian (ADR-0069 D1): "
               "a big-endian host needs explicit byte order in line_barrier and the taps");

static void hash_cia_timer(uint64_t *hp, const am_cia_timer_t *y)
{
    uint64_t h = *hp;
#define LH(x) h = am_line_fnv1a64(h, &(x), sizeof (x))
    LH(y->counter); LH(y->latch); LH(y->pb_toggle); LH(y->pb_pulse);
#undef LH
    *hp = h;
}

static void hash_cia(uint64_t *hp, const am_cia_t *x)
{
    uint64_t h = *hp;
#define LH(x_) h = am_line_fnv1a64(h, &(x_), sizeof (x_))
    LH(x->pra); LH(x->prb); LH(x->ddra); LH(x->ddrb);
    hash_cia_timer(&h, &x->ta);
    hash_cia_timer(&h, &x->tb);
    LH(x->cra); LH(x->crb); LH(x->tod); LH(x->tod_latch); LH(x->alarm);
    LH(x->tod_running); LH(x->tod_latched); LH(x->sdr); LH(x->sdr_shift); LH(x->sdr_bits);
    LH(x->sp_ext); LH(x->cnt_ext); LH(x->sp_drive_low); LH(x->sp_pulse);
    LH(x->icr_data); LH(x->icr_mask); LH(x->irq_line); LH(x->port_a_input); LH(x->port_b_input);
    LH(x->sdr_out_left); LH(x->sdr_out_pending);                        /* R0565 (ADR-0022 A2): the output-mode transmission */
#undef LH
    *hp = h;
}

static void line_barrier(am_machine_t *m, am_line_t *line, const am_den_closed_t *rec, uint16_t mask, int first)
{
    uint64_t h, g[8];
    const am_cpu_t *c = &m->cpu;
    const am_chipset_t *cs = &m->chipset;
    const am_drive_t *d = &m->drive;
    const am_bus_t *b = &m->bus;
    unsigned i;
    /* R0559 (ADR-0041 Amendment A1 D5 O4): the four EXACT period counters, read through the non-mutating accessor - no payment
     * here, so the hash images run the shipped image's representation - and hashed in the stored array's place, the same 8 bytes:
     * the barrier stream is byte-identical. Exact even right after a Copper write that lands after the clock's audio evaluation
     * (A1 D7.5), because the write paid before it changed the non-quiet set. */
    uint16_t aud_percnt_exact[4];
    unsigned ch;

    for (ch = 0u; ch < 4u; ch++) { aud_percnt_exact[ch] = am_chipset_aud_percnt(cs, ch); }
#define LH(x)  h = am_line_fnv1a64(h, &(x), sizeof (x))
#define LHW(x) do { uint32_t w_ = (uint32_t)(x); h = am_line_fnv1a64(h, &w_, sizeof w_); } while (0)
    /* group 0 - R0520's sequence, byte for byte */
    h = AM_LINE_FNV_INIT;
    LH(rec->serial);
    for (i = 0u; i < m->n_reset_digests; i++) { LH(m->reset_digests[i]); }   /* reset-only records of lower serials, Denise's
                                                                             * then Paula's digest each (ADR-0066 D6, ADR-0067 D4) */
    LH(rec->digest);                                                    /* the record's digest, by named field          */
    LH(rec->paula_digest);                                              /* R0519: Paula's list's digest (ADR-0067 D4)  */
    LH(mask);                                                           /* the post-filter collision mask (first barrier; R0520: accumulated, chipset.clx_merged) */
    LH(line->stream_hash);
    LH(m->timing.cck); LH(m->timing.hpos); LH(m->timing.vpos); LH(m->timing.frame);
    LH(c->d); LH(c->a); LH(c->usp); LH(c->ssp); LH(c->pc); LH(c->sr); LHW(c->stopped); LHW(c->reset_line);
    LH(cs->intena); LH(cs->intreq); LH(cs->dmacon); LH(cs->cop_pc); LHW(cs->blt_busy); LH(cs->clxdat);
    LHW(((uint32_t)d->cyl << 24) | ((uint32_t)d->side << 16) | ((uint32_t)d->motor << 8) | (uint32_t)d->trk_dirty);
    g[0] = h;
    /* group 1 - the timing's remaining fields; the bus's value fields */
    h = AM_LINE_FNV_INIT;
    LH(m->timing.lace); LH(m->timing.lof); LH(m->timing.long_line);
    LH(b->cpu_word_cycles); LH(b->cycle_cck_debt); LH(b->prev_ipl); LH(b->external_ipl);
    LH(b->cpu_req_cck); LH(b->cpu_req_end);                             /* R0563 (ADR-0023 A2): the sample point */
    LH(b->den_serial); LH(b->den_last_reset_key); LH(b->fields_closed);
    g[1] = h;
    /* group 2 - the 68000's remaining fields */
    h = AM_LINE_FNV_INIT;
    LH(c->last_instruction_timing.kind); LH(c->last_instruction_timing.n);
    LH(c->last_instruction_timing.r); LH(c->last_instruction_timing.w);
    LH(c->cur_opcode); LH(c->trace_pending);                            /* R0565 (ADR-0011 A1, ADR-0087 D1) */
    LH(c->pq_pc); LH(c->pq_w); LH(c->pq_valid);                         /* R0586 (ADR-0035 A1, CC-51): the held words */
    g[2] = h;
    /* group 3 - the chipset's remaining value fields, the CIAs excluded */
    h = AM_LINE_FNV_INIT;
    LH(cs->ipl);
    LH(cs->ipl_hold_until);   /* R0563 (ADR-0023 A2): the register-write window; A3 (D-A3.6): ipl_clock and ipl_poll_cck are gone */
    LH(cs->ipl_wr_req_mask); LH(cs->ipl_wr_req_old); LH(cs->ipl_wr_ena_mask); LH(cs->ipl_wr_ena_old);
    LH(cs->bplcon0); LH(cs->bpl_pt); LH(cs->bpl1mod); LH(cs->bpl2mod); LH(cs->ddfstrt); LH(cs->ddfstop);
    LH(cs->diwstrt); LH(cs->diwstop); LH(cs->bpl_dat); LH(cs->bpl_fetched); LH(cs->bpl_claimed);
    LH(cs->cop1lc); LH(cs->cop2lc); LH(cs->copcon); LH(cs->cop_ir1); LH(cs->cop_ir2); LH(cs->cop_state); LH(cs->cop_claimed);
    LH(cs->spr_pt); LH(cs->spr_pos); LH(cs->spr_ctl); LH(cs->spr_state);
    LH(cs->aud_lc); LH(cs->aud_len); LH(cs->aud_per); LH(cs->aud_vol); LH(cs->aud_dat); LH(cs->aud_ptr);
    LH(cs->aud_lencnt); LH(aud_percnt_exact); LH(cs->aud_outbuf); LH(cs->aud_state); LH(cs->aud_dr);
    LH(cs->aud_dmasen); LH(cs->aud_intreq2); LH(cs->aud_datpend); LH(cs->aud_outsample); LH(cs->aud_quiet);
    LH(cs->adkcon);
    LH(cs->dsk_pt); LH(cs->dsk_len); LH(cs->dsk_sync); LH(cs->dsk_dat); LH(cs->dsk_lencnt);
    LH(cs->dsk_active); LH(cs->dsk_synced); LH(cs->dsk_byt); LH(cs->dsk_bytdata);
    LH(cs->dsk_fifo); LH(cs->dsk_fifo_n); LH(cs->dsk_wstarted); LH(cs->dsk_wser_cck); LH(cs->dsk_wser_run);
    LH(cs->dsk_wout); LH(cs->dsk_wout_valid); LH(cs->dsk_overflows); LH(cs->dsk_underruns);
    LH(cs->ser_per); LH(cs->ser_dat); LH(cs->ser_tsr); LH(cs->ser_tx_cnt); LH(cs->ser_rsr); LH(cs->ser_rx_cnt);
    LH(cs->ser_datr); LH(cs->ser_rx_nbits); LH(cs->ser_rxd); LH(cs->ser_rx_prev); LH(cs->ser_ovrun);
    LH(cs->pot_cnt); LH(cs->pot_target); LH(cs->pot_open); LH(cs->pot_running); LH(cs->pot_resetline);
    LH(cs->potgo); LH(cs->pot_pin); LH(cs->joy_cnt); LH(cs->joy_pins);
    LH(cs->irq_prev_a); LH(cs->irq_prev_b);
    LH(cs->blt_con0); LH(cs->blt_con1); LH(cs->blt_afwm); LH(cs->blt_alwm); LH(cs->blt_pt); LH(cs->blt_mod);
    LH(cs->blt_adat); LH(cs->blt_bdat); LH(cs->blt_cdat); LH(cs->blt_a_hold); LH(cs->blt_b_hold);
    LH(cs->blt_a_old); LH(cs->blt_b_old); LH(cs->blt_d_hold); LH(cs->blt_d_addr);
    LH(cs->blt_width); LH(cs->blt_height); LH(cs->blt_word); LH(cs->blt_row);
    LH(cs->blt_d_pending); LH(cs->blt_fill_carry); LH(cs->blt_seq); LH(cs->blt_seq_len); LH(cs->blt_seq_pos);
    LH(cs->blt_line_dot_done); LH(cs->blt_zero); LH(cs->blt_claimed); LH(cs->blt_step_kind);
    LH(cs->blt_cpu_denied); LH(cs->blt_deny_count); LH(cs->blt_released); LH(cs->dma_slot_taken);
    LH(cs->ser_quiet);
    g[3] = h;
    /* group 4 - cia_a, then cia_b.
     * R0561 (ADR-0022 Amendment A1 D5 O5): the two EXACT CIAs, read through the non-mutating am_chipset_cia_exact - no payment
     * here, so the hash images run the shipped image's representation - and hashed in the stored CIAs' place, the same bytes in
     * the same order: the barrier stream is byte-identical. Exact even right after a CPU write that lands in the line-closing step
     * with no E tick after it (A1 D7.3), because the write paid before it wrote and re-armed after. The statuses are discarded:
     * `which` is a literal below 2 and both pointers are non-NULL, so a refusal is structurally impossible here (the manner of
     * am_chipset_tick's discarded CIA statuses). */
    {
        am_cia_t cia_a_exact;
        am_cia_t cia_b_exact;

        (void)am_chipset_cia_exact(cs, 0u, &cia_a_exact);
        (void)am_chipset_cia_exact(cs, 1u, &cia_b_exact);
        h = AM_LINE_FNV_INIT;
        hash_cia(&h, &cia_a_exact);
        hash_cia(&h, &cia_b_exact);
    }
    g[4] = h;
    /* group 5 - the drive's remaining scalars; the medium's presence and
     * identity; the track-write stream (then reset, like the write stream) */
    h = AM_LINE_FNV_INIT;
    LH(d->chng); LH(d->prev_pins); LH(d->rot_hold); LH(d->word);
    LH(d->trk_cyl); LH(d->trk_side); LH(d->trk_valid);
    LH(d->wspan_first); LH(d->wspan_len); LH(d->wspan_last); LH(d->recording);
    LH(d->last_write_cck); LH(d->bad_sectors); LH(d->trk_len); LH(d->next_boundary_cck);
    LHW(d->medium != NULL); LH(d->medium_id);
    LH(line->trk_stream);
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D7.2, ADR-0069 Amendment A1; spec 8.2): every ATTACHED
     * external drive, DF1 first - exactly DF0's group-0 drive word, exactly
     * the list above, then its identity - and, after them, the bus's three
     * words. With none attached nothing is added: the DF0 profile's hash is
     * byte for byte the default build's (D7.1).
     */
    if (m->profile->ext_drives != 0u) {
        for (i = 1u; i <= (unsigned)m->profile->ext_drives; i++) {
            const am_drive_t *e = &m->ext[i - 1u];
            LHW(((uint32_t)e->cyl << 24) | ((uint32_t)e->side << 16) | ((uint32_t)e->motor << 8) | (uint32_t)e->trk_dirty);
            LH(e->chng); LH(e->prev_pins); LH(e->rot_hold); LH(e->word);
            LH(e->trk_cyl); LH(e->trk_side); LH(e->trk_valid);
            LH(e->wspan_first); LH(e->wspan_len); LH(e->wspan_last); LH(e->recording);
            LH(e->last_write_cck); LH(e->bad_sectors); LH(e->trk_len); LH(e->next_boundary_cck);
            LHW(e->medium != NULL); LH(e->medium_id);
            LH(e->sel_pin); LH(e->external); LH(e->unit);
        }
        LH(b->twosel); LH(b->drv_next); LH(b->pbon_sel3);
    }
#endif
    g[5] = h;
    /* group 6 - the memory overlay */
    h = AM_LINE_FNV_INIT;
    LH(m->memory.overlay);
    g[6] = h;
    /* group 7 - the driver's terms (D5): the models' hash at every barrier;
     * the publications at a call's first barrier, then reset (D7) */
    h = AM_LINE_FNV_INIT;
    LH(line->model_hash);
    if (first) {
        LH(line->pub_digest); LH(line->pub_count);
        line->pub_digest = AM_LINE_FNV_INIT;
        line->pub_count = 0u;
    } else {
        uint64_t empty_digest = AM_LINE_FNV_INIT;
        uint32_t empty_count = 0u;
        LH(empty_digest); LH(empty_count);
    }
    g[7] = h;
    /* the chain */
    h = AM_LINE_FNV_INIT;
    for (i = 0u; i < 8u; i++) { LH(g[i]); line->group_hash[i] = g[i]; }
#undef LH
#undef LHW
    m->n_reset_digests = 0u;            /* hashed: the persistent list empties (ADR-0067 D4) */
    line->barrier_hash = h;
    line->stream_hash = AM_LINE_FNV_INIT;
    line->trk_stream = AM_LINE_FNV_INIT;   /* R0521 (ADR-0069 D3): hashed, reset like the write stream */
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
#ifdef AM_CORES
    /* R0555 (ADR-0085 D4.1, D4.5): the exporter reads after the advance - the hold is released at its entry, and its steps do not release
     * it (in_adv, set after the refusals and cleared on every return; a no-op with no log) */
    am_bus_pres_entry(&machine->bus);
    if (machine->bus.pres != NULL) machine->bus.pres->in_adv = 1u;
#endif
    do {
        am_status_t st = am_machine_step(machine);
        if (st != AM_OK) {
#ifdef AM_CORES
            if (machine->bus.pres != NULL) machine->bus.pres->in_adv = 0u;
#endif
            return st;
        }
        steps++;
    } while (machine->bus.den_serial == start_serial);
#ifdef AM_CORES
    if (machine->bus.pres != NULL) machine->bus.pres->in_adv = 0u;
#endif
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
        /* R0555 (ADR-0085 D2.1): the boundary's replay to S+k-2, for row delivery; the merge is the read's (am_bus_clx_read_sync) */
        am_bus_den_wait(&machine->bus, (s_first + k) - 2u);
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
        line_barrier(machine, line, &c, first ? machine->chipset.clx_merged : 0u, first);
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
    w->fields = m->bus.fields_closed;   /* R0521 (ADR-0069 D6): was timing.frame */
}

unsigned am_line_watch_step(am_line_watch_t *w, const am_machine_t *m)
{
    unsigned r = 0u;

    if (m->bus.den_serial != w->serial) {
        r = AM_LINE_WATCH_LINE;
        if (m->bus.fields_closed != w->fields) {   /* R0521 (ADR-0069 D6): the bus's wrap counter */
            r |= AM_LINE_WATCH_FIELD;
        }
    }
    w->serial = m->bus.den_serial;
    w->fields = m->bus.fields_closed;
    return r;
}

void am_line_watch_rebase(am_line_watch_t *w, const am_machine_t *m)
{
    am_line_watch_init(w, m);
}


/* R0518 (ADR-0066 R-DN2): test-only continuation and row reader (am_machine.h). */
am_status_t am_machine_denise_continue(am_machine_t *machine)
{
    const am_den_record_t *rec;
    if (machine == NULL) return AM_ERROR_INVALID_ARGUMENT;
    if (!machine->initialized) return AM_ERROR_NOT_INITIALIZED;
#ifdef AM_CORES
    if (machine->bus.cores != NULL) return AM_ERROR_INVALID_ARGUMENT;   /* R0541 (ADR-0080 D3.5 (1)): Denise is the worker's */
#endif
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
#ifdef AM_CORES
    if (machine->bus.cores != NULL) return AM_ERROR_INVALID_ARGUMENT;   /* R0541 (ADR-0080 D3.5 (1)) */
#endif
    return am_denise_last_row(&machine->denise, out) ? AM_OK : AM_ERROR_INVALID_ARGUMENT;
}

#ifdef AM_CORES
/* R0541 (ADR-0080 D4.2, D8.4 site 9; am_machine.h) - the cores schedule's machine entries */
am_status_t am_machine_cores_start(am_machine_t *machine, const am_cores_clock_t *clock)
{
    if (machine == NULL) return AM_ERROR_INVALID_ARGUMENT;
    if (!machine->initialized) return AM_ERROR_NOT_INITIALIZED;
    if (machine->bus.pres != NULL && machine->bus.pres->draining) return AM_ERROR_INVALID_ARGUMENT;
    return am_bus_cores_start(&machine->bus, &machine->cores, clock);
}

am_status_t am_machine_cores_stop(am_machine_t *machine)
{
    am_status_t st;
    if (machine == NULL) return AM_ERROR_INVALID_ARGUMENT;
    if (!machine->initialized) return AM_ERROR_NOT_INITIALIZED;
    if (machine->bus.pres != NULL && machine->bus.pres->draining) return AM_ERROR_INVALID_ARGUMENT;
    if (machine->bus.cores == NULL || !machine->bus.cores->started) return AM_ERROR_INVALID_ARGUMENT;
    st = am_bus_cores_quiesce(&machine->bus);   /* the `quiesce` wait: replayed_serial >= pub; not a drain */
    if (st != AM_OK) return st;                 /* a stalled machine stays started (N-6) */
    machine->bus.cores->started = 0u;
    machine->bus.den_cores = 0u;
    return AM_OK;
}

#ifdef AM_CORES_SWITCH
am_status_t am_machine_cores_set_class(am_machine_t *machine, int p)
{
    am_status_t st;
    if (machine == NULL) return AM_ERROR_INVALID_ARGUMENT;
    if (!machine->initialized) return AM_ERROR_NOT_INITIALIZED;
    if (machine->bus.cores == NULL || !machine->bus.cores->started || !machine->bus.step_wrapped) return AM_ERROR_INVALID_ARGUMENT;
    if (machine->bus.pres != NULL && machine->bus.pres->draining) return AM_ERROR_INVALID_ARGUMENT;
    if (p && !machine->bus.den_cores) {
        /* S -> P (D8.4 site 2): nothing to drain; the next close publishes its serial, replayed_serial + 1. R0555 (ADR-0085 D4.2, Amends row
         * 13): pub = den_serial - 1, equal to replayed_serial, release-stored first - the worker stays idle, and P1 holds for a CLXDAT read
         * before the interval's first close (its bound den_serial - 2 < pub) */
        atomic_store_explicit(&machine->cores.P.pub, machine->bus.den_serial - 1u, memory_order_release);
        machine->bus.den_cores = 1u;
    } else if (!p && machine->bus.den_cores) {
        st = am_bus_cores_drain_switch(&machine->bus);   /* P -> S (site 1): the worker idle, its writes ordered before core 0's replay */
        if (st != AM_OK) return st;
        machine->bus.den_cores = 0u;
        machine->denise.lock_me = 0u;
    }
    return AM_OK;
}
#endif
#endif

/*
 * R0559 (ADR-0041 Amendment A1 D5 O5, RATIFIED 2026-11-15): every byte of the chipset is compared except those of den_rec (a host
 * pointer, as before) and of the deferred countdown's representation - aud_percnt_stored, aud_lazy_debt and aud_lazy_left - whose
 * value is compared instead as the four EXACT counters, through the non-mutating accessor: two machines in the same exact state with
 * different payment histories compare equal, and two whose exact counters differ compare unequal. The ranges are [0, aud_percnt_stored),
 * [after it, den_rec) and [after den_rec, aud_lazy_debt); the two representation fields are the struct's last bytes (a _Static_assert
 * in am_chipset.c holds it), so the last range ends at the struct's useful end. This is the one function in src/ that may name the three
 * fields with offsetof/sizeof (check_audio_lazy_structure.sh (a)).
 * [R0563, ADR-0023 Amendment A3 (RATIFIED 2026-11-21), D-A3.6: the third range is split around ipl_clock_src, a host pointer
 *  (wiring, the machine's own timing) skipped as den_rec is: [after den_rec, ipl_clock_src) and [after it, aud_lazy_debt). Two
 *  machines in the same state hold two different pointers.]
 *   [R0561, 2026-11-15 - ADR-0022 Amendment A1 D5 O6, RATIFIED with his "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a" (Q4 a amends
 *   ADR-0041 A1 D2 and D5 O5): "the two representation fields are the struct's last bytes" is NO LONGER TRUE: cia_lazy_debt and
 *   cia_lazy_left follow them, and the _Static_assert in am_chipset.c now pins the four fields' adjacency and that cia_lazy_left
 *   ends the struct. The last range still ends at aud_lazy_debt and nothing after it is compared: both representation pairs are
 *   skipped, and this function names neither cia_lazy_debt nor cia_lazy_left. "Every byte of the chipset ... by memcmp" is amended
 *   too: the two CIAs are no longer compared as stored bytes - R0559's second range is split around cia_a and cia_b, which are
 *   compared instead as their EXACT views through the non-mutating am_chipset_cia_exact, by memcmp of the two copies (each view is a
 *   memcpy of the stored CIA, padding included, advanced by the debt), so two machines in the same exact state with different
 *   payment histories compare equal and two whose exact CIAs differ compare unequal. A refusal of the entry (structurally impossible:
 *   `which` runs over 0..1 and the copies are locals) compares unequal. The ranges are now [0, aud_percnt_stored),
 *   [after aud_percnt_stored, cia_a), [after cia_b, den_rec) and [after den_rec, aud_lazy_debt). Annotated, not deleted.]
 *   [R0561's rebase onto R0563's split, 2026-12-07 (releases/R0561_Lazy_CIA/docs/rebase_record.txt): the two splits compose, in the
 *   struct's order aud_percnt_stored < cia_a < cia_b < den_rec < ipl_clock_src < aud_lazy_debt, into FIVE ranges: [0, aud_percnt_stored),
 *   [after it, cia_a), [after cia_b, den_rec), [after den_rec, ipl_clock_src) and [after it, aud_lazy_debt).]
 */
int am_chipset_state_equal(const am_chipset_t *a, const am_chipset_t *b)
{
    size_t p0 = offsetof(am_chipset_t, aud_percnt_stored);
    size_t p1 = p0 + sizeof(a->aud_percnt_stored);
    size_t c0 = offsetof(am_chipset_t, cia_a);
    size_t c1 = offsetof(am_chipset_t, cia_b) + sizeof(a->cia_b);
    size_t r0 = offsetof(am_chipset_t, den_rec);
    size_t r1 = r0 + sizeof(a->den_rec);
    size_t k0 = offsetof(am_chipset_t, ipl_clock_src);
    size_t k1 = k0 + sizeof(a->ipl_clock_src);
    size_t t0 = offsetof(am_chipset_t, aud_lazy_debt);
    unsigned ch;
    unsigned which;

    if (a == NULL || b == NULL) return 0;
    if (memcmp(a, b, p0) != 0
            || memcmp((const unsigned char *)a + p1, (const unsigned char *)b + p1, c0 - p1) != 0
            || memcmp((const unsigned char *)a + c1, (const unsigned char *)b + c1, r0 - c1) != 0
            || memcmp((const unsigned char *)a + r1, (const unsigned char *)b + r1, k0 - r1) != 0
            || memcmp((const unsigned char *)a + k1, (const unsigned char *)b + k1, t0 - k1) != 0) {
        return 0;
    }
    for (ch = 0u; ch < 4u; ch++) {
        if (am_chipset_aud_percnt(a, ch) != am_chipset_aud_percnt(b, ch)) return 0;
    }
    for (which = 0u; which < 2u; which++) {
        am_cia_t xa;
        am_cia_t xb;

        if (am_chipset_cia_exact(a, which, &xa) != AM_OK || am_chipset_cia_exact(b, which, &xb) != AM_OK) return 0;
        if (memcmp(&xa, &xb, sizeof xa) != 0) return 0;
    }
    return 1;
}
