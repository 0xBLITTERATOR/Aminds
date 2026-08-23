# Release R0343
## CPU Instruction Timing — Data Batch B9 (Table 8-7, Shift/Rotate)

**Release ID:** R0343
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — nineteenth Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14, no silent
escalation):** Francesco set this session to **Opus** at the CLI
(`/model opus`) before this Release opened. The Gate Model Policy's
default for an ordinary data batch is Sonnet (rule 11); CLI selection
is Francesco's own channel and takes precedence over the project
default, so this is a **recorded deviation chosen by Francesco**, not a
self-escalation by the session. No subagent was invoked; every Gate ran
in the main session.

---

# 1. Purpose

R0343 opens batch B9, attaching Table 8-7 (Shift/Rotate) to the 103
remaining shift/rotate dispatch rows. It is the campaign's **first
batch whose published `n` is computed from runtime CPU state** rather
than selected from fixed constants — the count-dependent formulas
`6+2n` (Byte, Word) and `8+2n` (Long).

---

# 2. Gate 0 — Is a Computed `n` New Architecture?

## 2.1 What Table 8-7 documents

| Instruction | Size | Register | Memory |
|---|---|---|---|
| ASR, ASL / LSR, LSL / ROR, ROL / ROXR, ROXL | Byte, Word | 6+2n(1/0) | 8(1/1)+ |
| | Long | 8+2n(1/0) | — |

`n` = the shift count. **One printed row covers all eight mnemonics**,
and the Memory column exists only for word operands (Long prints "—").

## 2.2 The architectural question, answered from ADR-0014 itself

Every prior batch published either a fixed constant or a selection
among a small fixed set (Bcc/STOP/DIVU/Scc). A formula is different in
kind, so Gate 0 asked whether it needs new architecture. It does not —
ADR-0014 names this exact case in advance:

- **Decision 1** defines `EXACT` as "values are the documented cell
  **or formula**."
- **Decision 4** states: "count- and mask-dependent forms use the
  documented formulas (**`6+2n`**, `12+4n` with `n` supplied by the
  handler, **which alone knows it**)."

ADR-0014 was Accepted at R0326 with Table 8-7's formula written into
its own text. R0343 is therefore the first Release to **exercise** an
already-approved provision, not one that introduces it. Confirmed
further: R0326 already attached one proof-set form of exactly this
shape — `LSL.W #n,Dn` (`handle_lsl_w_dn`, the only shift row already
gated `1u`), publishing `6+2n` inline through the existing
`timing_publish` helper and the macros
`AM_CPU_TIMING_SHIFT_REGISTER_BASE_BYTE_WORD` /
`AM_CPU_TIMING_SHIFT_REGISTER_PER_COUNT`.

**Verdict: no new mechanism, no new Class, no new CPU state, no ADR, no
Gate 2 escalation.** This Release reuses R0326's own constants and
extends them by exactly one (`..._BASE_LONG 8u`).

## 2.3 What the code shows — all 104 handlers checked, not sampled

104 handlers exist: 8 mnemonics × (6 register forms + 7 word-only
memory forms). Verified programmatically across every one:

| Property | Result |
|---|---|
| Quick-immediate count formula `(((opcode>>9)-1)&7)+1` | all 24, no deviation |
| Register count masked `& 0x3F` (0–63) | all 24, no deviation |
| Register forms issue **zero** `am_memory_*` calls | all 48, no deviation |
| Register-count forms have a zero-effect early return | all 24 |
| Memory forms shift by exactly one bit, word only | all 56 |

The handler naming confirms the table: there is **no byte or long
memory-shift handler at all**, matching Table 8-7's own "—" for the
Long memory form. Memory shifts on the MC68000 are always exactly one
bit, on a word.

## 2.4 The finding that mattered: `n` is the RAW count, never the effective one

Every register-count handler has **two** `cpu->pc +=` paths — a first
for this campaign. The early-return path is *not* uniformly a
"zero-count" path:

