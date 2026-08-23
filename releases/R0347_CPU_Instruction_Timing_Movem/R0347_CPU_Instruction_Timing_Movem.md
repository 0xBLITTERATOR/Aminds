# Release R0347
## CPU Instruction Timing — Data Batch B13 (Table 8-10: MOVEM)

**Release ID:** R0347
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64, including a clean out-of-tree rebuild)
**Machine Configuration Baseline (Manifest Sec 10.2):** Amiga 500, OCS,
MC68000; interim 1 KB Memory store (R0003); PAL video timing
(provisional). Not load-bearing for this Release.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9) — twenty-third Release
**Manifest Version:** 1.3
**Roadmap Version:** 1.3

**Model actually in force (Gate Model Policy rule 14):** **Opus**, set
by Francesco at the CLI — a recorded deviation from rule 11's Sonnet
default, his choice, not a self-escalation.

---

# 1. Purpose

R0347 attaches Table 8-10's remaining 28 rows — MOVEM — closing the
table R0346 opened. It is the most involved batch of the campaign so
far, for three independent reasons, and it **settles two cells R0326
quarantined**.

---

# 2. Gate 0 — The Quarantine, Settled

## 2.1 What R0326 required

R0326's frozen `specs/instruction_timing_semantics.md` Sec 8.3
quarantined two MOVEM cells and set the rule:

> "These cells may not be attached by any batch until the User's Manual
> page image confirms them, or — if the image is unobtainable — until
> the batch registers a numbered convention with the proposed value
> below."

| Cell | Printed (F-10) | R0326's proposed value |
|---|---|---|
| MOVEM.L M→R, `(An)+` | 12+8n(3+n/0) | 12+8n(**3+2n**/0) |
| MOVEM.W M→R, `(d16,PC)` | 16+4n(**4n**/0) | 16+4n(**4+n**/0) |

## 2.2 The page image was not obtained — stated, not glossed

**The orchestrating session cannot obtain the User's Manual page
image.** That is a plain limitation, recorded here rather than left
implicit: no page-image confirmation was performed by this Release, and
the check remains available to Francesco should he wish to close it
differently. Sec 8.3 explicitly provides for this case, so the
convention route was taken.

## 2.3 The conventions are corroborated by measurement, not merely adopted

Adopting R0326's proposed values was not a matter of trusting the
proposal. The instrumented harness measured what this model actually
does, and the two readings give sharply different pictures:

| Form (n = 8) | Real reads | Documented under **printed** value | Documented under **proposed** value |
|---|---|---|---|
| MOVEM.L M→R `(An)+` | 18 | 11 — **real exceeds documented by 7** | 19 — **−1**, matching every sibling |
| MOVEM.W M→R `(d16,PC)` | 11 | 32 — documented exceeds real by 21 | 12 — **−1**, matching every sibling |

Every one of the other fourteen memory-to-register forms shows exactly
**one** documented read more than the model performs (Section 4). The
proposed values put these two forms on that same uniform footing. The
printed values would make them the only cells in the entire campaign
where the relationship is different *in kind* — and for `(An)+`, would
have the model performing **more** bus cycles than the documented
figure, a direction no prefetch simplification can produce: prefetch
makes the documented count higher than the real one, never lower.

At n = 1 both readings coincide for `(d16,PC)` (printed `4n` = 4,
proposed `4+n` = 5 against 4 real), which is precisely why testing at a
single register count would have hidden the question. Each form is
asserted at n = 1, 8 and 16.

## 2.4 Registration

- **X-C3** — MOVEM.L M→R, `(An)+` = `12+8n(3+2n/0)`
- **X-C4** — MOVEM.W M→R, `(d16,PC)` = `16+4n(4+n/0)`

Both publish `kind == CONVENTION`, not `EXACT`, so a consumer can tell
a project convention from a transcription without reading prose.
Numbered in sequence after X-C1 (STOP) and X-C2 (Address Error).

---

# 3. Gate 0 — A Formula Whose `n`, `r` and `w` All Scale

R0343's shifts computed `n` while `r`/`w` stayed fixed at `(1/0)`.
MOVEM's read and write counts scale with the register count too:

```
MOVEM.W M→R (An):   12+4n  (3+n / 0)
MOVEM.L M→R (An):   12+8n  (3+2n / 0)
MOVEM.W R→M (An):    8+4n  (2 / n)
MOVEM.L R→M (An):    8+8n  (2 / 2n)
```

