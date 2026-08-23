# Release R0326
## CPU Instruction Timing Exposure

**Release ID:** R0326
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64; Gates 0–2 on Fable under the design-phase override, Gate 3
on Opus, Gate 4/5 by the orchestrating session)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(`AM_MACHINE_VIDEO_STANDARD`, provisional reference configuration,
ADR-0013 Decision 4). No baseline parameter is load-bearing for this
Release's validation: instruction timing data is video-standard-
independent (the 68000 clock is 2 × CCK under both standards, ADR-0013
Decision 1).
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — second Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0326 gives the CPU the voice Manifest Sec 20.3 requires: after every
successful execution, `am_cpu_t` states the documented cost of what just
ran — `n(r/w)` from the M68000 User's Manual Section 8, in word bus
cycles (a 32-bit access is two; ADR-0013 Decision 3(a)) — through one
new execution-state field with a machine-readable classification
(`EXACT` / `MAXIMUM` / `CONVENTION` / `UNAVAILABLE` / `NONE`). It is the
mechanism singleton the milestone plan named: it builds the complete
publication machinery, proves it on a form set spanning every structural
class, resolves and discloses the known per-form defects ADR-0013
Decision 3(c) assigned to it (STOP's negative remainder; the DIVS/DIVU
maxima convention; the disclosed exception list), and leaves the
remaining per-family data attachment to a batched campaign (Sec 15).

Nothing is wired and nothing is charged: `am_cpu_execute_instruction`
stays isolated (ADR-0006), `am_machine_step` still means one idle CCK,
and the machine's observable execution behavior is unchanged.

---

# 2. Architectural Rationale

Full reasoning: **ADR-0014**
(`docs/adr/0014-cpu-instruction-timing-exposure.md`, Proposed — note its
numbering preamble: the timed-bus-path ADR that pre-R0326 documents call
"ADR-0014" becomes **ADR-0015**), building on ADR-0013 Decisions 3(a)
and 3(c) and on the milestone design's Sec 7
(`releases/R0325_Machine_Timing_Master_Clock/docs/machine_timing_architecture.md`).
Summary:

- **The publisher is the point of last knowledge.** Only the code that
  completed an execution knows which documented cell describes it — a
  branch resolver knows taken/not-taken, a handler knows its shift
  count, and any memory-form handler's "success" may really be an
  Address Error entry (ADR-0011). So handlers and the two exception
  primitives publish; a static per-row number (the obvious alternative)
  would be silently wrong for every trapped execution and cannot
  represent dynamic forms at all.
- **Freshness is structural.** Each dispatch row carries a one-byte
  gate; the dispatcher writes `UNAVAILABLE` after any successful
  execution of an ungated row. `kind` therefore always describes the
  execution that just happened — a not-yet-attached form reports a
  disclosed absence, never a stale or wrong number.
- **Data mirrors the source's own shape** — cells as named constants,
  MOVE as matrices, "+" families as base plus the one Table 8-1 EA
  table, formulas as formulas — so every constant traces to one F-10
  cell (Sec 7.2, Sec 6.4), and the acceptance tests carry an
  independent transcription of the same cells as a second net.
- **Actual counts are validation, not state.** The documented-vs-actual
  cross-check the Gate 2 record asked for runs in a link-level
  instrumented test binary (word-equivalent counting at the
  `am_memory_*` boundary, `read32` = 2), touching no machine source —
  Manifest Sec 15.7 honoured literally. The machine-side actual count
  arrives with the bus path (ADR-0013 obligation C(g) → ADR-0015).

---

# 3. Engineering Goal

Implement `specs/instruction_timing_semantics.md` exactly: the new
types and field, the publish helper, the central publications in the
two exception primitives, the row gate across all 1,165 rows, the
dispatcher backstop, and real data for the proof set — proven by two
new host suites (exposure semantics; instrumented actual-count
cross-check) with the full frozen regression passing unmodified.

---

# 4. Scope

### Included

- `include/aminds/am_cpu.h`: `am_cpu_timing_kind_t`,
  `am_cpu_instruction_timing_t` (four `uint16_t`, no padding),
  `last_instruction_timing` field on `am_cpu_t`, doc comments carrying
  the field contract