- ASL/ASR/LSL/LSR guard on `count == 0` — genuinely zero, cost `base`.
- ROL/ROR guard on `orig_shift == 0` — likewise.
- **ROXL/ROXR guard on `shift == 0`, where `shift = orig_shift % 9`
  (Byte), `% 17` (Word), `% 33` (Long).**

So `ROXL.B D1,D0` with `D1 = 9` has **no net rotate effect** and takes
the early-return path — yet costs `6 + 2·9 = 24` clocks, because the
hardware really performs nine rotate steps. Publishing the base there
would have been badly wrong. The implementation therefore passes the
**raw `& 0x3F` count** (`count` / `orig_shift`) on both paths, never
the reduced `shift`. These exact cases are asserted per size for both
ROXL and ROXR (Section 11).

## 2.5 Double-entry verification of the Memory cells

Computed two independent ways before implementation:

1. Hand-typed Table 8-1 word column composed with Table 8-7's `8(1/1)`
   base.
2. Regex-parsed from R0338's own already-Gate-4-verified
   `k_timing_clr_w_*` constants, which share the identical `8(1/1)`
   base.

Both matched byte-for-byte — Table 8-7's Memory row is numerically
identical to Table 8-6's CLR/NEG/NEGX/NOT Byte/Word row.

---

# 3. Scope

### Included

- 1 new macro, extending R0326's own family:
  `AM_CPU_TIMING_SHIFT_REGISTER_BASE_LONG 8u`
- 7 shared `k_timing_shift_mem_*` cells (one printed row → one set of
  constants, ADR-0014 Decision 4's "source's own shape")
- 1 new file-local static helper, `timing_publish_shift_register`,
  beside the existing `timing_publish_cell` — 71 register call sites
  would otherwise each carry a copy of the same multi-line expression
- 127 publish call sites across 103 handlers (24 register-count
  handlers take two each, one per `cpu->pc +=` path)
- 103 row-gate flips
- New suite `tests/machine/test_cpu_timing_shift_rotate.c` (364 checks)
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b9`
  (268 checks)
- The disclosed placeholder-swap correction (Section 4)

### Excluded

- **`handle_lsl_w_dn`** — R0326's own proof-set form, already gated
  `1u` and already publishing correctly. Deliberately **not**
  refactored through the new helper (Manifest Sec 6.5, Smallest Correct
  Change); it keeps R0326's original inline publication.
- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- Table 8-8 onward — future batches
- Raspberry Pi 4 / bare-metal target work

---

# 4. The Disclosed Placeholder-Swap Correction

R0342 left `ASL.W (An)` as the placeholder "still un-attached form" in
four call sites. This Release attaches Table 8-7's memory rows, so per
the same "fail first" discipline the rows were implemented and Gate 4
run **before** swapping:

- `test_an_unattached_form_reports_unavailable` — **FAILED**
- `test_an_unattached_trapped_form_reports_unavailable` — **FAILED**
- `test_an_unattached_form_is_measured_and_recorded` — **FAILED**
- `test_publication_is_deterministic` — did not fail (its assertion
  compares two CPUs to each other, not to a `kind`); comment and
  opcode corrected for accuracy

Successor: **`CMPM.W (An)+,(An)+`** (`handle_cmpm_w`,
`AM_CPU_OPCODE_CMPM_W_MATCH = 0xB148`, Table 8-11, confirmed gated
`0`). A **word** memory read was required — the trapped-form test needs
an operand access that really faults at an odd address, which a byte
form never does. All four sites swapped; Gate 4 re-run clean.

---

# 5. Dependencies

ADR-0014 (Accepted, R0326) — Decisions 1 and 4 in particular. R0325's
Research record, finding F-10 (Tables 8-1 and 8-7). R0326's own
`AM_CPU_TIMING_SHIFT_REGISTER_*` macros and proof-set form. R0338's
verified CLR constants (double-entry leg 2).

---

# 6. Outputs

- 103 dispatch rows publishing real `EXACT` timing data; with R0326's
  own proof-set row, **Table 8-7 is closed** — all 104 forms attached.
- 632 new checks (364 exposure + 268 cross-check).
- Zero regressions; `include/aminds/am_cpu.h` untouched.

---

# 7. Deliverables

```
tests/machine/
    test_cpu_timing_shift_rotate.c     (NEW — 364 checks)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b9;
                                         plus the disclosed placeholder swap)
    test_cpu_timing_exposure.c         (the disclosed placeholder swap, 3 sites)

