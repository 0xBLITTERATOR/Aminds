# ADR-0014: CPU Instruction Timing Exposure — Where the Documented `n(r/w)` Lives and Who Publishes It

**Status:** Accepted (Gate 2 PASS WITH CONDITIONS, 2026-08-23 — review by
`gate-architecture-review` on Fable 5, recorded verbatim in
`releases/R0326_CPU_Instruction_Timing_Exposure/docs/gate2_architecture_review.md`;
recorded as approved under Francesco's standing autonomy grant of
2026-08-23, by which he instructed the session to proceed automatically;
the review's required textual amendments R1–R4 are applied in this text
and in the Release's Gate 1 artifacts)
**Release:** R0326_CPU_Instruction_Timing_Exposure
**Date:** 2026-08-23

> **Numbering note (read first).** ADR-0013 (Accepted 2026-08-22) uses the
> name "ADR-0014" as a *forward reservation* for the timed-bus-path ADR it
> schedules for the bus-wiring Release. ADR-0013 also assigns to R0326's
> Gate 0 the decision whether CPU timing exposure needs an ADR of its own.
> That Gate 0 decided it does (see Context), and ADR numbers are assigned
> in creation order, so this record takes ADR-0014 and **the timed-bus-path
> ADR becomes ADR-0015**. Every mention of "ADR-0014" in documents written
> before this date — ADR-0013 itself, `MACHINE_TIMING_MILESTONE_STATE.md`,
> and R0325's frozen documents and verbatim Gate 2 reviews — means the
> timed-bus-path ADR, i.e. ADR-0015. The frozen and verbatim records are
> not edited (Manifest Sec 11.2 *[R0455, 2026-09-11: the frozen-artifact rule is Manifest §36.2; §11.2 is the authority order after a freeze]*); ADR-0013 and the milestone state file
> receive a one-line editorial note; this paragraph is the authoritative
> mapping.

## Context

Manifest Sec 20.3 requires the CPU subsystem to expose the timing
information that bus arbitration, DMA scheduling and interrupt handling
will consume. ADR-0013 (Decision 3, Future Implications) fixed the
principles R0326 inherits: the timed unit is the 16-bit bus cycle — a
32-bit Memory access is two bus cycles, so **R0326 counts bus cycles,
never accessor calls** (3(a)); the total machine time charged for an
instruction is exactly its documented `n` from the M68000 User's Manual
Section 8, with a negative remainder (STOP, printed 4(0/0), two reads
performed) a per-form data defect for R0326 to resolve and disclose,
never silently clamp, and tabulated maxima (DIVS 158, DIVU 140) charged
as a recorded convention with a disclosed per-form exception list (3(c)).
The source data is the complete Section 8 transcription in R0325's
Research record, finding F-10
(`releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md`).

What ADR-0013 did *not* decide — and what is genuinely architectural,
because it binds a campaign across all 1,165 opcode-table rows and fixes
the contract the bus-wiring Release (ADR-0015) will consume — is:

- **where** the timing data lives (dispatch table, parallel table,
  handler code, or a computed decomposition);
- **who writes** the new CPU execution state, and when, given that the
  codebase's frozen failure contract ("cpu untouched on failure") and
  its frozen determinism tests must survive byte-for-byte;
- **how** an execution whose successful outcome is an exception entry
  (Address Error via ADR-0011's wrappers, Privilege Violation, TRAP,
  divide by zero) is represented, since a per-form static number cannot
  describe an outcome only the handler knows;
- **how** disclosed per-form deviations (Decision 3(c)'s exception list)
  are made machine-readable rather than prose-only.

An ADR is required by the project's own precedent and rules: ADR-0007
records the dispatch-table shape, ADR-0011 records a wrapper mechanism
plus its rollout campaign — both the same shape as this decision — and
Manifest Sec 7.5 requires significant architectural decisions to be
recorded. "No new ADR" was considered and rejected: the publication
contract outlives R0326 (every later handler edit, the bus-path charging
engine, and the eventual bus-cycle trace all build on it), which is
exactly what a Release Document alone does not carry forward.

Constraints: Manifest Sec 15.6 (CPU owns execution state — one owner),
15.7 (observation must not modify execution), 6.4 (no fabricated
knowledge — every figure traces to an F-10 cell or is a numbered
convention), 6.5 (smallest correct change — the 1,273 direct
`am_memory_*` call sites are not touched), 7.2 (No Magic — no
unexplained constants), 7.3 (priority order), 17.6 (accuracy
classification), 11.2 (frozen tests pass unmodified).

## Alternatives Considered

- **A. A static `{n, r, w}` field on `am_cpu_opcode_entry_t`, published
  by the dispatcher after a successful handler return.** Rejected on
  correctness, not cost: a row's static triple cannot describe dynamic
  outcomes — a branch taken vs not taken (Table 8-9 gives different
  cells), a shift's `6+2n` count, MOVEM's register count, Scc's
  condition result — and, decisively, *any* memory-form instruction's
  successful execution may actually be an Address Error entry (ADR-0011:
  the wrapper traps and the handler returns `AM_OK`), whose documented
  cost is Table 8-14's 50(4/7), not the instruction's cell. The
  dispatcher cannot distinguish these outcomes; the handler can. A
  static row field would be silently wrong for every trapped execution —
  the one failure mode Decision 3(c) exists to prevent.
- **B. A parallel lookup table keyed by handler (or by row index).**
  Rejected: all of A's correctness failures, plus a positional-alignment
  fragility between two 1,165-entry structures that no compiler check
  fully covers.
- **C. A pure computed function `f(opcode) → n(r/w)`.** Rejected: the
  opcode word does not encode the outcome (taken/not-taken, trapped,
  condition true/false), so no pure opcode lookup can describe *the
  execution that just happened*.
- **D. The handler (or the shared primitive that completes the
  execution) publishes, at the point of last knowledge; the dispatch row
  carries a one-byte gate; the dispatcher writes a fresh "no data"
  marker for ungated rows.** Chosen — see Decision. The only component
  that knows which documented cell an execution corresponds to is the
  code that completed it: the handler for normal completions, the
  exception-entry primitives for entries. Publication there is exact for
  every outcome, needs no new lookup machinery, and the rollout campaign
  is the same proven shape as ADR-0011's.
- **E. Publish the handler's *actual* access counts as CPU state,
  instead of or alongside the documented values.** Rejected: the CPU has
  no way to count its own accesses without either editing ~1,273 call
  sites (rejected by ADR-0013 Alternatives C1) or instrumenting Memory
  (which pre-empts ADR-0013's obligation C(g) — the owner of the
  per-instruction bus-cycle count is ADR-0015's decision). Actual counts
  are measured by the *validation harness* at R0326 (link-level, outside
  the machine model, Manifest Sec 15.7) and by the bus path from
  ADR-0015 on. Duplicating them in CPU state would create two owners for
  one quantity (Sec 15.6).

For the data's *representation*, a full per-form decomposition
(base + effective-address cost) was evaluated against verbatim storage:
the decision below adopts **the source's own shape** — decomposition
exactly where Section 8 documents a decomposition ("+ add effective
address calculation time", Table 8-1), verbatim matrices where it
documents matrices (Tables 8-2/8-3), formulas where it documents
formulas (8-7, 8-10) — so that every stored constant is one documented
cell, never a derived one (Sec 6.4, 7.2).

## Decision

1. **New CPU execution state.** `am_cpu_t` gains one field,
   `last_instruction_timing`, of a new public type
   `am_cpu_instruction_timing_t` — four `uint16_t` fields `kind`, `n`,
   `r`, `w` (no padding, preserving byte-wise determinism comparisons).
   It describes the most recent *successful* (`AM_OK`) execution
   completed through `am_cpu_execute_instruction`: `n` is the documented
   total 68000 clock periods (`n/2` CCK), `r`/`w` the documented word
   bus-cycle counts (a 32-bit access is two — ADR-0013 3(a)). `kind`
   takes one of five values: `NONE` (no successful execution since
   init/reset), `UNAVAILABLE` (executed, but the form's data is not yet
   attached — the rollout state), `EXACT` (values are the documented
   cell or formula), `MAXIMUM` (a tabulated maximum, charged by
   ADR-0013 3(c)'s recorded convention), `CONVENTION` (values fixed by a
   numbered, disclosed per-form convention). The CPU owns this state
   (Sec 15.6, "execution state"); values are documented figures only,
   never measured ones (Alternative E).
2. **Publication at the point of last knowledge, on success paths
   only.** A rolled-out handler publishes on its normal completion path,
   after its last fallible operation — the same commit-only-on-success
   discipline as every register write. `am_cpu_raise_exception`
   publishes centrally for the instruction-originated vectors Table 8-14
   documents (4 Illegal 34(4/3); 5 Zero Divide 38(4/3), base, the
   form's own "+" EA time added by its handler; 6 CHK 40(4/3), base,
   same rule; 7 TRAPV 34(5/3); 8 Privilege Violation 34(4/3); 32–47
   TRAP 34(4/3)) and touches nothing for any other vector — in
   particular 24–31 (interrupt entry is excluded until H-6 is resolved
   at the bus-wiring Release) and 10/11 (Table 8-14 has no A-line/F-line
   row; no fabrication). `am_cpu_raise_address_error` publishes
   50(4/7) with kind `CONVENTION` under hypothesis H-8 (the aborted
   instruction's pre-fault time is undocumented; the entry cost alone is
   published). No failure path (`status != AM_OK`) ever writes the
   > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** H-6 is resolved (the
   > entry performs the E-synchronized acknowledge), but **the mapping is
   > not extended**: `am_cpu_raise_exception` still publishes nothing for
   > vectors 24–31, because the entry path publishes the Interrupt cell
   > itself, as it has since R0353. It now publishes it as **EXACT**
   > (A1.2.3; X-C7 discharged).

   *[R0565, ADR-0087, RATIFIED 2026-11-22: the mapping gains vector 9, Trace 34(4/3), kind EXACT.]*

   field: the frozen "cpu untouched on failure" contract extends to it
   verbatim.
3. **Freshness is structural, never inferred.** `am_cpu_opcode_entry_t`
   gains a fourth member, `uint8_t publishes_timing`. After a successful
   handler return, `am_cpu_execute_instruction` writes
   `{UNAVAILABLE, 0, 0, 0}` when the row's gate is 0 and writes nothing
   when it is 1. Consequence: `kind` always describes *this* execution —
   a stale value can never masquerade as fresh data, which is the
   property the bus-path charging engine (ADR-0015) will rely on. The
   gate is flipped to 1 in the same change that makes the row's handler
   publish; the build's `-Wextra -Werror` (missing-field-initializers)
   forces every row's value to be explicit, so completeness is
   compiler-enforced, and a wrong gate in either direction is caught by
   that form's own acceptance test (gate 0 with a publishing handler →
   the test sees `UNAVAILABLE` where it asserted `EXACT`; gate 1 without
   one → it sees the previous instruction's values or `UNAVAILABLE`
   where it asserted the form's cell). The obvious "simplification" —
   the dispatcher pre-writing `UNAVAILABLE` before dispatch, with no
   gate at all — is rejected permanently: that write would precede a
   possibly-failing handler and so would mutate the CPU on failure
   paths, breaking the untouched-on-failure contract; the gate exists
   precisely because the backstop must sit *behind* `status == AM_OK`
   (Gate 2 finding (f)).
4. **Data representation mirrors the source's own shape.** Fixed cells
   are named constants citing table and row; MOVE uses the Table 8-2 /
   8-3 matrices as transcribed; "+"-notation families use their base
   cell plus the single Table 8-1 effective-address table; count- and
   mask-dependent forms use the documented formulas (`6+2n`, `12+4n`
   with `n` supplied by the handler, which alone knows it). Every
   constant traces to one F-10 cell (Sec 7.2); anything the tables do
   not settle is a numbered convention, never a silent value. The
   acceptance tests carry an *independent* per-form transcription of the
   same cells, so a transcription error must be made twice, identically,
   in two differently-shaped records to survive — and the per-form
   exception list (Decision 5) is asserted by tests, not only prose.
5. **The per-form exception list is part of the specification and of
   the data.** Three disclosed classes (full definitions in
   `specs/instruction_timing_semantics.md`): **M** — tabulated maxima
   published as `MAXIMUM` (DIVS/DIVU; the starred Table 8-8 long forms;
   MULS/MULU unless their batch adopts the documented exact formula);
   **P** — forms whose documented `r`/`w` include a fetch the
   no-prefetch model does not perform (S-1): published values stay the
   documented cell (`EXACT`, totals unaffected), and the
   actual-vs-documented cross-check asserts the recorded expected-actual
   instead of equality; **C** — numbered per-form conventions published
   as `CONVENTION`: STOP resolved as 8(2/0) (the printed 4(0/0) counts
   fetches hardware's prefetch charged to earlier instructions; the
   model's two real fetches are 8 clocks of bus time, zero idle — the
   negative remainder ADR-0013 3(c) names, resolved, not clamped), and
   Address-Error-consumed executions per H-8. Cells flagged as
   transcription-suspect (F-10's two MOVEM cells and one MOVE.L cell,
   plus RTR 20(2/0), found semantically impossible at this Gate 0 —
   RTR must read at least four words) may not carry data until their
   batch either verifies the page image or registers a numbered
   convention.
6. **Rollout.** R0326 is the mechanism singleton: it implements
   Decisions 1–3 completely, Decision 4's constants for a proof set
   spanning every structural class (fixed cell, matrix cell, 32-bit
   split, EA composition — a base cell plus the shared Table 8-1
   effective-address table, the "+" family batches B2–B4 hang on —
   dynamic branch, formula, maximum, the STOP and Address Error
   conventions, exception entries), and the row gates for exactly those
   forms (22 rows). The remaining ~1,140 forms follow in per-table batches
   (campaign plan in the Release Document, Sec 15), each batch flipping
   its rows' gates, publishing from its own table's cells, extending the
   exception list, and carrying its own independent test transcription —
   the ADR-0011 campaign shape. Until a form's batch lands, executing it
   yields `UNAVAILABLE` — a disclosed absence, never a wrong number.

## Consequences

- `am_cpu_t` grows by 8 bytes of plain-integer state; zero behavioral
  change to any instruction's architectural effect; the machine's
  observable execution timeline is untouched (nothing is charged —
  wiring is ADR-0015's).
- The frozen test corpus survives unmodified, verified against the
  actual patterns in `tests/machine/` at Gate 0: failure-path
  full-struct compares hold because failure paths never write;
  success-path full-struct compares in the corpus all assert *in*equality
  (every successful execution advances `pc`); determinism pairs hold
  because publication is a pure function of the same inputs; the
  struct's 4×`uint16_t` layout adds no padding for `memcmp` to trip on;
  `am_cpu_init`'s `memset` zero-fills the field (`NONE`), and
  `am_cpu_reset` clears it to `NONE` (the reset sequence's own cost,
  Table 8-14 RESET 40(6/0), is deliberately not published — its timing
  is ADR-0013 obligation C(i), owned by ADR-0015).
- The one-time `, 0u`/`, 1u` append across the 1,165 dispatch rows is a
  large but purely mechanical diff, compiler-enforced complete, made
  once by R0326 and never repeated (batches only flip existing values).
- What this makes easier: ADR-0015's charging engine reads one field
  with a guaranteed-fresh `kind`; the Visual68000-style trace track gets
  documented-vs-actual comparisons for free from the same exception
  list; every future handler edit inherits one publication rule.
- What this forecloses: nothing architectural. A prefetch queue, if
  bus-trace evidence ever demands it (ADR-0013 Decision 5's reopen
  condition), changes *actual* access streams and shrinks class P — the
  published documented values and this ADR's contract are unchanged.
- The actual-access cross-check lives in the test harness (GNU linker
  `--wrap` interposition on the six `am_memory_*` symbols, host-side
  only, counting word-equivalents: `read32`/`write32` as two), touching
  no machine source — Manifest Sec 15.7's "validation mechanisms must
  not become part of the machine model" honoured literally.

## Future Implications

- **ADR-0015 (timed bus path)** consumes `last_instruction_timing` for
  Decision 3(c)'s charging rule (bus cycles when they occur, remainder
  at instruction end, total exactly `n`), must define the wired
  machine's behavior on `kind == UNAVAILABLE` (expected: the data
  rollout completes before wiring — see the Release Document's
  sequencing recommendation), and owns the runtime actual-cycle count
  (ADR-0013 C(g)) that replaces the harness-side count. **A further
  named obligation, disclosed at R0326's Gate 2 (review finding (h),
  condition R3):** for trapped executions with deep effective
  addresses, the pre-fault bus cycles the model performs plus the
  entry's own cycles can exceed the published 50 clocks (e.g.,
  `MOVE.L (xxx).L,(xxx).L` trapped on its destination write: 7
  pre-fault + 9 entry word cycles = 64 clocks of bus time against a
  published `n` of 50). This is a second instance of the
  negative-remainder class ADR-0013 3(c) named for STOP, latent while
  nothing is charged; defining the charging of such executions —
  without silent clamping, and **not** by making the published value
  depend on pre-fault actuals (which would breach "documented values
  only") — belongs to ADR-0015, and the per-form expected-actuals
  recorded by each batch bound it exactly.
- **Interrupt entry (vectors 24–31)** publishes nothing until H-6
  (autovector IACK duration, E-clock phase) is resolved at the
  bus-wiring Release; the mapping in Decision 2 is extended there, not
  here.
  > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** H-6 resolves in R0451,
  > and the mapping in Decision 2 is **not** extended there either: the
  > entry path has published the Interrupt cell itself since R0353
  > (convention X-C7, kind CONVENTION), and publishes the same cell
  > 44(5/3) as EXACT from R0451 (X-C7 discharged).
- **Trace (vector 9)** and any A-line/F-line decode acquire mapping
  entries only when a Release generates them, with Table 8-14 rows or
  registered conventions of their own.
- **H-8** (pre-fault time of a Group 0-aborted execution) is verified
  or replaced when bus-trace evidence exists; its convention lives in
  the exception list, class C.
- **The flagged cells** (MOVE.L (d16,PC)→(xxx).L; MOVEM's two; RTR)
  are settled by the batches that carry them — page image first,
  numbered convention only if the image is unobtainable.
- If machine profiles or a second CPU model ever vary instruction
  timing, the data tables move behind the same publication contract;
  the contract itself is profile-independent.
