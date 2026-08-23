# Release R0340
## CPU Instruction Timing — Data Batch B8, Third Slice (TAS)

**Release ID:** R0340
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — sixteenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

---

# 1. Purpose

R0340 is batch B8's own third slice, attaching Table 8-6's "TAS" row
to all 8 TAS dispatch rows. Unlike every prior data-attachment batch
in this campaign, this Release's own central act was not composing a
straightforward base-plus-EA formula and confirming it matches real
bus behaviour — it was discovering, confirming, and disclosing a
genuine divergence between the documented figure and this model's own
real bus behaviour, and resolving it through this milestone's own
established Class P framework (R0326, Section 8.4), registering a new
disclosed simplification (**S-2**) and a new exception-list entry
(**X-P7**). No new mechanism, no new CPU state, no ADR.

---

# 2. Architectural Rationale

TAS is Byte-only and shares R0338/R0339's own bare-register-form
handler-naming convention exactly. Its own printed row is `Register =
4(1/0)`, `Memory = 14(2/1)+` — and this Release's own Gate 0 noticed
immediately that `14(2/1)` is substantially higher than
CLR/NEG/NEGX/NOT/NBCD's own shared `8(1/1)` Memory base: **+6 clocks,
+1 read**.

Rather than assume this was simply "TAS's own documented cost, no
different in kind from every other mnemonic's own base value" and
compose it the same way, this Release's own Gate 0 read all 7 of
TAS's own memory-form handlers in full
(`handle_tas_ai`/`_pi`/`_pd`/`_di`/`_ix`/`_aw`/`_al`) and found every
one of them performs the exact same shape as CLR's own: one plain
`am_memory_read8`, one plain `am_memory_write8`, nothing more. If the
documented base composed the same way CLR's did, the composed `r`
would be **one read higher** than what these handlers actually
perform, for every single memory form, uniformly (verified: `ai`/
`pi`/`pd` real access `(2/1)` vs. composed `(3/1)`; `di`/`ix`/`aw` real
`(3/1)` vs. composed `(4/1)`; `al` real `(4/1)` vs. composed `(5/1)` —
a constant, mode-independent gap of exactly one read cycle).

This Release's own Gate 0 then checked this milestone's own Research
record (R0325, finding F-6) for corroborating primary-source evidence,
and found it already there, independently: the Amiga Hardware
Reference Manual explicitly warns, *"Avoid the TAS instruction. [...]
the indivisible read-modify-write cycle that is used only in this
instruction will not fit into a DMA memory access slot."* This
confirms, from an authoritative primary source already vetted at this
milestone's own Gate 2 (R0325), that TAS performs a genuinely
different kind of bus cycle on real MC68000 hardware — an indivisible,
locked read-modify-write that cannot be interrupted (not even by DMA)
— which this software model's own plain read-then-write handler does
not reproduce. The MC68000 User's Manual's own higher documented
figure for TAS (Table 8-6) is consistent with, though not itself
quoted as explaining, that same real hardware feature; the AHRM's own
independent remark corroborates the mechanism without this Release
needing to fabricate a rationale the primary sources do not state.