No `am_cpu_timing_cell_t` can hold that. This Release adds one
file-local struct, `am_cpu_movem_timing_t`, carrying six coefficients
(`n_base`/`n_per`, `r_base`/`r_per`, `w_base`/`w_per`), plus a
popcount helper and a publish helper. ADR-0014 Decision 4 provides for
the shape in as many words — *"count- and mask-dependent forms use the
documented formulas (`6+2n`, **`12+4n`** … with `n` supplied by the
handler, which alone knows it)"* — naming MOVEM's own formula. No new
type in the header, no new CPU state, no ADR, no Gate 2.

`movem_register_count` counts the mask word bit by bit, the same way
the transfer helpers iterate it, so the published figure and the real
transfer cannot disagree about how many registers moved.

## 3.1 The direction axis, verified against the dispatch surface

| Direction | Legal modes | Rows |
|---|---|---|
| M→R (`_er_`) | `ai`, `pi`, `di`, `ix`, `aw`, `al`, `pcdi`, `pcix` — **no `−(An)`** | 8 × 2 sizes = 16 |
| R→M (`_re_`) | `ai`, `pd`, `di`, `ix`, `aw`, `al` — **no `(An)+`, no PC-relative** | 6 × 2 sizes = 12 |

This matches Table 8-10's own "—" pattern exactly. PC-relative is legal
only for the direction that reads memory, which is the same reason BTST
alone carries PC-relative modes in Table 8-8.

---

# 4. Gate 0 — S-3 and X-P12: an Extra Read That Is Not S-1

All four transfer helpers (`movem_{w,l}_{er,re}_transfer`, plus the two
predecrement variants) were read: each performs **exactly one access
per set bit** and nothing else. So:

- **Register-to-memory forms match their documented `r`/`w` exactly**,
  at every mode, size and count.
- **Every memory-to-register form is one read short.** The MC68000's
  MOVEM M→R reads one word *beyond* the last register transferred; this
  model does not.

That extra read is a **hardware behaviour of the transfer loop, not
instruction prefetch**. Reusing the existing
`expect_recorded_difference` helper would have printed "the fetch-ahead
S-1 does not model" and misattributed the cause — exactly the trap
R0340 avoided for TAS's bus lock. This Release therefore registers:

- **S-3** (disclosed simplification): the MC68000's MOVEM
  memory-to-register extra-word read is not modelled.
- **X-P12** (exception-list entry): all 16 M→R forms, uniform −1 read,
  writes identical — with its own assertion helper,
  `expect_movem_extra_read_difference`, whose message names the real
  cause.

---

# 5. Scope

### Included

- 1 file-local struct `am_cpu_movem_timing_t`; 2 static helpers
  (`movem_register_count`, `timing_publish_movem`)
- 28 formula constants — **26 published `EXACT`, 2 published
  `CONVENTION`** (X-C3, X-C4)
- 28 publish calls, each after the handler's single `cpu->pc +=`, which
  is the success path (trapped transfers return earlier)
- 28 row-gate flips
- New suite `tests/machine/test_cpu_timing_movem.c` — 28 forms × 3
  register counts (n = 1, 8, 16), 168 checks
- `test_cpu_timing_access_count.c` extended with `test_match_rows_b13`
  (12 R→M forms × 2 counts) and
  `test_movem_extra_read_exception_list` (16 M→R forms × 2 counts) plus
  the new `expect_movem_extra_read_difference` helper — 80 checks
- Registration of S-3, X-P12, X-C3, X-C4

### Excluded

- Any change to `am_cpu.h`, the publication mechanism, or any ADR
- Any change to `am_memory.*`, `am_timing.*`, `am_machine.*`,
  `am_chipset.*`, `am_status.h`, `src/hal/**`
- Any wiring into `am_machine_step`
- **No placeholder swap** — `CMPM.W (An)+,(An)+` (Table 8-11) untouched
- Tables 8-11 onward — future batches
- Raspberry Pi 4 / bare-metal target work

---

# 6. Dependencies

ADR-0014 (Accepted, R0326) — Decision 1, Decision 4's `12+4n`,
Decision 5's Class P, and **Sec 8.3's quarantine**, which this Release
discharges. R0325's Research record, finding F-10 (Table 8-10) and its
own † / ‡ footnotes. R0343's computed-`n` precedent. R0340's precedent
for a dedicated helper when the cause is not S-1.

---

# 7. Outputs

- 28 dispatch rows publishing real timing data — **Table 8-10 closed**.
- Two quarantined cells settled as numbered conventions, with
  measured corroboration.
