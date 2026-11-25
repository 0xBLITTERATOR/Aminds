/*
 * am_machine.h
 *
 * The Virtual Amiga Machine: the central architectural entity defined
 * by the Manifest (Sec 15.1), coordinating - but not owning the internals
 * of - its subsystems (Sec 15.6, State Ownership Principle).
 *
 * am_machine_t has no knowledge of any physical platform, HAL, or I/O.
 * This is a deliberate architectural decision (ADR-0003): the absence
 * of any such dependency is what lets a future Release (R0003) wrap
 * this machine with real hardware I/O without restructuring it. See
 * releases/R0002_Machine_Skeleton/specs/machine_skeleton_architecture.md.
 *
 * Per releases/R0001_Project_Foundation/specs/coding_standard.md, no
 * dynamic allocation is used: the caller owns am_machine_t's storage
 * (stack or static), and passes a pointer to every function here.
 */
#ifndef AMINDS_AM_MACHINE_H
#define AMINDS_AM_MACHINE_H

#include "aminds/am_status.h"
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_bus.h"
#include "aminds/am_display_sink.h"   /* R0436 (ADR-0044) - display-sink wiring */
#include "aminds/am_audio_sink.h"     /* R0438 (ADR-0046) - audio-sink wiring   */
#include "aminds/am_disk_medium.h"    /* R0462 (ADR-0061) - the diskette        */
#include "aminds/am_drive.h"          /* R0462 (ADR-0061) - DF0                 */
#include "aminds/am_denise.h"         /* R0518 (ADR-0066) - Denise's process     */
#include "aminds/am_paula.h"          /* R0519 (ADR-0067) - Paula's output       */

/*
 * MACHINE PROFILES (R0394 / ADR-0020). Manifest Sec 15.2 assigns
 * "timing characteristics" to a machine profile; this is that
 * mechanism, and it discharges the debt R0325 recorded when it put the
 * video standard in a compile-time macro instead.
 *
 * A profile is a READ-ONLY DESCRIPTOR of a machine that existed, not a
 * settings object. It is const, has no setters, and is never copied
 * into am_machine_t - the machine holds a pointer to it, so a caller
 * cannot change a machine's idea of what it is after init.
 *
 * WHAT IS DELIBERATELY NOT HERE (ADR-0020 Decision 2): Chip and Slow
 * RAM geometry. This project forbids dynamic allocation, memory
 * storage is statically sized, and am_memory_init takes no
 * configuration - so naming those sizes here would create a second
 * source of truth that could disagree with the array that actually
 * exists. They join a profile in the release that gives the memory
 * system a runtime geometry interface, and not before. The mechanism
 * carries exactly what it controls.
 */
typedef struct am_machine_profile {
    /*
     * ONE MEMBER, AND THAT IS THE WHOLE RULE (ADR-0020 Decision 2,
     * final form): a profile carries exactly what it controls, with no
     * exception at all.
     *
     * R0399 REMOVED a `char name[24]` diagnostic field that R0394 had
     * shipped. It controlled nothing and was read by nothing, which put
     * the struct in breach of its own specification (Manifest §11.1) -
     * found by ADR-0020's independent Gate 2 review, finding F-1.
     * R0398 repaired it by carving out a one-field exception for
     * Manifest §15.3's identity question; Francesco chose the cleaner
     * repair, and the rule now stands with no carve-out to erode.
     *
     * WHAT ANSWERS §15.3's "What real computer configuration did this
     * represent?" is the profile OBJECT, not a string inside it. There
     * are exactly two, `am_machine_profile_a500_pal` and
     * `am_machine_profile_a500_ntsc`, each named for the machine it
     * describes, and `am_machine_t::profile` points at one of them. A
     * component asks which profile, not what its name says.
     */
    am_timing_standard_t video_standard; /* consumed by am_timing_init */
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0020 Amendment A1 = ADR-0091 D2; RATIFIED by Francesco
     * 2026-11-24, "a: sì, ratifico (Recommended)"; spec 2.1): the number of
     * external Amiga-standard 3.5-inch drives, DF1..DF(ext_drives),
     * consecutive from DF1. It CONTROLS the wiring - it is not a setting.
     */
    uint8_t ext_drives; /* 0..3, consumed by am_machine_init_with_profile */
#endif
} am_machine_profile_t;

/*
 * THE REFERENCE MACHINE. PAL, confirmed by Francesco on 2026-08-22 as
 * the Amiga 500 baseline. am_machine_init uses this one.
 */
extern const am_machine_profile_t am_machine_profile_a500_pal;

/*
 * The NTSC counterpart. It ships because am_timing_t already
 * implements and tests both standards (ADR-0013 Decision 4,
 * alternative D2) while no COMPOSED machine could be NTSC until now -
 * and a profile mechanism with a single profile proves nothing.
 */
extern const am_machine_profile_t am_machine_profile_a500_ntsc;