This is not a data-transcription question and not a composition-error
question — both were ruled out by the uniform, exactly-one-read gap
across every addressing mode. It is a genuine, disclosed gap between
documented historical timing and this model's own simplified bus
behaviour, structurally the same *kind* of finding R0326's own Gate 2
already anticipated and built a framework for (Class P, Section 8.4:
*"single-operand forms join only if their handler's access pattern —
e.g. CLR's read-before-write — is traced to differ"*). TAS is the
first single-operand mnemonic to actually trigger that anticipated
case.

---

# 3. Resolution: S-2 and X-P7

Following R0326's own Class P framework precisely, but distinct from
S-1 (fetch-ahead, which explains every existing Class P entry X-P1
through X-P6): this Release registers **S-2**, a new disclosed
simplification — *this model does not implement the MC68000's own
indivisible/locked bus cycle for TAS* — and **X-P7**, the new
exception-list entry covering TAS's own 7 memory forms.

**What gets published:** the documented `n(r/w)`, composed exactly the
same way every other single-operand mnemonic's own Memory column was
composed (base `14(2/1)` + Table 8-1 EA) — `kind = EXACT`, matching
Table 8-6 precisely, with no change to what any other batch would have
produced from the same formula. TAS's own historical timing data is
published faithfully, not adjusted to match this model's own
simplified bus behaviour.

**What gets tested separately:** the real bus-access shortfall (a
uniform one-read gap, every memory form, `w` always matching exactly)
is independently confirmed via a new test helper,
`expect_tas_lock_difference`, structurally identical to the existing
`expect_recorded_difference` (S-1's own mechanism) but with distinct,
accurate wording — so a future reader of a failing assertion is told
the correct cause (S-2, TAS's own lock cycle) rather than the wrong
one (S-1, fetch-ahead).

This mirrors X-C2's own precedent exactly: R0326's own frozen
`specs/instruction_timing_semantics.md` is **not edited** (Manifest
Sec 11.2 — frozen documents stay unedited); this batch's own new
finding is recorded in its own documents
(`specs/instruction_timing_tas_semantics.md`) and in the live,
continuously-updated `MACHINE_TIMING_MILESTONE_STATE.md`, cross-
referencing R0326's own Class P framework by name.

---

# 4. Engineering Goal

Attach real, doubly-verified `n(r/w)` data to all 8 TAS dispatch rows;
register the new S-2 simplification and X-P7 exception-list entry
correctly; prove the documented composition is published faithfully
while the real bus-access shortfall is independently confirmed and
disclosed, not silently absorbed into either the published value or a
misattributed existing exception category.

---

# 5. Scope

### Included

- 8 `static const am_cpu_timing_cell_t` constants: 1 standalone
  `Register` value and 7 `Table 8-6 Memory base + Table 8-1 EA`
  compositions (all published exactly as documented, `kind = EXACT`)
- 8 `timing_publish_cell(...)` calls, 8 row-gate flips
- New suite `tests/machine/test_cpu_timing_tas.c`: all 8 forms
  (16 checks), asserting the documented composed values
- `test_cpu_timing_access_count.c` extended with:
  - `test_match_rows_b8c` — TAS's own Register form (matches exactly,
    2 checks)
  - a new helper, `expect_tas_lock_difference`
  - `test_tas_indivisible_lock_exception_list` — all 7 memory forms,
    exhaustively, each asserting the real access shortfall against
    X-P7/S-2 (7 checks)

### Excluded

- Scc, TST — the remaining Table 8-6 mnemonics, later B8-family slices
  (TST still carries its own placeholder-swap obligation from R0338)
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Any change to R0326's own frozen `specs/instruction_timing_semantics.md`
  (Manifest Sec 11.2)
- Implementing an actual locked/atomic bus-cycle primitive for TAS —
  a named obligation for the future bus-wiring Release (ADR-0015),
  recorded here, not undertaken by a data-rollout batch
- Raspberry Pi 4 / bare-metal target work

---

# 6. Dependencies

ADR-0014 (Accepted, R0326). R0325's Research record, finding F-10 —
Table 8-6's TAS row and Table 8-1; finding F-6 — the AHRM's own TAS
indivisibility remark. R0326's own Class P framework
(`specs/instruction_timing_semantics.md`, Section 8.4), extended by
this Release with S-2/X-P7.

---

# 7. Inputs

- M68000 User's Manual, Table 8-6's "TAS" row and Table 8-1 in full,
  transcribed in F-10.
- Amiga Hardware Reference Manual (AHRM), node012B — TAS's own
  indivisibility and DMA-slot-fit remark, transcribed in F-6.
- `docs/adr/0014-cpu-instruction-timing-exposure.md` (Accepted).
- `releases/R0326_CPU_Instruction_Timing_Exposure/specs/instruction_timing_semantics.md`
  Section 8.4 (Class P framework) — read, cited, extended in this
  Release's own documents; not edited.
- `handle_tas`, `handle_tas_ai`, `handle_tas_pi`, `handle_tas_pd`,
  `handle_tas_di`, `handle_tas_ix`, `handle_tas_aw`, `handle_tas_al`'s
  own actual source code — the primary evidence the real-access
  shortfall was confirmed against, uniformly, for every form.

---

# 8. Outputs

- 8 forms publishing real, doubly-verified `EXACT` timing data — TAS
  reaches 100% timing-data coverage of its own existing dispatch-table
  surface, with a fully disclosed, tested divergence from this model's
  own real bus behaviour.
- A new disclosed simplification, **S-2**, and a new exception-list
  entry, **X-P7**, both registered in `MACHINE_TIMING_MILESTONE_STATE.md`
  and this Release's own specs.
- 25 new checks across the two new/extended suites (16 exposure + 9
  cross-check: 2 for the Register form's own ordinary match, 7 for the
  new X-P7 exception-list entries).
- Zero regressions; zero diff outside `am_cpu.c`, `CMakeLists.txt`,
  and the test tree.

---

# 9. Deliverables

```
tests/machine/
    test_cpu_timing_tas.c              (NEW FILE — 8-form exposure suite)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b8c,
                                         expect_tas_lock_difference,
                                         test_tas_indivisible_lock_exception_list)

src/machine/
    am_cpu.c    (8 constants, 8 publish calls, 8 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_tas executable + verify wiring)

releases/R0340_CPU_Instruction_Timing_Tas/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.
`releases/R0326_CPU_Instruction_Timing_Exposure/specs/instruction_timing_semantics.md`
is deliberately NOT in this list (frozen, Manifest Sec 11.2).

---

# 10. Acceptance Criteria

R0340 is complete when:

- all 8 forms publish `kind == EXACT` with the correct documented
  `n(r/w)`, verified: (1) two independently-implemented computation
  paths over Table 8-6's TAS row and Table 8-1, zero disagreement
  across all 8 cells; (2) direct inspection of all 7 memory-form
  handlers, confirming a uniform, mode-independent one-read shortfall
  against the naive composition;
- the S-2/X-P7 resolution is grounded in primary-source evidence
  already present in this milestone's own Gate-reviewed research
  record (F-6), not invented or assumed;
- the access-count cross-check confirms, exhaustively (all 7 memory
  forms, not sampled, given the genuine interpretive weight), that the
  real shortfall is exactly one read at every mode, writes matching
  exactly, via the new `expect_tas_lock_difference` helper — distinct
  wording from S-1's own `expect_recorded_difference`, so a future
  failure is never misattributed;
- R0326's own frozen `specs/instruction_timing_semantics.md` is
  confirmed unedited;
- all pre-existing suites pass unchanged (21,410 checks before this
  Release; 21,435 after — the difference is exactly 25 new checks: 16
  exposure + 9 cross-check);
- `check_no_dynamic_allocation.sh` passes;
- `git diff` on the zero-diff list of Section 9 is empty.

---

# 11. Observable Result

Running `cmake --build build --target verify` prints every prior
Release's checks plus this Release's own 25, all passing. Given
`TAS (A0)` executed, `cpu.last_instruction_timing` now reads
`{ EXACT, 18, 3, 1 }` — the documented, composed value — where before
this Release it read `{ UNAVAILABLE, 0, 0, 0 }`. The same execution's
own real bus access (confirmed via the `--wrap` harness) is `(2/1)`,
one read short of the published `(3/1)` — disclosed, tested, and
explained via S-2/X-P7, not silently absorbed. TAS now reaches 100%
timing-data coverage of its own existing dispatch-table surface.

---

# 12. Validation

- **Host-Side Automated Validation:** the two suites of Section 9
  (Deliverables), the full regression, and the static allocation
  check — see `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 13. Gate Evaluation

- **Gate 0 — Release Planning** (Sonnet). Surveyed TAS's own 8-handler
  shape; noticed the documented Memory base's own unusually high value
  relative to CLR/NEG/NEGX/NOT/NBCD's shared base; read all 7
  memory-form handlers directly and confirmed a uniform one-read
  shortfall against naive composition; checked this milestone's own
  already-vetted Research record and found F-6's own AHRM quote
  corroborating the real hardware mechanism (TAS's own indivisible
  bus lock); recognized this as an instance of R0326's own Class P
  framework, explicitly anticipated for single-operand mnemonics in
  that document's own Section 8.4 closing note; registered S-2/X-P7
  following the framework's own established shape (Class P: publish
  documented value, disclose and test the real shortfall separately),
  distinct from S-1. No new CPU state, no new mechanism — the
  resolution reuses an already-Gate-2-approved framework rather than
  inventing new architecture; not escalated (Gate Model Policy rule
  11 continues to apply, since no new architecture or CPU state is
  introduced — only a new *instance* of an already-approved data-
  publication pattern).
- **Gate 1 — Specification Approval** (Sonnet): this document,
  `specs/instruction_timing_tas_semantics.md`,
  `specs/accuracy_classification.md`, `specs/validation_strategy.md`.
- **Gate 2 — Architecture Review**: not separately run. This Release's
  own Gate 0 explicitly considered whether the S-2/X-P7 finding
  warranted escalation and concluded it does not: no new CPU state, no
  new type, no new mechanism — R0326's own Gate 2 already approved the
  Class P framework this Release applies to a new instance, and
  explicitly anticipated single-operand mnemonics doing exactly this.
- **Gate 3 — Implementation Readiness** (Sonnet, main session):
  acceptance tests first. Both suites passed on their first run —
  16/16 and 9/9 (2 ordinary + 7 exception-list) — confirming the S-2
  hypothesis exactly, with no correction needed to any constant.
- **Gate 4 — Dual-Layer Validation** (Sonnet; Host-Side; Target N/A):
  full regression re-run independently in a clean out-of-tree build.
- **Gate 5 — Release Freeze** (Sonnet).

---

# 14. Freeze Conditions

As every prior Release, plus explicit confirmation that R0326's own
frozen spec file was not touched (Section 10).

---

# 15. Out of Scope

Everything in Section 5's Excluded list.

---

# 16. Next Release

**Batch B8, fourth slice — Scc or TST.** TAS closes the third of Table
8-6's own eight mnemonics. Two remain in this campaign's own current
scope (ANDI/EORI/ORI-to-CCR/SR forms from Table 8-12 stay deferred):

- **Scc** varies by condition outcome, not size — its own Gate 0 must
  resolve whether `handle_s<cc>`'s own code can publish a different
  cell per outcome or needs a genuinely new mechanism (possible Gate 2
  escalation, flagged since R0338).
- **TST** carries the placeholder-swap obligation R0338's own
  disclosed correction created: three pre-existing tests currently use
  `TST.W` as their own "still un-attached form" example. Whichever
  slice attaches TST must find a new placeholder first, repeating
  R0327/R0338's own disclosure exercise a third time.

Given Scc's own possible escalation risk, TST's own placeholder
obligation, or a fresh slice choosing to open Table 8-7 (shift/rotate)
instead and defer both, B8's own next Gate 0 should decide explicitly
rather than default to alphabetical order.

---

# 17. Release Directory Structure

```
releases/
└── R0340_CPU_Instruction_Timing_Tas/
    ├── R0340_CPU_Instruction_Timing_Tas.md
    ├── specs/
    │   ├── instruction_timing_tas_semantics.md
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
