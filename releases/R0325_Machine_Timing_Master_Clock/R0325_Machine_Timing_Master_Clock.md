# Release R0325
## Machine Timing — The CCK Master Clock

**Release ID:** R0325
**Status:** FROZEN (2026-08-22 — Host-Side validation confirmed on
Debian ARM64: 127 new checks, 19,296 total, zero failures, zero
warnings; Bare-Metal Target Validation Not Applicable). Gate 2 approved
by Francesco on 2026-08-22 after three independent Fable reviews.
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing —
provisional reference configuration, confirmed by Francesco 2026-08-22
(ADR-0013 Decision 4), to be absorbed by the machine-profile mechanism
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — this Release opens
it
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0325 opens the Machine Timing milestone with the smallest Release that
gives the virtual Amiga a real clock: `am_timing_t` becomes the colour-
clock (CCK) master clock with derived beam counters for both video
standards, and `am_machine_step` — a placeholder since R0002 — acquires
the historical meaning ADR-0003 required this milestone to define. It is
the first Release of the Machine Timing milestone and the first executed
under the design-phase model override recorded in `CLAUDE.md` (Fable 5 at
effort Max for Gates 0–2).

It was preceded by a Research phase (Roadmap Sec 6), recorded in
`docs/research_machine_timing_ground_truth.md`, and by a milestone-wide
architecture design, `docs/machine_timing_architecture.md`, which this
Release implements the first slice of. Both were produced before any
Release scope was fixed, as the opening instruction required ("treat as
Research first").

---

# 2. Architectural Rationale

Full reasoning lives in **ADR-0013**
(`docs/adr/0013-cck-master-clock-and-machine-step.md`, Accepted
2026-08-22) and in `docs/machine_timing_architecture.md`. Summary:

- **Time is a CCK counter owned by the timing subsystem.** The 68000 clock
  is exactly twice it (AHRM: "processor is twice this"); every documented
  CPU timing converts to whole CCK. No frequency enters the machine
  (Manifest Sec 17.2: "The host processor clock does not define Amiga
  time").
- **`am_machine_step` is a quiescence boundary, conditioned on machine
  state:** one CCK when the CPU is not executing (not yet driven,
  stopped, or halted); one exception-processing sequence when one is
  recognised at the boundary the step begins at (interrupts are sampled
  at the start of a step); otherwise one instruction, CCK-exact. R0325
  implements the not-yet-driven case; the placeholder `step_count` is
  retired.
- **The execution model for the whole milestone is fixed now** (CPU-
  driven, bus-synchronised, lazy chipset catch-up — ADR-0013 alternative
  A3), so that this Release's clock API is shaped for what R0326/R0327
  will hang on it, and so that Gate 2 reviews the direction once rather
  than piecemeal.
- **Video standard is a machine-profile parameter** (Manifest Sec 15.2);
  both AHRM constant sets are implemented and tested; the machine
  provisionally selects PAL through one named constant.
- **One deferred obligation closes and two are closed at design level:**
  ADR-0003's step redefinition is discharged; the registry's transient-PC
  item (no new CPU state needed under A3) and ADR-0012's re-examination
  trigger are closed at design level with a recorded argument, and owe
  structural confirmation against the implemented bus path at R0327.

---

# 3. Engineering Goal

Implement the CCK master clock and the beam counters exactly as
`specs/master_clock_semantics.md` states, redefine `am_machine_step` as
one CCK, remove `step_count`, and prove it with host-side tests — with
zero diff on the CPU, Memory, Chipset, status and HAL sources.

---

# 4. Scope

### Included

- `am_timing_t` real: `standard`, `cck` (64-bit), `hpos`, `vpos`,
  `frame`; `am_timing_init(timing, standard)`, `am_timing_reset`,
  `am_timing_tick`, `am_timing_line_length`, `am_timing_lines_per_frame`
- Historical constants for PAL and NTSC (line lengths, lines per frame,
  CCK per frame, CCK Hz as documentation constants, 2 CPU clocks per CCK)
- The NTSC 227/228 alternation under the documented H-1 convention
- `AM_MACHINE_VIDEO_STANDARD` (PAL, provisional) in `am_machine.h`
- `am_machine_step` = `am_timing_tick` (ADR-0013's idle clause);
  `step_count` removed from `am_machine_t`
- `tests/machine/test_machine_skeleton.c` updated in place (step test
  reads `timing.cck`); new `tests/machine/test_timing_master_clock.c`
- `CMakeLists.txt`: one new test executable, `verify` wiring
- ADR-0013 (Accepted 2026-08-22); the Research record, the milestone
  architecture design and the three Gate 2 review reports in this
  Release's `docs/`; the Host-Side validation evidence in `host/`
- `MACHINE_TIMING_MILESTONE_STATE.md` created at the repository root;
  `CLAUDE.md`'s active-milestone pointer updated to it

### Excluded (each a named later Release — ADR-0013, Future Implications)

- Any CPU participation in the step; `am_cpu_execute_instruction` stays
  isolated (R0327)
- CPU instruction timing data (R0326)
- The bus path, arbiter, even-slot rule, wait states (R0327 / ADR-0014)
- Interrupt polling, STOP state, level-7 edge detection (R0327+)
- Interlace / LOF, VHPOSR encoding, Copper/DMA slot tables (Custom
  Chipset milestone)
- Memory regions and their timing classes (Memory System milestone)
- Real-time pacing, any HAL interface, any Raspberry Pi 4 work
- `am_machine_run_*` convenience functions (added when first needed)

---

# 5. Dependencies

R0002's lifecycle (`am_machine_init/reset/step/shutdown`) and
`am_timing_t` placeholder; ADR-0003 and ADR-0006 (the obligations this
Release discharges); the frozen CPU Architecture milestone as the
unchanged foundation (R0324 and everything before it).

---

# 6. Inputs

- Amiga Hardware Reference Manual, Ch. 1 ("The MC68000 and the Amiga
  Custom Chips", "Amiga Memory System"), Ch. 2 ("Horizontal Beam
  Position", "Vertical Beam Position"), Ch. 6 ("Blitter Operations and
  System DMA", Figure 6-9 — decoded and read from the source image), Ch. 7
  ("DMA Control") — consulted directly; see the Research record.
- M68000 User's Manual, Sections 5, 6.3.2 and 8 (bus cycle and wait
  states; interrupt pending semantics; instruction execution times —
  every Section 8 table transcribed into the Research record). Disclosed
  substitution for the encrypted PRM, as in R0324.
- Manifest Sec 14.3/14.4, 15.2/15.6/15.7, 16.3/16.4, 17.2–17.7,
  18.1–18.3, 20.3/20.4; Roadmap Sec 6, 9, 10.
- ADR-0003, ADR-0004, ADR-0005, ADR-0006, ADR-0011, ADR-0012, and
  CPU_MILESTONE_STATE.md's closing state and Known Architectural Gaps
  Registry — all read in full.

---

# 7. Outputs

- A master clock whose behaviour is a pure function of the number of
  steps taken, for both video standards, reproducing the exact per-frame
  CCK totals of the AHRM's figures.
- `am_machine_step` with a historical meaning; `step_count` gone.
- Research record, architecture design, ADR-0013, specification,
  acceptance tests, and a passing full regression.

---

# 8. Deliverables

```
docs/adr/
    0013-cck-master-clock-and-machine-step.md   (NEW ADR; Accepted)

include/aminds/
    am_timing.h      (real timing subsystem; see specs/master_clock_semantics.md)
    am_machine.h     (AM_MACHINE_VIDEO_STANDARD; step_count removed;
                      am_machine_step doc comment = ADR-0013's definition)

src/machine/
    am_timing.c      (init with standard, reset, tick, two queries)
    am_machine.c     (init passes the standard; step ticks the clock;
                      step_count assignments removed)

tests/machine/
    test_machine_skeleton.c       (step test reads timing.cck)
    test_timing_master_clock.c    (NEW FILE)

CMakeLists.txt   (new test_timing_master_clock executable + verify wiring)

MACHINE_TIMING_MILESTONE_STATE.md   (NEW, repository root)
CLAUDE.md                            (active-milestone pointer)

releases/R0325_Machine_Timing_Master_Clock/   (this folder)
```

`include/aminds/am_cpu.h`, `src/machine/am_cpu.c`,
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_status.h`, `src/hal/**`, and every pre-R0325 test
file other than `test_machine_skeleton.c` are explicitly NOT in this
list.

---

# 9. Acceptance Criteria

R0325 is complete when:

- `aminds_machine` and all test executables build under the R0001
  warnings-as-errors configuration;
- `test_machine_skeleton` passes with its step test reading
  `timing.cck` and every other check unmodified;
- every check in `test_timing_master_clock.c` passes, covering at
  minimum everything `specs/validation_strategy.md` lists: argument and
  initialisation validation; reset semantics and idempotence; PAL line
  and frame boundaries; NTSC alternation per the H-1 convention and its
  frame boundary; exact per-frame totals (70,824 / 59,605); multi-frame
  determinism by `memcmp`; the documentation constants' values; the
  machine-level integration (one CCK per `am_machine_step`, reset to the
  origin, standard preserved, `cpu`/`memory`/`chipset` byte-for-byte
  unchanged by stepping);
- all 88 pre-existing suites pass unchanged;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 8 is empty;
- ADR-0013's status is Accepted and the milestone state file records the
  freeze.

---

# 10. Observable Result

`cmake --build build --target verify` prints every prior Release's checks
plus `test_timing_master_clock`'s, all passing. After `am_machine_init` +
`am_machine_reset`, calling `am_machine_step` 70,824 times on the PAL
machine leaves `timing.cck == 70824`, `timing.frame == 1`, `timing.vpos
== 0`, `timing.hpos == 0` — one historical PAL frame of machine time, and
the first time this project's machine has measured anything in Amiga
time.

---

# 11. Validation

- **Host-Side Automated Validation:** the two suites of Section 9 plus the
  full regression and the static allocation check.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md` (`src/hal/rpi4/main.c` has no connection to
  the machine; nothing under `src/hal/` changes).

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Fable 5 at effort Max — design-phase
  override). Dependency analysis: genuinely new architecture (the master
  clock; the step's redefinition; the milestone's execution model) and
  new timing state. Singleton Release (Gate Model Policy rule 3), escalated
  (rule 13). Treated as Research first, per instruction; scope fixed only
  after the Research record and the architecture design existed.
- **Gate 1 — Specification Approval** (Fable 5): this document,
  `specs/master_clock_semantics.md`, `specs/accuracy_classification.md`,
  `specs/validation_strategy.md`, ADR-0013 (Proposed).
- **Gate 2 — Architecture Review**: COMPLETE and **APPROVED by Francesco,
  2026-08-22**. Three independent reviews, all on Fable under the
  design-phase override (no Opus fallback occurred in any): two
  `gate-architecture-review` passes (`docs/gate2_architecture_review_pass2.md`,
  nine required items; `docs/gate2_architecture_review.md`, two
  conditions) and the independent structured review Francesco specified
  (`docs/adr0013_independent_review.md`, seven required changes, with a
  reconciliation appendix). All three: PASS WITH CONDITIONS, Gate 3 on
  Opus, PAL confirmed, milestone documents kept in this folder. The
  merged, de-duplicated set of ten required textual changes (listed in
  `MACHINE_TIMING_MILESTONE_STATE.md`, "Active Release") was applied to
  ADR-0013, the design document, the Research hypotheses register, this
  Release's specs and the state file; Francesco chose pass A's
  three-clause form for `am_machine_step`'s definition. No change to
  `specs/master_clock_semantics.md`'s interface or behaviour, to the
  acceptance-test list, or to the zero-diff list resulted.
  **Gate 3 model decided and recorded: Opus via
  `gate-new-mechanism-implementation`** (ordinary Gate Model Policy rule
  13; the design-phase override ends at Gate 2; R0325's implementation is
  a fully specified counter with two constant tables). If Gate 3/4
  surfaces a genuine primary-source question, rule 13's second bullet
  applies (`gate-deep-investigation` on Fable, reason recorded).
- **Gate 3 — Implementation Readiness and Execution** (Opus,
  `gate-new-mechanism-implementation`, as decided at Gate 2): COMPLETE.
  Acceptance tests written first — 127 checks across 19 functions, every
  item of `specs/validation_strategy.md` plus one test asserting Section
  10's Observable Result directly, with condition C7's declaration in
  the file header — then the smallest implementation satisfying
  `specs/master_clock_semantics.md`. All 127 passed on the first run.
  The implementation does not exceed the specification (no wrap
  handling, no additional queries, no derivation of `hpos`/`vpos` from
  `cck`, no floating point, no dynamic allocation); H-1 is isolated in
  one internal line-length helper and named in every test message where
  it is load-bearing; `am_machine_step`'s doc comment carries ADR-0013
  Decision 2 verbatim (machine-checked); the `frame` counter's
  unspecified wrap is documented and the placeholder header's stale
  "Roadmap Sec 8" reference is gone. One authoring bug, in the CMake
  wiring rather than in C: a parenthesis in the new `verify` echo string
  aborted the target under `/bin/sh`, fixed with the file's own comma
  punctuation rather than a backslash escape, and disclosed in the
  validation report.
- **Gate 4 — Dual-Layer Validation** (Sonnet): COMPLETE. The
  orchestrating session re-ran a clean configure, both suites and the
  full `verify` itself rather than accepting the Gate 3 report —
  19,296 `[PASS]`, 0 `[FAIL]`, 0 warnings, 89 banners, rc 0; the
  zero-diff list confirmed empty; `grep` confirmed no Hz constant is
  used in `src/machine/` arithmetic; ADR-0013 Decision 2 confirmed
  verbatim in `am_machine.h`. Evidence:
  `host/validation_report_template.md`, which also settles the
  suite-count convention (88 test executables + 2 scripts).
  Bare-Metal Target Validation Not Applicable
  (`target/NOT_APPLICABLE.md`).
- **Gate 5 — Release Freeze** (Sonnet): COMPLETE, 2026-08-22.

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded in `host/`, documentation updated (ADR-0013 Accepted;
`MACHINE_TIMING_MILESTONE_STATE.md` Active Release updated), all
deliverables committed, then pushed per the standing upload schedule.

---

# 14. Out of Scope

Everything in Section 4's Excluded list. Restated: no CPU execution under
the step, no instruction timing data, no bus/arbiter/wait states, no
interrupt polling, no interlace, no memory regions, no HAL, no real-time
pacing, no Raspberry Pi 4 work, no convenience run functions.

---

# 15. Next Release

**R0326 — CPU Instruction Timing Exposure**: the CPU publishes the
documented `n(r/w)` of each executed instruction (Manifest Sec 20.3),
validated per form against the User's Manual's Section 8 tables *and*
against the handler's actual Memory-access count. Then **R0327 — Timed
Bus Path and CPU Wiring** (ADR-0014), where `am_machine_step`'s executing
clause, the even-slot rule, the interrupt boundary poll and the STOP
state arrive together. Sequence and rationale:
`docs/machine_timing_architecture.md`, Sec 12.

---

# 16. Release Directory Structure

```
releases/
└── R0325_Machine_Timing_Master_Clock/
    ├── R0325_Machine_Timing_Master_Clock.md
    ├── specs/
    │   ├── master_clock_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
        ├── docs/
    │   ├── README.md
    │   ├── research_machine_timing_ground_truth.md
    │   ├── machine_timing_architecture.md
    │   ├── gate2_architecture_review.md          (Gate 2 pass B)
    │   ├── gate2_architecture_review_pass2.md    (Gate 2 pass A)
    │   └── adr0013_independent_review.md         (Francesco's independent review)
    └── src/
        └── README.md
```