#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D2.2-D2.3, his M3 a "solo PAL, quattro"): an Amiga 500 with
 * one, two or three external Amiga-standard 3.5-inch drives. With
 * am_machine_profile_a500_pal (ext_drives 0, the acceptance set's profile)
 * they are the four PAL objects; am_machine_profile_a500_ntsc keeps 0.
 */
extern const am_machine_profile_t am_machine_profile_a500_pal_df1;
extern const am_machine_profile_t am_machine_profile_a500_pal_df1_df2;
extern const am_machine_profile_t am_machine_profile_a500_pal_df1_df3;
#endif

/* R0519 (ADR-0067 D4): the reset-only digest list's bound - 64 reset-closed
 * records between two barriers, two digests each (R-PA3: chosen, not derived) */
#define AM_MACHINE_RESET_DIGESTS 128u

typedef struct am_machine {
    am_cpu_t cpu;
    am_memory_t memory;
    am_timing_t timing;
    am_chipset_t chipset;
    /*
     * R0352: the Machine Bus (ADR-0015 Decision 1). The machine owns it
     * because the machine is the one component that already sees every
     * subsystem, and therefore the only one that can wire it - see
     * am_machine_init below.
     */
    am_bus_t bus;
    /*
     * R0462 (ADR-0061 D3.1) - THE INTERNAL FLOPPY DRIVE, DF0. The machine
     * owns it for the reason it owns every other component: it is the one
     * component that sees every subsystem and can therefore wire it (to
     * the bus, in am_machine_init, through am_bus_drive_attach).
     *
     * IT IS NOT IN THE CHIPSET, and that is the decision rather than a
     * placement: am_chipset_reset resets every chipset field and runs on
     * the RESET instruction (ADR-0023 D6), while a drive's change latch,
     * head position and diskette must all survive DRESB - only the motor
     * goes off. Putting it here keeps ADR-0023 D6 whole with no exemption.
     *
     * IT CARRIES THE TRACK BUFFER (12,784 bytes, NTSC-sized), which is
     * what makes am_machine_t grow by nearly 13 KB. THE DISKETTE ITSELF IS
     * NOT HERE (D1.5): 880 KiB of caller-owned storage, reached through
     * am_drive_t::medium, so a snapshot is MACHINE + MEDIUM.
     */
    am_drive_t drive;
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D4.1; spec 3.1): DF1-DF3, immediately after `drive` and
     * before the padding to Denise (ADR-0080 D3.3's assert below is kept).
     * Each is ALWAYS initialised as its unit (an idle drive with its select
     * bit), and wired to the bus only when the profile attaches it.
     */
    am_drive_t ext[3];
#endif
    /*
     * R0394 - which profile composed this machine. A pointer, not a
     * copy (ADR-0020 Decision 5): a component that needs to know
     * whether it is PAL or NTSC asks the machine, instead of reaching
     * for a macro and spreading the choice across its consumers - the
     * shape Manifest Sec 15.2 exists to prevent. Agnus will be the
     * first such component.
     */
    /* R0518 (ADR-0066): Denise's process, the two line records and the closed
     * records' FIFO (host pointers to these live in am_bus_t) */
#ifdef AM_CORES
    /* R0541 (ADR-0080 D3.2 b, D3.3 (3), RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): drive, PADDING TO 128
     * (am_denise_t is 128-aligned: the private image shares no line with a word the bus writes, F-E), Denise, the shared object (cell P
     * first), the record pool of AM_DEN_POOL slots used round-robin (128-aligned), den_closed. am_machine_t is 128-aligned through its
     * members. The machine grows by about 3.6 MB (D3.2 b): a stack frame holding one needs a raised limit (D2.3, R-HOST-STACK). */
    am_denise_t denise;
    am_cores_t cores;
    _Alignas(128) am_den_record_t den_rec[AM_DEN_POOL];
#else
    am_denise_t denise;
    am_den_record_t den_rec[2];
#endif
    am_den_closed_t den_closed[4096];   /* >= a maximal step's line ends (ADR-0066 D2: 577-1,155, more under DMA) */
    /* R0519 (ADR-0067): Paula's output process (a pointer to it lives in
     * am_bus_t), and the reset-only digest list - Denise's then Paula's
     * digest of each reset-closed record - which PERSISTS across
     * am_machine_line calls until the next barrier hashes it (ADR-0066 D6,
     * ADR-0067 D4; corrects R-DN7). 128 digests = 64 reset-closed records
     * between two barriers, a chosen bound (R-PA3); a 129th is
     * AM_ERROR_CAPACITY from am_machine_line, never a truncated hash.
     * am_machine_reset leaves both untouched. (R0520, ADR-0068 D1: the list
     * persists while the line stays attached; am_line_attach empties it, and
     * with no line attached no closed record and no digest is kept; the
     * capacity return comes from am_machine_line_barriers.) */
    am_paula_t paula;
    uint64_t reset_digests[AM_MACHINE_RESET_DIGESTS];
    unsigned n_reset_digests;
    /* R0520 (ADR-0068 D1): a line is attached to THIS machine (set by
     * am_line_attach, cleared by am_line_detach, mirrored into
     * bus.den_retain). The write taps stay process-wide (R-SK12): at most
     * one machine per process has a line attached at a time. */
    uint8_t line_attached;
    const am_machine_profile_t *profile;
    int initialized;
} am_machine_t;

/* R0532 A2.D1 (R-ROW-ALIGN): Denise's line buffers sit at 16-aligned offsets of the machine (am_denise.h), so they are 16-aligned
 * in memory only if the machine is: the board's g_machine takes its alignment from this type. */
_Static_assert(_Alignof(am_machine_t) % 16u == 0u, "R0532 A2.D1: am_machine_t must be 16-byte aligned (R-ROW-ALIGN)");
#ifdef AM_CORES
/* R0541 (ADR-0080 D3.3 (1), (3), (4); D4.2, N6): the machine's cores layout, pinned (CS8; T-LAYOUT walks the lines) */
_Static_assert(_Alignof(am_machine_t) == 128u, "R0541 D3.3 (1): am_machine_t is 128-aligned under AM_CORES");
_Static_assert(offsetof(am_machine_t, denise) % 128u == 0u && offsetof(am_machine_t, denise) > offsetof(am_machine_t, drive),
               "R0541 D3.3 (3): drive, padding to 128, Denise");
_Static_assert(offsetof(am_machine_t, cores) == offsetof(am_machine_t, denise) + sizeof(am_denise_t) && offsetof(am_machine_t, cores) % 128u == 0u,
               "R0541 D3.3 (3): the shared object follows Denise, 128-aligned");
_Static_assert(sizeof(((am_cores_t *)0)->P) == 128u && offsetof(am_cores_t, P) == 0u && offsetof(am_cores_t, den) == 128u,
               "R0541 D4.2 (N6): cell P is alone in its 128 bytes");
_Static_assert(offsetof(am_machine_t, den_rec) == offsetof(am_machine_t, cores) + sizeof(am_cores_t) && offsetof(am_machine_t, den_rec) % 128u == 0u,
               "R0541 D3.3 (3): the record pool follows the shared object, 128-aligned");
_Static_assert(sizeof(((am_machine_t *)0)->den_rec) / sizeof(((am_machine_t *)0)->den_rec[0]) == AM_DEN_POOL, "R0541 D4.1: the pool is AM_DEN_POOL records");
#endif

/*
 * Initializes machine and all of its subsystems to a deterministic
 * default state. Must be called exactly once before any other
 * am_machine_* function.
 *
 * PRECONDITION: the memory pointed to by machine must be zero-filled
 * before this call (e.g. a `static am_machine_t machine;` or a global,
 * both zero-filled automatically by C; or an explicit
 * `am_machine_t machine = {0};` / memset for a stack-local instance).
 * am_machine_init cannot distinguish "genuinely already initialized"
 * from "stack-allocated and never zeroed" - it can only trust the
 * `initialized` field if the caller guaranteed it started at zero. This
 * is why releases/R0001_Project_Foundation/specs/coding_standard.md
 * favors static allocation for machine-modeling code: it makes this
 * precondition automatic instead of something the caller must remember.
 * Returns AM_ERROR_ALREADY_INITIALIZED if called twice without an
 * intervening reset.
 */
am_status_t am_machine_init(am_machine_t *machine);

/*
 * R0394 / ADR-0020 Decision 4. Composes a machine from an explicit
 * profile. am_machine_init is exactly this call with
 * &am_machine_profile_a500_pal, and keeps its own signature and
 * meaning - "the reference machine" - so every existing caller and
 * test is unaffected and the reference configuration stays one named
 * decision.
 *
 * Same zero-filled precondition as am_machine_init. Returns
 * AM_ERROR_INVALID_ARGUMENT for a NULL machine OR a NULL profile: a
 * machine composed from no profile would have no answer to give when
 * the chipset asks what it is, so it is refused rather than defaulted.
 *
 * LIFETIME (R0398). `profile` must outlive the machine; nothing is
 * copied and nothing is allocated. The machine stores the pointer and
 * dereferences it whenever a component asks what machine this is.
 *
 * This is the same contract am_bus_trace_attach states for its own
 * caller-owned storage, and it is stated here for the same reason:
 * ADR-0020's independent Gate 2 review (finding F-2) demonstrated the
 * hazard rather than speculating about it - a machine composed from an
 * automatic-storage profile and outliving it produces a
 * stack-use-after-scope, reproduced under ASan. Both shipped profiles
 * have static storage duration, so no current caller can reach it; the
 * hazard grows when Agnus begins dereferencing machine->profile.
 *
 * Returns AM_ERROR_INVALID_ARGUMENT for a profile whose
 * video_standard is out of range - the first genuinely reachable
 * partial-composition failure in am_machine_init's history (review
 * finding F-8). The machine is left inert and recoverable: not
 * initialized, profile NULL, step and reset both refusing, and a
 * retry with a valid profile composing normally.
 */
am_status_t am_machine_init_with_profile(am_machine_t *machine,
                                         const am_machine_profile_t *profile);

/*
 * Resets machine and cascades reset to every subsystem. Idempotent:
 * calling it twice in a row produces the same state as calling it once.
 * Requires the machine to have been initialized first.
 *
 * THE ORDER IS HISTORICAL, NOT INCIDENTAL (ADR-0015 Decision 9):
 * timing -> chipset -> memory -> bus -> cpu. The clock is returned to
 * the origin of machine time FIRST, so that the CPU's own two reset
 * vector fetches are timed naturally through the bus path onto a clock
 * that will not be reset out from under them; the bus's bookkeeping is
 * zeroed BEFORE those fetches, because the boundary charge that follows
 * them is computed from it; and the CPU goes last because it is the one
 * subsystem whose reset performs real bus cycles.
 *
 * The machine then charges the M68000 User's Manual Table 8-14 RESET
 * row, 40(6/0), as an instruction-boundary remainder. RESET therefore
 * ENDS AT cck == 20 - four granted word cycles (8 CCK) plus a 12-CCK
 * remainder - with the beam on slot 20 of line 0 of frame 0, an even,
 * CPU-eligible slot.
 *
 * X-P15 (disclosed): the reset sequence performs FOUR of its six
 * documented reads. The missing pair is the handler prefetch this model
 * does not perform (disclosed simplification S-1), the same shortfall
 * recorded across the campaign's other Table 8-14 entries. The
 * documented 40 clocks are charged in full regardless: the total is the
 * documented one, and only its split between bus time and idle time
 * differs.
 *
 * The CPU publishes nothing for reset - its last_instruction_timing
 * reads NONE afterwards (R0326's decision, unchanged). The RESET row is
 * charged by the machine, which is the component that knows a reset
 * happened.
 */
am_status_t am_machine_reset(am_machine_t *machine);

/*
 * ADR-0013, Decision 2 (verbatim - this is the definition, not a
 * paraphrase of it):
 *
 * `am_machine_step` advances the machine by the smallest amount of
 * machine time after which the whole machine is again in a
 * consistent, observable state. A step begins at an instruction
 * boundary, or with no CPU executing, and is exactly one of: (i) one
 * CCK, when the CPU is not executing — not yet driven by the step
 * (R0325–R0326), in the stopped state (User's Manual Section 6,
 * STOP), or halted (double bus fault; not modelled); (ii) the
 * CCK-exact duration of one exception-processing sequence (User's
 * Manual Table 8-14), when an exception is recognised at the boundary
 * at which the step begins — pending interrupts are sampled at the
 * start of a step (Section 6.3.2, "between instruction executions"),
 * never left recognised-but-unprocessed between steps, and a stopped
 * CPU leaves the stopped state through exactly this clause; (iii)
 * otherwise, the CCK-exact duration of one instruction, bus waits
 * included. In every case time advances only through one-CCK ticks,
 * and which clause applies is a function of machine state, never of
 * the caller.
 *
 * R0325 implemented clause (i)'s not-yet-driven case: one
 * am_timing_tick per call, and nothing else. R0352 implemented CLAUSE
 * (iii). R0353 completes the definition with CLAUSE (ii) and clause
 * (i)'s STOPPED case, together with the boundary interrupt poll
 * (ADR-0015 Decisions 10 and 11). ALL THREE CLAUSES ARE NOW REAL, and
 * which one applies is a function of machine state, never of the
 * caller. The R0002 placeholder step_count this replaces is gone: a
 * count of steps has no historical meaning, and timing.cck is the count
 * of machine time.
 *
 * WHAT A STEP DOES, IN ORDER:
 *
 *   1. THE BOUNDARY POLL. The step reads the level the chipset presents
 *      on IPL2-IPL0 (am_chipset_ipl) at the boundary CCK the step
 *      begins on - the MC68000 samples interrupts "between instruction
 *      executions" (User's Manual Sec 6.3.2). R0563 (ADR-0023 Amendment
 *      A2): Figure 5-11 (UM p.5-10) places the sample in the instruction's
 *      LAST BUS CYCLE, so for a level a REGISTER WRITE changed the poll
 *      reads what Paula presents at the request CCK of that bus cycle
 *      (am_chipset_ipl_at, convention CC-41: a write is not seen before
 *      its CCK + 3); for a level a chipset EVENT changed it reads the
 *      level at the boundary CCK (H-7, restated).
 *      Level 7 is presented to the CPU only on a TRANSITION to it (a
 *      held 7 must not retrigger - NMI is edge-sensitive); levels 1-6
 *      are level-sensitive and are presented every step, the CPU's own
 *      mask deciding them. The previously presented level lives on the
 *      bus, because the sampler is the machine's (ADR-0015 Decision 10,
 *      closing an open choice ADR-0012 deliberately left).
 *
 *   2. CLAUSE (ii), if the CPU TAKES the request: the entry IS the
 *      whole step. Its frame pushes and vector read are ordinary timed
 *      bus cycles - and, since R0451 (ADR-0024 A1), so is its interrupt
 *      acknowledge, one E-synchronized CPU-space cycle at its start -
 *      and the step charges the boundary from what the entry PUBLISHED
 *      - Table 8-14's Interrupt 44(5/3) as printed, convention X-C7
 *      until R0451 and EXACT since (X-C7 discharged) - read from
 *      last_instruction_timing.n exactly as clause (iii) reads it, the
 *      acknowledge's E wait composing on top (20 + dur CCK plus any
 *      slot wait). One charging path, no special case. A stopped CPU
 *      leaves the stopped state through this clause and through no
 *      other.
 *
 *   3. CLAUSE (i), if the CPU is STOPPED and nothing was taken: exactly
 *      one CCK, and the CPU is not offered an instruction. STOP's
 *      "halt until interrupt" half, which R0301 disclosed as
 *      unobservable in a single-call execution model, is observable
 *      here - this is the loop that model was missing.
 *
 *   4. CLAUSE (iii) otherwise: one instruction, charged at its
 *      documented cost with bus waits included.
 *
 * EXCEPTION PRIORITY (Table 6-3). At a boundary the only externally
 * pending exception is the interrupt; an instruction's own exceptions
 * arise inside clause (iii). There is therefore nothing to arbitrate
 * yet, and no arbiter is written for a one-element set. The obligation
 * to revisit is named in am_machine.c at the poll itself, where a
 * second boundary-pending source would have to be ordered against this
 * one - Custom Chipset (Paula, hence real sources), trace, or an
 * external reset.
 *
 * HOW A STEP IS CHARGED (ADR-0015 Decision 5). The step zeroes the
 * bus's granted-cycle count, does the work clause (i), (ii) or (iii)
 * calls for, and then charges the boundary remainder: the published n,
 * in CCK, minus the time the bus cycles already consumed. Bus cycles
 * are charged when they occur; the remainder is charged at the end; the
 * total is exactly the documented n (ADR-0013 Decision 3(c)). MAXIMUM
 * and CONVENTION values are charged as published - a recorded
 * convention, never a silent approximation. Clause (i) has no published
 * cost to charge: a halted step is one CCK, elapsed idle.
 *
 * ON FAILURE (ADR-0015 Decision 6). If the instruction - or clause
 * (ii)'s entry - returns a
 * non-AM_OK status, the step returns THAT status, charges NO remainder,
 * and leaves every already-granted cycle charged: a grant that happened
 * cannot be uncharged. The CPU is untouched (the handlers' existing
 * contract). No poisoned flag is set - a repeated step retries the same
 * instruction and fails identically, so the machine stays
 * deterministic, but it is NO LONGER ON THE HISTORICAL TIMELINE,
 * because real MC68000 hardware has no such failure. Adding state to
 * record that would need an owner and a reset story for a case the
 * model defines as non-historical.
 *
 * A refuse-to-charge branch exists for one more case, disclosed rather
 * than hidden: an execution that returns AM_OK while publishing no
 * usable cost (kind NONE or UNAVAILABLE) charges no remainder and
 * returns an error, instead of silently becoming a zero-cost
 * instruction. It is structurally unreachable today - every one of the
 * CPU's 1,165 dispatch rows publishes - and exists so that a future
 * Release adding an ungated row is caught by a failing test rather than
 * by a drifting clock.
 *
 * R0352'S TWO INTERIM POSTURES ARE CLOSED. A stepped STOP now halts,
 * and an interrupt CAN be recognised at a boundary. What remains open
 * is disclosed rather than implied: no REAL interrupt source exists
 * yet - am_chipset_t's presented level is deterministic interface state
 * that tests drive, and Paula's INTENA/INTREQ, a second independent
 * masking layer upstream of the SR mask, arrive with the Custom Chipset
 * milestone. H-6 (the Amiga's own autovectored acknowledge duration and
 * E-clock phase) is likewise open, which is exactly why the entry cost
 * is published as convention X-C7 rather than as an exact figure.
 * (R0451, ADR-0024 A1: that paragraph is R0353's and is kept as
 * written. Paula arrived at R0407; H-6 is REPAID - the entry performs
 * the acknowledge as an E-synchronized cycle - and the entry cost is
 * published EXACT, X-C7 discharged.)
 *
 * A machine that has been initialized but never reset steps
 * deterministically from the init-state CPU - pc 0, all registers 0 -
 * which is a legitimate bench posture, not an error. HISTORICAL
 * OPERATION BEGINS AT am_machine_reset, which is what places the CPU at
 * the reset vectors and the clock at the documented cost of having done
 * so.
 */
/*
 * R0520 (ADR-0068 D1, ratified 2026-10-03) - THE BOUNDARY'S MACHINE-SIDE
 * DUTIES MOVE INTO THE STEP, on the host schedule, for every driver. At the
 * end of every successful step that closes one or more lines (the bus's open
 * serial changed during the step), after the step's Paula duties (ADR-0067
 * D3 (ii)), the step counts the non-reset-only serials it closed (S..S+k-1),
 * waits for Denise to S+k-2 (a no-op on the host schedule), merges the
 * collision accumulators into CLXDAT under ADR-0066 D4's rule and Erratum E1
 * (also ORing the post-filter mask into chipset.clx_merged, which the next
 * barrier hashes), and delivers Denise's rows. So the board, the measurement
 * images, the research tools and every harness that steps the machine get the
 * merge where the line loop gets it. On the deferred schedule (test-only) the
 * step performs none of this: am_machine_line_advance does, after its steps.
 *
 * With no line attached the bus retains no closed record (nothing is hashed),
 * so a step-only driver cannot fail on the closed-record FIFO's capacity.
 * With a line attached the step does not pop the FIFO (the barriers do), and
 * a push refused by a full FIFO fails the step with AM_ERROR_CAPACITY at that
 * clock (R-0068-FIFO). Lines closed by am_bus_elapse outside a step get no
 * boundary: their collision bits merge at the next step's boundary through
 * Denise's fold.
 */
am_status_t am_machine_step(am_machine_t *machine);

/*
 * R0517 (Manifest v2.1 §17.3; ADR-0063 D1, D4, D5; ADR-0064 D3) - THE LINE
 * LOOP AND ITS BARRIER, around am_machine_step and changing nothing inside it.
 *
 * am_machine_line calls am_machine_step until the beam has passed the current
 * line's last colour clock, and returns at that STEP boundary (a step is one
 * instruction, one interrupt entry, or one colour clock while STOPped - the
 * three clauses am_machine_step documents above). Lines are 227 colour clocks
 * on the PAL reference machine (ADR-0040: long/short FRAMES differ in line
 * count, never in line length), so the line index is cck / 227 and a step
 * that spans k line ends returns lines_ended = k; the caller's k barriers run
 * at that one boundary, in line order (ADR-0063 D1 (1)).
 *
 * THE BARRIER (D4, D5) in this release is the hash: FNV-1a 64 over the line's
 * chip- and slow-RAM write stream and the medium's write stream (the bus
 * process is the only writer of all three - R0517 taps them), the timing, the
 * 68000's registers and the chipset's and drive's scalar state named in
 * specs/line_loop.md. R0521 (ADR-0069) completes the field list; R0518 adds
 * the line record and Denise's deltas; R0520 the HAL-side models' steps. Here
 * the merge that remains is EMPTY and the order of the barrier is the code's.
 * [R0521 (ADR-0069 D1-D5, ratified 2026-10-03): the hash is now a CHAIN of
 * eight group hashes - group 0 exactly the sequence above (R0520's barrier
 * hash, kept byte for byte), groups 1-7 the rest of the timing and the bus's
 * value fields, the 68000, the chipset, the two CIAs, the drive with the
 * medium's presence and identity and the track-write stream, the memory
 * overlay, and the driver's terms (the models' hash and the publications) -
 * every field by name, every exclusion by name (the table beside
 * line_barrier, checked by tests/check_hash_coverage.sh).]
 *
 * The state lives in the CALLER's am_line_t, not in am_machine_t: the board
 * image asserts sizeof(am_machine_t) (main.c), and this release changes no
 * machine structure (R0521, ADR-0069 D4/D6: am_drive_t gains medium_id and
 * am_bus_t fields_closed - machine state, not line state). The write taps are process-wide (one machine per
 * process on the host and on the board); am_line_attach installs them,
 * am_line_detach removes them. [R0520 (ADR-0068 D1): am_machine_t now also
 * records whether a line is attached (line_attached, mirrored into
 * bus.den_retain), and a second attach is refused while a line holds the
 * taps. The boundary's merge and row delivery moved into am_machine_step on
 * the host schedule, and the line call into two phases - see below.]
 *
 * A write made inside a step that spans several lines cannot be attributed
 * to one of them without the per-clock stamp R0518's record brings; R0517
 * folds the whole step's stream into the FIRST of the k barriers. Both runs
 * of a determinism check fold identically, so the check holds; the
 * attribution is R0518's. [R0521 (ADR-0069 D7, R-SK11): the fold is
 * ratified as a reading of ADR-0063 D1 - a k-line boundary's write streams
 * (memory, medium, track) and its publications reach its FIRST barrier;
 * barriers 2..k hash the same live scalars, the models' hash, empty streams
 * and an empty publication digest. Per-line attribution inside such a
 * boundary is not provided.]
 */
typedef struct am_line {
    uint64_t line_index;    /* the serial of the line whose barrier ran last (R0518; was cck / 227) */
    uint64_t stream_hash;   /* FNV-1a over the writes since the last barrier  */
    uint64_t barrier_hash;  /* the last barrier's hash                        */
    uint32_t lines_ended;   /* lines ended by the last am_machine_line(_barriers) call (R0520) */
    uint32_t steps;         /* steps the last am_machine_line(_advance) call took (R0520) */
    uint64_t barriers;      /* barriers run since attach                      */
    uint64_t writes;        /* chip/slow byte writes tapped since attach      */
    void (*on_barrier)(void *ctx, uint32_t frame, uint16_t vpos,
                       uint64_t line_index, uint64_t hash);
    void *on_barrier_ctx;
    /*
     * R0521 (ADR-0069 D5, D3, D8, ratified 2026-10-03) - THE DRIVER'S TERMS,
     * data and not a callback (ADR-0068 D2's "no callback into the driver"
     * stands). The driver writes model_hash, pub_digest and pub_count OUTSIDE
     * both phases' calls, never during them; am_line_attach initialises them.
     *   model_hash  the HAL-side models' state (am_kbd_model_hash,
     *               am_pointing_model_hash), hashed in group 7 at EVERY
     *               barrier; 0 at attach, its value for a driver without models.
     *   pub_digest, pub_count  the publications: the driver FOLDS each
     *               processed input event (applied or refused) into them; the
     *               machine hashes them in group 7 at a call's FIRST barrier
     *               and only then resets them to (offset basis, 0), their value
     *               at attach - the write stream's pattern.
     * The machine alone writes the rest:
     *   group_hash  the eight group hashes of the last barrier, written by
     *               the barrier before on_barrier (whose signature is
     *               unchanged), for AMBAR2's group mode;
     *   trk_stream, trk_writes  the track-write stream (FNV-1a over each
     *               guest word stored into the drive's track buffer, its
     *               index and value as two uint16_t), hashed in group 5 and
     *               reset to the basis at every barrier; its count since
     *               attach. Not counted in `writes`.
     */
    uint64_t model_hash;
    uint64_t pub_digest;
    uint32_t pub_count;
    uint64_t group_hash[8];
    uint64_t trk_stream;
    uint64_t trk_writes;
} am_line_t;

#define AM_LINE_CCK 227u
#define AM_LINE_FNV_INIT 0xcbf29ce484222325ull

uint64_t am_line_fnv1a64(uint64_t h, const void *p, size_t n);
/*
 * R0520 (ADR-0068 D1, D2) - ATTACHMENT AND THE TWO PHASES.
 *
 * am_line_attach is refused (AM_ERROR_INVALID_ARGUMENT) while any line holds
 * the process-wide taps; otherwise it installs them, marks the machine
 * attached (line_attached, bus.den_retain) and discards whatever an earlier
 * attachment left: it empties the closed-record FIFO, the reset-only digest
 * list and the accumulated mask, so its barriers hash only records closed
 * while it is attached. A driver that wants a reset's record in its first
 * barrier attaches before that reset (the exporter does, D6).
 * am_line_detach matches the line against the taps' owner only, so it works
 * even after the machine was cleared by memset; it clears the machine's two
 * flags.
 *
 * The line call is split: am_machine_line_advance steps until the bus's open
 * serial changes (the boundary's duties ran at the end of the last step on
 * the host schedule; on the deferred schedule this phase performs them after
 * its steps) and reports `steps`; am_machine_line_barriers runs one barrier
 * per closed, non-reset-only serial, in order, and reports `lines_ended` -
 * its first barrier hashes chipset.clx_merged and clears it. A driver runs the
 * HAL-side models' machine-facing steps between the two, so every barrier of
 * the boundary hashes the image after them (ADR-0063 D4 (b), (d)).
 * am_machine_line is the two in sequence. All three return
 * AM_ERROR_INVALID_ARGUMENT unless `line` is this machine's attached line.
 */
am_status_t am_line_attach(am_machine_t *machine, am_line_t *line);
am_status_t am_line_detach(am_machine_t *machine, am_line_t *line);
am_status_t am_machine_line(am_machine_t *machine, am_line_t *line);
am_status_t am_machine_line_advance(am_machine_t *machine, am_line_t *line);
am_status_t am_machine_line_barriers(am_machine_t *machine, am_line_t *line);

/*
 * R0520 (ADR-0068 D5) - THE LINE WATCH, for a driver that steps the machine
 * itself (the board's Kickstart loop; R0521: and the new-machine exporter's
 * field tick). It lives in the machine's header because it encapsulates
 * bus.den_serial and bus.fields_closed, which the HAL must not read directly
 * (Manifest Sec 14.2). am_line_watch_step, called after every step (or line
 * advance), returns AM_LINE_WATCH_LINE when it closed a line (the serial
 * changed), with AM_LINE_WATCH_FIELD as well when the bus closed a field
 * (R0521, ADR-0069 D6 amending ADR-0068 D5: bus.fields_closed changed - the
 * bus's own wrap predicate, ADR-0066 D3, no longer timing.frame; a field
 * closes only at the line wrap, so FIELD always comes with LINE; in case (a),
 * a RESET instruction whose last grant falls at hpos 226 of a field's last
 * line, there is no FIELD although timing.frame advanced); it updates its
 * baseline. am_line_watch_rebase takes a new baseline after the driver's
 * boundary callbacks: a machine reset inside them closes the open record as
 * reset-only and changes the serial, and without the rebase the next step
 * would report a boundary that did not happen (fields_closed is touched by
 * no reset, so a reset alone never makes a FIELD).
 */
typedef struct am_line_watch {
    uint64_t serial;
    uint64_t fields;   /* R0521 (ADR-0069 D6): bus.fields_closed at the baseline (was `frame`) */
} am_line_watch_t;
#define AM_LINE_WATCH_LINE  1u   /* the step closed a line (the serial changed) */
#define AM_LINE_WATCH_FIELD 2u   /* and the bus closed a field (R0521: fields_closed changed) */
void     am_line_watch_init  (am_line_watch_t *w, const am_machine_t *m);
unsigned am_line_watch_step  (am_line_watch_t *w, const am_machine_t *m);
void     am_line_watch_rebase(am_line_watch_t *w, const am_machine_t *m);

/*
 * R0518 (ADR-0066 D7, R-DN2) - TEST-ONLY helpers for the harnesses that drove
 * the Reference's deferred Denise through am_chipset_denise_sync and read her
 * row through am_chipset_display_line. am_machine_denise_continue replays the
 * OPEN record's clocks up to the beam's current clock (never a clock twice);
 * the close of the line replays the rest. am_machine_last_row reads the
 * newest row Denise produced (the ring's last slot) without popping it. Never
 * a trigger in the model: nothing in src/ calls either.
 */
am_status_t am_machine_denise_continue(am_machine_t *machine);
am_status_t am_machine_last_row(const am_machine_t *machine, am_display_line_t *out);

/*
 * R0518 (ADR-0066 D1): am_chipset_t carries ONE wiring pointer, den_rec -
 * the bus-owned open line record the write path and bpl_tick's landing
 * append to. Two machines in identical states point at their own records,
 * so the whole-chipset memcmp the determinism suites use since R0393
 * (test_ports.c's idiom) is replaced by this comparator: every byte of the
 * chipset except that pointer. The precedent is machine_wiring_is_sound's
 * exclusion of am_memory_t's wiring pointers (R0406).
 */
int am_chipset_state_equal(const am_chipset_t *a, const am_chipset_t *b);

/*
 * Marks the machine as shut down. Symmetric with am_machine_init.
 * After this call, the machine must be reinitialized before further use.
 */
am_status_t am_machine_shutdown(am_machine_t *machine);

/*
 * R0436 (ADR-0044 D2) - wire a HAL display sink to the composed machine.
 * THE E3 WIRING SITE (ADR-0015): am_machine is the one component that
 * sees every subsystem, so the platform wires its framebuffer sink
 * THROUGH the machine here rather than reaching into &machine->bus. This
 * is the display half of the same discipline that concentrates the
 * bus/memory/chipset wiring in am_machine_init; it is a separate call
 * because the sink is a HAL implementation the machine layer cannot name
 * at init time (am_display_sink_t is a pure function-pointer type - no
 * platform dependency crosses §14.3).
 *
 * `sink` is BORROWED and must outlive the attachment; nothing is copied.
 * Off by default: a machine that never calls this runs bit-identically.
 * Passing NULL detaches (identical to am_machine_detach_display_sink).
 * Returns AM_ERROR_INVALID_ARGUMENT for a NULL machine,
 * AM_ERROR_NOT_INITIALIZED for one not yet composed.
 */
am_status_t am_machine_attach_display_sink(am_machine_t *machine,
                                           const am_display_sink_t *sink);

/* Detaches the display sink. Off by default; this restores that. */
am_status_t am_machine_detach_display_sink(am_machine_t *machine);

/*
 * R0438 (ADR-0046 D2) - wire a HAL audio sink to the composed machine.
 * THE E3 WIRING SITE (ADR-0015), the audio half of the same discipline
 * that concentrates the bus/memory/chipset/display wiring: the platform
 * wires its audio device's sink THROUGH the machine here rather than
 * reaching into &machine->bus, so the bus field stays private and one
 * wiring site holds. am_audio_sink_t is a pure function-pointer type - no
 * platform dependency crosses §14.3.
 *
 * `sink` is BORROWED and must outlive the attachment; nothing is copied.
 * Off by default: a machine that never calls this runs bit-identically.
 * Passing NULL detaches (identical to am_machine_detach_audio_sink).
 * Returns AM_ERROR_INVALID_ARGUMENT for a NULL machine,
 * AM_ERROR_NOT_INITIALIZED for one not yet composed.
 */
am_status_t am_machine_attach_audio_sink(am_machine_t *machine,
                                         const am_audio_sink_t *sink);

/* Detaches the audio sink. Off by default; this restores that. */
am_status_t am_machine_detach_audio_sink(am_machine_t *machine);

/*
 * R0462 (ADR-0061 D6, D5.4) - THE DISKETTE'S THREE ENTRIES, and the
 * machine layer's side of ADR-0059 D10: they are what R0463 calls when a
 * file on the SD card becomes a disk in the drive, and they are the E3
 * wiring site's shape again - each forwards to the drive, so am_drive_t's
 * fields stay the drive's (Manifest §15.6).
 *
 * WHEN THEY ARE LEGAL: only BETWEEN MACHINE STEPS, including before the
 * first one (ADR-0059 D3). Nothing enforces it, exactly as nothing
 * enforces when a key is pressed; it is the caller's contract, and it is
 * what keeps the model deterministic - a medium's bytes change only
 * between steps or through the decoder.
 *
 * INSERT takes CALLER-OWNED storage that must outlive the attachment (the
 * am_bus_trace_attach contract, again). It is REFUSED over a diskette
 * that is already in the drive: a swap is eject -> load -> insert, so the
 * outgoing image gets its pending track decoded before it leaves.
 *
 * EJECT decodes a dirty track into the diskette being removed, sets the
 * change latch (CHNG* low, "whenever a disk is removed") and invalidates
 * the track. With no diskette it is a no-op returning AM_OK. A write in
 * progress completes in the controller either way (D4.2).
 *
 * WRITES-QUIET answers the question R0463 must ask before it writes an
 * image back: is every decodable guest write already in the medium's
 * bytes? quiet = 1 when the controller has nothing pending AND the track
 * buffer is not dirty, or when there is no diskette. It also returns the
 * colour clock of the last recorded write and the medium's `generation`,
 * the change indicator R0463 compares against its own mark (0 with no
 * medium, where it means nothing - the caller owns the ejected medium and
 * reads the counter directly).
 *
 * Returns AM_ERROR_INVALID_ARGUMENT for a NULL machine (or a NULL medium,
 * a NULL output, or an insert over a present one) and
 * AM_ERROR_NOT_INITIALIZED for a machine not yet composed.
 */
am_status_t am_machine_disk_insert(am_machine_t *machine,
                                   am_disk_medium_t *medium);
am_status_t am_machine_disk_eject(am_machine_t *machine);
am_status_t am_machine_disk_writes_quiet(const am_machine_t *machine,
                                         int *out_quiet,
                                         uint64_t *out_last_write_cck,
                                         uint32_t *out_generation);

/*
 * R0521 (ADR-0069 D4; Manifest Sec 14.2) - the inserted medium's identity,
 * am_drive_t.medium_id: FNV-1a 64 over its bytes, computed at insert; 0 with
 * no medium (and for a NULL machine). A driver reads it here, never from the
 * struct - the exporter records a disk insert by it.
 */
uint64_t am_machine_medium_id(const am_machine_t *machine);

#ifdef AM_EXT_DRIVES
/*
 * R0570 (ADR-0091 D6.1; spec 9.1) - THE DISKETTE'S ENTRIES WITH A UNIT, 0..3
 * (0 = DF0). A unit above the profile's ext_drives is AM_ERROR_INVALID_ARGUMENT
 * (am_machine_medium_id_unit: 0). The unit-less entries above are unit 0.
 * Insert and eject end with the merged word's recompute, whose refusal is
 * returned (AM_ERROR_NOT_INITIALIZED). Same legality as above: between steps.
 */
am_status_t am_machine_disk_insert_unit(am_machine_t *machine, unsigned unit,
                                        am_disk_medium_t *medium);
am_status_t am_machine_disk_eject_unit(am_machine_t *machine, unsigned unit);
am_status_t am_machine_disk_writes_quiet_unit(const am_machine_t *machine, unsigned unit,
                                              int *out_quiet,
                                              uint64_t *out_last_write_cck,
                                              uint32_t *out_generation);
uint64_t am_machine_medium_id_unit(const am_machine_t *machine, unsigned unit);

/*
 * R0572 (ADR-0091 Amendment A1.1, RATIFIED by Francesco 2026-11-25; spec 6.2) - THE DRIVE LIGHT'S READ, one read-only entry beside
 * am_machine_disk_writes_quiet_unit: the unit's motor latch (am_drive_t.motor, 0 or 1), the colour clock at which the drive last stored a word
 * (kept by an eject, zero after DRESB) and the machine's clock (timing.cck, the value the drive's own `now` is). A unit above the profile's
 * ext_drives, a NULL machine or a NULL out are AM_ERROR_INVALID_ARGUMENT; a machine not initialised AM_ERROR_NOT_INITIALIZED. It writes nothing
 * and calls nothing; legal between steps only, as every unit entry. A driver reads it here, never from the struct.
 */
typedef struct { uint8_t motor; uint64_t last_write_cck; uint64_t now_cck; } am_drive_light_t;
am_status_t am_machine_drive_light_unit(const am_machine_t *machine, unsigned unit, am_drive_light_t *out);

/*
 * R0572 (ADR-0091 A1.1, extended by a dated note in the same amendment; spec 9.4): the bus's two diagnostic counters, read for the status line
 * (R0570's C2-4): `twosel` (boundaries at which a serving unit was called with deliver 0) and `pbon_sel3` (CIA-B CRA writes with PBON set while DF3
 * is attached). Read-only; NULL arguments are INVALID_ARGUMENT.
 */
am_status_t am_machine_xd_counters(const am_machine_t *machine, uint32_t *out_twosel, uint32_t *out_pbon_sel3);
#endif

/*
 * R0528 (ADR-0072 D1) - give the machine a caller-owned presentation log
 * (include/aminds/am_present.h). From then on the bus does not call the display
 * and audio sinks inside the clock: it appends rows and samples to the log, and
 * the machine drains it at the end of every successful am_machine_step and
 * of am_machine_reset. Call it after the sinks are attached (a later attach or
 * detach drains first). Refused (AM_ERROR_INVALID_ARGUMENT) for a NULL machine
 * or log, a log already attached - which includes a call from inside a logged
 * machine's own sink callback - and a machine on the deferred schedule; a
 * machine not composed returns AM_ERROR_NOT_INITIALIZED. There is deliberately
 * no public drain: a harness that advances the bus without a step calls
 * am_bus_present(&machine.bus), declared in am_bus.h.
 */
struct am_present_log;
am_status_t am_machine_present_start(am_machine_t *machine, struct am_present_log *log);

/*
 * R0532 (ADR-0072 A1.D1): declare the presentation log's copy range after
 * am_machine_present_start and before the first step; see am_bus_present_window
 * for the refusals. A machine not composed returns AM_ERROR_NOT_INITIALIZED. The
 * default (never called) is the whole row of every line.
 */
#ifdef AM_CORES
/*
 * R0541 (ADR-0080 D4.2, D8.4 site 9, D3.4; RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi.") - THE CORES
 * SCHEDULE. Denise's replay runs on a worker (a host thread, a secondary core) that calls am_cores_worker_run(&machine->cores) between
 * its own waits on &machine->cores.P.pub; every other component stays on the caller's core (core 0).
 *
 * am_machine_cores_start: after am_machine_present_start (a cores machine is logged), between steps. `clock` is the deadline hook
 *   (D10.2; NULL = no deadline). Refused (AM_ERROR_INVALID_ARGUMENT) as am_bus_cores_start refuses.
 * am_machine_cores_stop: the `quiesce` wait (replayed_serial >= pub: the worker is idle with nothing left to do), then the started flag
 *   and den_cores cleared; NOT a drain (rows in the ring stay there). AM_OK; AM_ERROR_WORKER_STALLED with the stall record (the machine
 *   then stays started); AM_ERROR_INVALID_ARGUMENT from inside a sink callback or on a machine whose cores are not started. It does not
 *   stop the worker: the caller joins or parks it after the return.
 * After the stop: a step is refused (AM_ERROR_INVALID_ARGUMENT), the window call stays refused, am_machine_shutdown is allowed.
 * PRECONDITIONS THE MACHINE CANNOT CHECK (R-TEARDOWN): re-initialising the machine (am_machine_init after am_machine_shutdown) and any
 *   whole-struct copy of am_machine_t require am_machine_cores_stop first, and the worker joined or parked - the worker reads the pool
 *   and writes Denise until the stop returns. am_machine_shutdown on a started machine is refused (AM_ERROR_INVALID_ARGUMENT).
 * On a cores machine am_machine_denise_continue and am_machine_last_row are refused (they read Denise from core 0, D3.5).
 */
am_status_t am_machine_cores_start(am_machine_t *machine, const am_cores_clock_t *clock);
am_status_t am_machine_cores_stop(am_machine_t *machine);
#ifdef AM_CORES_SWITCH
/* D2.2, D8.4 sites 1-2 (tripwire images and T-SWITCH only): the field's class, at a field boundary - a step that has just closed a field;
 * refused otherwise. p != 0: P, the worker replays; 0: S, inline on core 0. P -> S runs the `drain-switch`; S -> P publishes nothing. */
am_status_t am_machine_cores_set_class(am_machine_t *machine, int p);
#endif
#endif

am_status_t am_machine_present_window(am_machine_t *machine, unsigned first_line, unsigned lines,
                                      unsigned first_period, unsigned periods);

#endif /* AMINDS_AM_MACHINE_H */