- `src/machine/am_cpu.c`: `timing_publish` helper; vector→Table 8-14
  mapping in `am_cpu_raise_exception` (instruction-originated vectors
  only); 50(4/7) publication in `am_cpu_raise_address_error` (H-8);
  `publishes_timing` member on `am_cpu_opcode_entry_t` with explicit
  initializers on all 1,165 rows; dispatcher backstop in
  `am_cpu_execute_instruction`; `am_cpu_reset` clears the field to
  `NONE`; proof-set publications (NOP; MOVE.L Dn,(An); MOVE.W (An),Dn;
  the Bcc family via `resolve_conditional_branch`, plus BRA iff it
  shares the resolver; LSL.W #q,Dn; DIVU Dn-form; STOP; TRAP)
- Proof-set timing constants, each citing its F-10 cell
- The per-form exception list entries X-C1, X-C2/H-8, X-P1…X-P6
  (specification Sec 8), including STOP resolved as CONVENTION 8(2/0)
- `tests/machine/test_cpu_timing_exposure.c` (new);
  `tests/machine/test_cpu_timing_access_count.c` (new, linked with
  `--wrap` interposition on the six `am_memory_*` symbols)
- `CMakeLists.txt`: the two new executables and their `verify` wiring
- **ADR-0014** (Proposed → Accepted on Gate 2 approval), with its
  numbering note; the recommendation that the timed-bus-path ADR is
  henceforth cited as ADR-0015

### Excluded (each a named owner)

- Any wiring, charging, or clock interaction (bus-wiring Release /
  ADR-0015); any change to `am_machine_step`'s behavior
- Interrupt-entry cost, vectors 24–31 (H-6; bus-wiring Release);
  `am_cpu_request_autovector_interrupt` zero-diff
- Reset-sequence cost (ADR-0013 obligation C(i); ADR-0015)
- Timing data for every form outside the proof set (the batched
  campaign, Sec 15) — until then those forms publish `UNAVAILABLE`
- The four transcription-flagged cells (spec Sec 8.3, including the
  RTR 20(2/0) impossibility found at this Gate 0) — quarantined until
  page-image re-check or a batch-registered convention
- Trace (vector 9), A-line/F-line (no Table 8-14 row exists)
- MULS/MULU exact-formula decision (their batch's, recorded there)
- Any Memory/Chipset/Timing/Machine/HAL change; any Raspberry Pi 4 work

---

# 5. Dependencies

Frozen R0325 (the milestone's vocabulary: CCK, ADR-0013) and the frozen
CPU Architecture milestone (R0324 and before: the 1,165-row dispatch
table, ADR-0011's wrappers, ADR-0012's interrupt primitive). Source
data: R0325's Research record F-10 (all Section 8 tables) — consumed,
not re-derived. No dependency on any unfrozen artifact.

---

# 6. Inputs

- M68000 User's Manual Section 8 as transcribed in F-10 (every timing
  figure in this Release traces to those tables); Section 6 processing-
  state facts and Table 8-14 premises already quoted there
- ADR-0013 (Decisions 1, 3(a), 3(c); Alternatives C obligations (g),
  (i); Future Implications' R0326 entry); ADR-0011 (wrapper layer, the
  trapped-`AM_OK` contract); ADR-0012 (the untouched interrupt
  primitive); ADR-0006/0007 (isolation posture; dispatch-table rules)
- The three R0325 Gate 2 reviews (pass A W8; independent review F-01,
  F-04; their requirement of the actual-vs-documented cross-check and
  the per-form exception list)
- Manifest Sec 5.1, 5.5, 6.4, 6.5, 7.2, 7.3, 7.5, 10.1/10.2, 11.2,
  15.5–15.7, 17.6, 20.3, 30.2–30.10
- `MACHINE_TIMING_MILESTONE_STATE.md` (Next Atomic Action; hypotheses
  register; open transcription checks)
- Codebase facts verified at Gate 0: 1,165 rows; handler suffixes map
  to Table 8-1 modes; `am_cpu_init` memsets; success-path full-struct
  test compares all assert inequality; failure-path compares are
  protected by the unchanged no-write-on-failure rule;
  `-Wall -Wextra -Werror` enforces explicit row initializers

---

# 7. Outputs

- A CPU that states the documented cost of its last execution, with a
  guaranteed-fresh classification, for the proof-set forms — and a
  disclosed `UNAVAILABLE` for all others
- ADR-0014 (the publication contract every batch and ADR-0015 build on)
- The normative per-form exception list with its first eight entries
  (X-C1, X-C2, X-P1…X-P6), STOP's defect resolved per ADR-0013 3(c)
- Hypothesis H-8 registered; the RTR transcription impossibility
  recorded for the state file's open-checks list
- Two new host suites; the frozen regression untouched and passing

---

# 8. Deliverables

```
docs/adr/
    0014-cpu-instruction-timing-exposure.md   (NEW ADR; Proposed)

include/aminds/
    am_cpu.h        (new types + field + contract doc comments)

src/machine/
    am_cpu.c        (publish helper; two primitive publications; row
                     gate on all 1,165 rows; dispatcher backstop; reset
                     clear; proof-set publications and constants)

tests/machine/
    test_cpu_timing_exposure.c        (NEW FILE)
    test_cpu_timing_access_count.c    (NEW FILE; --wrap instrumented)

CMakeLists.txt      (two new test executables + verify wiring; the
                     access-count target's link options carry the six
                     --wrap flags with a comment citing the spec Sec 7)

releases/R0326_CPU_Instruction_Timing_Exposure/   (this folder)
```

Explicitly NOT in this list (zero-diff, verified at Gate 4):
`include/aminds/am_memory.h`, `src/machine/am_memory.c`,
`include/aminds/am_chipset.h`, `src/machine/am_chipset.c`,
`include/aminds/am_timing.h`, `src/machine/am_timing.c`,
`include/aminds/am_machine.h`, `src/machine/am_machine.c`,
`include/aminds/am_status.h`, `src/hal/**`, `src/bootstrap/**`, every
one of the 88 pre-existing test files (`test_machine_skeleton.c`
included this time), and — per Gate 2's Rec5 — `tests/README.md`,
`tests/verify_repository.sh` and `tests/check_no_dynamic_allocation.sh`,
which nothing in this Release's design touches.

---

# 9. Acceptance Criteria

R0326 is complete when:

- everything builds under the R0001 warnings-as-errors configuration
  (which itself proves every row's gate initializer is explicit);
- every check in `test_cpu_timing_exposure.c` passes, covering at
  minimum everything `specs/validation_strategy.md` Sec 2 lists (init/
  reset semantics; the full proof-set matrix of forms × outcomes ×
  kinds; freshness; failure-path untouchedness; determinism; the
  no-padding guard);
- every check in `test_cpu_timing_access_count.c` passes, covering
  `specs/validation_strategy.md` Sec 3 (harness self-check with
  `read32` counted as two; actual-vs-documented equality for match
  forms; the recorded expected-actual for every X-P/X-C entry, each
  named in its message);
- all 88 pre-existing suites pass **unmodified** — no frozen test file
  edited, no check count changed;
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the Sec 8 zero-diff list is empty;
- ADR-0014's status reflects Francesco's Gate 2 decision, and the
  milestone state file records H-8, the RTR open check, and the
  ADR-0015 renumbering.

---

# 10. Observable Result

On the bench, after `am_cpu_init` + seeding memory with `MOVE.L
D1,(A0)` and executing one instruction:
`cpu.last_instruction_timing` reads `kind == AM_CPU_TIMING_KIND_EXACT`,
`n == 12`, `r == 1`, `w == 2` — the machine states, for the first time,
the documented cost of what it just executed, and counts the single
32-bit write as the two 16-bit bus cycles the real 68000 performed
(Table 8-3, row Dn, column (An): 12(1/2)). Executing any form outside
the proof set immediately afterwards reads `kind ==
AM_CPU_TIMING_KIND_UNAVAILABLE`, `n == r == w == 0` — a disclosed
absence, never a stale 12(1/2).

---

# 11. Validation

- **Host-Side Automated Validation:** the two new suites of Section 9
  plus the full frozen regression and the static allocation check. The
  actual-count suite is the required actual-vs-documented cross-check
  (Gate 2 inheritance), implemented entirely in the test binary.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md` (no HAL change; nothing under `src/hal/`
  is touched; the machine is not wired).

Full detail in `specs/validation_strategy.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Fable 5 under the design-phase model
  override; invoked as a subagent with the explicit `model: fable`
  parameter because the orchestrating session was on Opus for R0325's
  Gate 3 and rule 14 forbids pre-emptive substitution; the harness
  identifies the running model as `claude-fable-5`; effort Max per
  `~/.claude/settings.json`'s `effortLevel: max`, disclosed as
  configuration evidence since a subagent cannot introspect its own
  effort — Manifest Sec 7.2). Dependency analysis: builds only on
  frozen R0325/R0324; introduces **new CPU state**
  (`last_instruction_timing`) and a **new architectural contract** (the
  publication discipline binding all 1,165 rows and ADR-0015's
  consumer) → **singleton, escalated** (Gate Model Policy rules 3, 13),
  exactly as `MACHINE_TIMING_MILESTONE_STATE.md` pre-stated. Declared
  touched regions: `include/aminds/am_cpu.h`, `src/machine/am_cpu.c`,
  `CMakeLists.txt`, two new test files, this folder, ADR-0014. Gate 0
  further decided: R0326 **does** need its own ADR (ADR-0014; the
  reasoning and the ADR-0015 renumbering consequence are in its
  Context), registered H-8, and found one new transcription defect
  (RTR 20(2/0), semantically impossible — spec Sec 8.3).
- **Gate 1 — Specification Approval** (Fable 5, same invocation): this
  document, `specs/instruction_timing_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`,
  ADR-0014 (Proposed).
- **Gate 2 — Architecture Review:** NOT RUN. To be executed by the
  `gate-architecture-review` subagent invoked explicitly with
  `model: fable` (design-phase override; Opus only on confirmed Fable
  unavailability, recorded in the review itself per rule 14). Items
  this design phase explicitly hands to Gate 2 / Francesco: (a) the
  ADR-0014/ADR-0015 renumbering and which live documents receive the
  one-line mapping note; (b) the campaign sequencing recommendation in
  Sec 15, which shifts the bus-path Release beyond "R0327" as the
  milestone table sketched, and its reliance on the state file's
  sanction for Optimization-Protocol batching outside the CPU
  milestone; (c) STOP's X-C1 resolution (publish 8(2/0)) as the
  concrete discharge of ADR-0013 3(c)'s named defect; (d) the
  `--wrap`-based cross-check mechanism; (e) **the Gate 3 model
  decision for R0326**, made and recorded at Gate 2 per the override's
  scope boundary.
- **Gate 3 — Acceptance Tests + Implementation:** NOT STARTED; model
  decided at Gate 2 (the design-phase override deliberately does not
  cover Gate 3; ordinary rule 13 makes Opus via
  `gate-new-mechanism-implementation` the expected shape).
- **Gate 4 — Dual-Layer Validation:** NOT STARTED (Sonnet per Gate
  Model Policy; rule 13's finding-level escalation available).
  Bare-Metal Target Validation: Not applicable.
- **Gate 5 — Release Freeze:** NOT STARTED (Sonnet).

---

# 13. Freeze Conditions

As every prior Release: all acceptance criteria satisfied, validation
evidence recorded in `host/`, documentation updated (ADR-0014 to its
Gate-2-decided status; `MACHINE_TIMING_MILESTONE_STATE.md` — H-8, the
RTR open check, the renumbering, the campaign plan), all deliverables
committed, then pushed per the standing upload schedule.

---

# 14. Out of Scope

Everything in Section 4's Excluded list. Restated: no wiring, no
charging, no bus, no arbiter, no interrupt-entry cost, no reset-sequence
cost, no data beyond the proof set, no flagged-cell data, no HAL, no
Raspberry Pi 4 work, no edits to frozen tests or frozen releases.

---

# 15. Next Releases — the data rollout campaign, then the bus

**Ordering is a chosen dependency, not a forced one (Gate 2, Rec7).**
Attaching the data before wiring the bus is this Release's
recommendation, not a constraint the architecture imposes: a bus-wiring
Release *could* land first, with `kind == UNAVAILABLE` forms taking the
disclosed refuse-to-step posture the contract already defines (the two
alternatives — charging only actual bus time, or approximating — are
excluded, the first as a systematically wrong timeline presented as the
machine's, the second as fabrication under Manifest Sec 6.4). The
campaign-first order is recommended because ADR-0013 already fixed the
bus path's design under three independent reviews, so the residual risk
there is implementation-shaped, while each batch's instrumented
cross-check hardens exactly the handler access-discipline the bus path
will later time — and because a wired machine that refuses most programs
delivers no observable progress (Roadmap Sec 10) for the length of the
campaign. **Francesco may pull the bus Release forward on that
reasoning; nothing in R0326 depends on the order.**

**The campaign (proposed shape; each batch gets its own Gate 0).** The
remaining forms are attached in batches keyed by Section 8's own tables
— the data's natural seams, the same way ADR-0011 keyed the Address
Error rollout by access shape:

| Batch | Key | Content sketch |
|---|---|---|
| B1 | Tables 8-2/8-3 | MOVE/MOVEA matrices (~150 rows); carries the flagged MOVE.L cell's re-check |
| B2 | Table 8-4 | ADD/ADDA/AND/CMP/CMPA/EOR/OR/SUB/SUBA with the shared Table 8-1 EA table and the ** register/immediate long rule; largest — its Gate 0 may split arithmetic/logic |
| B3 | Table 8-5 | ADDI/ANDI/CMPI/EORI/ORI/SUBI/ADDQ/SUBQ (+ the printed ADDQ/SUBQ-to-An asymmetry, adopted as printed) |
| B4 | Table 8-6 | CLR/NBCD/NEG/NEGX/NOT/Scc/TAS/TST; each form's expected-actual traced (CLR's read-before-write question answered from the handlers, not assumed) |
| B5 | Tables 8-7/8-8 | shifts/rotates (register-count dynamic) and bit ops (starred maxima → MAXIMUM) |
| B6 | Tables 8-9/8-10 | DBcc, BSR, JMP/JSR/LEA/PEA, MOVEM (mask popcount; the two flagged MOVEM cells' re-check) |
| B7 | Tables 8-11/8-12/8-13 | multiprecision, miscellaneous (incl. RTR's re-check/convention, the MOVE-to-CCR asymmetry note), MOVEP; the DIV/CHK "+EA" completions; the MULS/MULU exact-formula decision |

Each batch: handler publications + row-gate flips + spec-section
extension (exception-list entries, expected-actuals) + its own
independent test transcription + full regression. Batches introduce no
new architecture or CPU state, so they are Sonnet-default and
batch-eligible — **noting for Francesco** that the Concurrent Release /
Optimization Protocol document scopes itself to the CPU Architecture
milestone; the milestone state file's Next Atomic Action ("the
per-family data rollout may batch under the Optimization Protocol") is
the sanction relied on, and Gate 2's approval of this plan makes it
explicit.

**Sequencing recommendation.** The bus-wiring Release (timed bus path,
ADR-0015, `am_machine_step` clauses (ii)–(iii)) follows the campaign,
not R0326 directly: its executing clause charges `n` per instruction,
which requires the data to exist — wiring first would produce a machine
that cannot step most programs. The milestone table's "R0327 = bus
path" line therefore shifts by the campaign's length (~7 releases);
identifiers stay sequential and are assigned at each batch's own
opening (Sec 10.1). ADR-0013's obligations list for the bus ADR
transfers intact under the new number.

---

# 16. Release Directory Structure

```
releases/
└── R0326_CPU_Instruction_Timing_Exposure/
    ├── R0326_CPU_Instruction_Timing_Exposure.md
    ├── specs/
    │   ├── instruction_timing_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/
    │   └── README.md
    ├── host/
    │   └── validation_report_template.md
    ├── target/
    │   └── NOT_APPLICABLE.md
    ├── docs/
    │   └── README.md
    └── src/
        └── README.md
```