src/machine/
    am_cpu.c    (1 macro, 7 cells, 1 static helper, 127 publish sites,
                 103 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_shift_rotate executable + verify wiring)

releases/R0343_CPU_Instruction_Timing_Shift_Rotate/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 8. Acceptance Criteria

R0343 is complete when:

- the computed-`n` question is settled from ADR-0014's own text, not
  assumed (Section 2.2);
- all 104 handlers are verified for count derivation, masking, and
  memory-access shape — programmatically, not sampled;
- the raw-count-vs-effective-count trap is proven by assertion at every
  ROXL/ROXR period (9/17/33), not merely described;
- register forms publish `r/w == (1/0)` at every tested count, verified
  against the real bus;
- the placeholder-swap correction is disclosed with actual before/after
  Gate 4 evidence;
- 21,651 checks before this Release; 22,283 after — exactly 632 new;
- `check_no_dynamic_allocation.sh` passes;
- the Section 7 zero-diff list is empty.

---

# 9. Observable Result

`ASL.L D1,D0` with `D1 = 63` now publishes `{ EXACT, 134, 1, 0 }`
(`8 + 2·63`); with `D1 = 0`, `{ EXACT, 8, 1, 0 }`. `ROXL.B D1,D0` with
`D1 = 9` publishes `{ EXACT, 24, 1, 0 }` despite performing no net
rotation. `ASL.W (xxx).L` publishes `{ EXACT, 20, 4, 1 }`. Before this
Release every one of these read `{ UNAVAILABLE, 0, 0, 0 }`.

---

# 10. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 11. Gate Evaluation

- **Gate 0 — Release Planning** (Opus, per the note above). Settled the
  computed-`n` architecture question against ADR-0014's own Decisions 1
  and 4; verified all 104 handlers programmatically; found the
  ROXL/ROXR raw-vs-effective-count trap; double-entry verified the
  memory cells. Not escalated — the provision was already approved.
- **Gate 1 — Specification Approval** (Opus): this document plus the
  three `specs/` files.
- **Gate 2 — Architecture Review**: not run. Section 2.2 is the
  explicit record of why — ADR-0014 names `6+2n` verbatim.
- **Gate 3 — Implementation Readiness** (Opus, main session):
  implementation, then Gate 4 run before the placeholder swap to
  observe the predicted failures directly.
- **Gate 4 — Dual-Layer Validation** (Opus; Host-Side; Target N/A):
  clean out-of-tree build, before and after the swap.
- **Gate 5 — Release Freeze** (Opus).

---

# 12. Out of Scope

Everything in Section 3's Excluded list.

---

# 13. Next Release

**Table 8-8 (Bit Manipulation)** — BCHG/BCLR/BSET/BTST, dynamic and
static, register and memory. Note its own new wrinkle: the Long
register forms are **starred** (`8(1/0)*`, `10(1/0)*`, `12(2/0)*`,
`14(2/0)*`), i.e. tabulated maxima — so that batch will be the first to
publish `MAXIMUM` since R0326's DIVU, and ADR-0014's Class **M**
applies to it explicitly ("the starred Table 8-8 long forms"). The
placeholder-swap obligation now rides on `CMPM.W (An)+,(An)+`
(Table 8-11), which Table 8-8 does not touch — so no swap is due next
Release, but whichever batch attaches Table 8-11 inherits it and must
reserve a fresh successor in advance.

---

# 14. Release Directory Structure

```
releases/
└── R0343_CPU_Instruction_Timing_Shift_Rotate/
    ├── R0343_CPU_Instruction_Timing_Shift_Rotate.md
    ├── specs/
    │   ├── instruction_timing_shift_rotate_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