- S-3 and X-P12 registered.
- 248 new checks (168 exposure + 80 cross-check), all first-run clean.
- Zero regressions; `include/aminds/am_cpu.h` untouched;
  `test_cpu_timing_exposure.c` untouched.

---

# 8. Deliverables

```
tests/machine/
    test_cpu_timing_movem.c            (NEW — 168 checks)
    test_cpu_timing_access_count.c     (extended — test_match_rows_b13,
                                         test_movem_extra_read_exception_list,
                                         expect_movem_extra_read_difference)

src/machine/
    am_cpu.c    (1 struct, 2 helpers, 28 formula constants,
                 28 publish calls, 28 row-gate flips)

CMakeLists.txt   (new test_cpu_timing_movem executable + verify wiring)

releases/R0347_CPU_Instruction_Timing_Movem/   (this folder)
```

`include/aminds/am_cpu.h` is NOT in this list.

---

# 9. Acceptance Criteria

R0347 is complete when:

- the quarantine is discharged by the route Sec 8.3 permits, with the
  page-image limitation stated plainly rather than glossed;
- the two conventions are corroborated by measurement, not adopted on
  trust, and publish `CONVENTION` rather than `EXACT`;
- every form is asserted at more than one register count, so a wrong
  coefficient cannot hide;
- the M→R divergence is attributed to its real cause with its own
  helper, not folded into S-1;
- 22,857 checks before this Release; 23,105 after — exactly 248 new;
- `check_no_dynamic_allocation.sh` passes;
- the Section 8 zero-diff list is empty.

---

# 10. Observable Result

`MOVEM.L (A0)+,D0-D7` (n = 8) publishes `{ CONVENTION, 76, 19, 0 }`
while really performing `(18/0)` — the difference recorded as X-P12,
the value itself as X-C3. `MOVEM.L D0-D7,−(A0)` publishes
`{ EXACT, 72, 2, 16 }` and really performs `(2/16)` exactly. Before
this Release all 28 read `{ UNAVAILABLE, 0, 0, 0 }`.

---

# 11. Validation

- **Host-Side Automated Validation:** see
  `host/validation_report_template.md`.
- **Bare-Metal Target Validation:** Not applicable — see
  `target/NOT_APPLICABLE.md`.

---

# 12. Gate Evaluation

- **Gate 0 — Release Planning** (Opus). Discharged R0326's quarantine
  by the permitted route, with measured corroboration for both
  proposed values; verified the mask count and the direction axis
  against the real handlers; read all four transfer helpers and found
  the M→R extra-read divergence, correctly attributing it to hardware
  rather than S-1. Not escalated — ADR-0014 Decision 4 names `12+4n`.
- **Gate 1 — Specification Approval** (Opus): this document plus the
  three `specs/` files.
- **Gate 2 — Architecture Review**: not run. Section 3 records why.
- **Gate 3 — Implementation Readiness** (Opus, main session).
- **Gate 4 — Dual-Layer Validation** (Opus; Host-Side; Target N/A):
  clean out-of-tree build; both suites first-run clean.
- **Gate 5 — Release Freeze** (Opus).

---

# 13. Out of Scope

Everything in Section 5's Excluded list.

---

# 14. Next Release

**Table 8-11 (Multiprecision)** — ADDX, SUBX, CMPM, ABCD, SBCD, 19
rows. It **inherits the placeholder-swap obligation**: `CMPM.W
(An)+,(An)+` is the current "still un-attached form" placeholder in
four call sites, and attaching Table 8-11 breaks all of them. That
Release must reserve a fresh successor *in advance* — the discipline
R0341 established and R0343 repeated — and confirm the swap by an
actual Gate 4 failure before applying it.

After that: Table 8-12 (65 rows, and it carries R0326 Sec 8.3's
**third** quarantined cell — RTR, printed 20(2/0), judged semantically
impossible, proposed 20(5/0), which will be X-C5), Table 8-13 (MOVEP,
4 rows), Table 8-4's starred residue (MULU/MULS/DIVU/DIVS, 43 rows,
Class M) and ILLEGAL.

---

# 15. Release Directory Structure

```
releases/
└── R0347_CPU_Instruction_Timing_Movem/
    ├── R0347_CPU_Instruction_Timing_Movem.md
    ├── specs/
    │   ├── instruction_timing_movem_semantics.md
    │   ├── accuracy_classification.md
    │   └── validation_strategy.md
    ├── tests/README.md
    ├── host/validation_report_template.md
    ├── target/NOT_APPLICABLE.md
    ├── docs/README.md
    └── src/README.md
```
