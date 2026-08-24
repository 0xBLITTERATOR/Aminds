# Gate 2 — Architecture Review: ADR-0017, The Generic Effective-Address Layer

**Release:** R0361_CPU_Generic_Effective_Address_Layer
**Document under review:** `docs/adr/0017-generic-effective-address-layer.md`
**Reviewer:** Gate 2 Architecture Review subagent — PASS 2 of 2, RUN BLIND
**Date:** 2026-08-24

*Archived verbatim. This review was launched in parallel with pass 1 and
could not see it: its verdict was formed and committed independently.
This pass was additionally instructed to produce EXECUTED evidence
rather than reasoning alone.*

**Model and effort, stated rather than assumed** (rule 14; §7.2): the Machine Timing design-phase pin is closed and the repository's `.claude/settings.json` carries no `model`/`fallbackModel` keys — only a `permissions` block. The user-level settings carry `{"model": "opus", "effortLevel": "high"}`. This agent's frontmatter is `model: opus`. This review ran on **Opus, effort high**. No fallback was observed. (Observation, not a condition: `CLAUDE.md`'s retained Machine Timing section states the user-level settings "already force `effortLevel: max` globally"; the file actually reads `high`. That section governs a closed phase and does not bind R0361, but the sentence is factually stale.)

---

## VERDICT: PASS WITH CONDITIONS

The architecture is sound and correctly motivated. Option B is the right choice, it is ranked correctly against §7.3, it violates no architectural boundary in force, and it needs an ADR (§7.5) — this one, amended.

But three of the ADR's load-bearing claims did not survive execution:

- **Decision 1 and Decision 4 contradict each other** on the single most important semantic in the document, and 41 of the 42 cells that semantic governs have no test.
- **Decision 7's Gate 1 evidence already carries a known-wrong number** — the cell ADR-0014 Decision 5 placed under binding quarantine — transcribed as data, unflagged, in a table whose own internal structure refutes it.
- **The proposed cross-checks are structurally blind to 77% of the cells the release adds**, which is precisely the population that has no other defence.

None of these require abandoning the approach. All three are Gate 2 material: they must be discharged by an **amended ADR-0017 and an amended Gate 1 evidence document re-submitted to Francesco before Gate 3 opens**. Conditions 1–4 are blocking. Conditions 5–12 are bounded and verifiable at Gate 3/4.

Per the Manifest and Roadmap §3, this is a **recommendation for Francesco's approval, not a completed gate-pass**.

---

## 0. Verification posture

Every numeric claim below was produced by executing something. The repository was not modified; all work was done in `/tmp/build_review` and `/tmp/probe`.

```
cmake -S . -B /tmp/build_review -DCMAKE_BUILD_TYPE=Debug   # exit 0
cmake --build /tmp/build_review -j4                        # exit 0
ctest --output-on-failure -> 100% tests passed, 0 failed out of 118 (0.57 s)
```

Baseline: **24,096 `[PASS]` lines** across the built suite; MOVE-relevant subset **4,064**; `test_cpu_move` alone **2,293**. The ADR's "thousands of frozen assertions" is verified.

Probes: `/tmp/probe1.py` (extracts all 62 handler bodies and emits each one's ordered sequence of accesses, side effects, flag writes, pc advances and publications); `/tmp/probe/matrix.c` (links the built library, enumerates the full legal MOVE matrix, executes every cell at all 8 register combinations, reports implemented / not-implemented / partial).

---

## 1. What is genuinely new

Two file-local operations that evaluate a 68000 operand from a `(mode, reg, size)` triple. **This is the first construct in the project that decodes an addressing mode without knowing which mnemonic it serves.** `grep` finds no existing helper in `am_cpu.c` taking a mode/register pair. That inversion is the genuinely new thing.

**New CPU state: none.** All state written is existing and CPU-owned; the proposed `out` structure is caller-local.

**Not new**, and correctly not claimed as such: the alignment rule, the A7 exception, commit-on-success, the publication mechanism, the dispatch model.

---

## 2. Numbers audit

| ADR claim | Measured | Verdict |
|---|---|---|
| 62 MOVE handlers | 62 | **VERIFIED** |
| 280 legal MOVE cells | 280 | **VERIFIED** |
| 62 of 280 decoded (22%) | 62 / 280 = 22.1%, **0 partial** | **VERIFIED** |
| 38 word/long wrapped | 38 | **VERIFIED** |
| 17 byte direct | 17 | **VERIFIED** |
| 7 register-only | 7 | **VERIFIED** (caveat below) |
| 1,176 dispatch rows | 1,176 | **VERIFIED** |
| Every row publishes timing | 0 rows with `publishes_timing == 0` | **VERIFIED** |
| MOVEA 24 / 24 | 24 handlers, 24 rows | **VERIFIED** |
| "12 sources × **9 destinations**" = 280 | 12 × 9 × 3 = **324**, not 280 | **FACTUALLY WRONG** |
| ADD/SUB/AND/OR/CMP: **271** of 280 | **250** dispatch rows | **NOT REPRODUCIBLE** |
| Gate 1 evidence: "**60** constants, 0 mismatches" | **62** constants, **62** matches, 0 mismatches | **UNDERCOUNTED** |
| Gate 1 evidence: "roughly forty Releases" | **28** distinct Releases cited | loose |

**The "9 destinations" error is not cosmetic.** Decision 6 says the 280 rows are *generated*: a generator written from the ADR's stated factorisation emits **24 rows with destination mode `001`** — MOVEA's encodings. In a first-match-wins table those rows are either dead or they **shadow MOVEA entirely**, and MOVEA has different flag semantics. Nothing in the codebase would catch it: there is no disjointness assertion over `k_opcode_table`.

**Caveat on "7 register-only":** three of the seven (`move_b/w/l_imm_dn`) do read memory — their immediate. Accurate as an alignment classification, imprecise as prose.

---

## 3. Finding A — Decision 4 is equivalent for the 62, but is a *new hardware claim* for 218 cells

`/tmp/probe1.py` emitted all 62 effect sequences. Representative:

```
handle_move_l_pd_dn   data_read32 -> SIDEEFFECT -> NZ -> pc+=2 -> PUBLISH
handle_move_l_dn_pd   data_write32 -> SIDEEFFECT -> NZ -> pc+=2 -> PUBLISH
handle_move_l_pi_pi   data_read32 -> SIDEEFFECT -> data_write32 -> SIDEEFFECT -> NZ -> pc+=2 -> PUBLISH
handle_move_l_di_pd   am_memory_read16 -> data_read32 -> data_write32 -> SIDEEFFECT -> NZ -> pc+=4 -> PUBLISH
```

**No counterexample exists.** Decision 4 is a correct restatement of the 62.

**But H-EA1 is wrong.** Measured over the matrix:

```
total cells                              280
memory-destination cells                 245  implemented  28 (11%)
source has a register side effect         48  implemented   7
dest   has a register side effect         70  implemented  11
source side effect + memory destination   42  implemented   1
BOTH operands have a side effect          12  implemented   1
```

The rule's *whole content* is witnessed by exactly **one** cell out of **42**, asserted by three test functions. For the other 41 — every `-(An)` source with a memory destination, every `(An)+` source with a non-`(An)+` memory destination, 11 of the 12 dual-side-effect cells — Decision 4 **is** a claim about MC68000 hardware, made with no primary-source citation, no test, and H-EA1 explicitly disclaiming that any hardware claim is being made. That is §6.4 territory.

The rule is very probably right. It must be **stated as a hypothesis with a hardware citation and a test**, not disclaimed as a restatement.

---

## 4. Finding B — Decision 1 contradicts Decision 4

Decision 1: `out` reports "**the pending register side effect**."
Decision 4: "a mode's register side effect **commits immediately** after its own memory access succeeds."

Mutually exclusive designs producing **different observable behaviour**:

- If the layer commits, `handle_move_l_pi_pi`'s frozen semantics survive.
- If `out` returns a *pending* effect applied at the end, this breaks both `test_move_l_pi_pi_write_failure_leaves_the_source_increment_standing` **and** `test_move_l_pi_pi_same_register_nets_eight`, because the destination EA would be computed from the un-incremented A3.

Two competent implementers reading this ADR will produce two different CPUs. **This is the single most consequential ambiguity in the document.**

It is also a boundary question: under **§15.6** a caller-held record of a decision about `cpu->a[n]` is a second transient locus of authority; under **§16.3** a function named `ea_read` that mutates an address register is an undocumented side effect unless its contract names it.

Correct resolution: **the layer commits, `out` does not carry a pending effect**, and `ea_read`'s doc comment must say in its first sentence that it may modify an address register.

---

## 5. Finding C — Decision 3 changes no currently observable behaviour (verified)

```
wrapped word/long computed access: 38
byte direct computed access      : 17
both                             : 0
neither (no computed data access): 7
```

Zero handlers mix. **The ADR-0011 rollout is already complete for MOVE.** Decision 3's claim is verified.

Address Error *is* newly raised for 218 cells — but those currently return `AM_ERROR_OPCODE_NOT_IMPLEMENTED` with the CPU untouched (0 partial cells). Going from disclosed absence to correct Address Error is the release's purpose, not a §24.2 regression.

**One ordering detail Decision 3 must state.** `am_cpu_raise_address_error` pushes `cpu->pc` **as it stands at the moment of the trap**. All 62 handlers advance `pc` last. An implementer could advance `pc` after `ea_read` succeeds — it is the natural place, since the destination's extension words start there — and would then push a **different PC into the Group-0 frame** on a destination fault. Systemic, observable, and covered by no test today.

---

## 6. Finding D — Decision 7 carries a known-wrong cell, and its cross-checks cannot catch a wrong cell

### D.1 Surface
280 cells × 3 fields = **840 numbers**, replacing 62 constants (186 numbers) each cited to a table and row and each independently asserted by a test.

### D.2 What existing tests cover
- All 62 forms have an `n`/`r`/`w` assertion — **62 of 280 cells = 22.1%**.
- The `--wrap` instrument covers **17** of the 62 — **6.1%** of the matrix.
- Counting distinct *table* cells (all 18 B/W pairs verified numerically identical):

```
Table 8-2 cells pinned by frozen MOVE code: 19 of 96
Table 8-3 cells pinned by frozen MOVE code: 25 of 96
TOTAL validated: 44 of 192 (23%)   NO witness: 148 of 192 (77%)
```

### D.3 The `--wrap` instrument cannot catch an error in `n`

```c
CHECK(g_reads == cpu->last_instruction_timing.r
      && g_writes == cpu->last_instruction_timing.w, message);
```

**`r` and `w` only.** `n` — the field ADR-0015's charging engine consumes — is never measured. Against the field that matters most, this mitigation is not a mitigation.

### D.4 Decision 7 silently weakens a binding ADR-0014 rule
ADR-0014 Decision 4 requires two differently-shaped records. "Reading across a row" is not one. For the 218 new cells there would be **no second record at all**. Decision 7 repeals an in-force ADR rule without saying so.

### D.5 The quarantined cell is already in the Gate 1 evidence, unflagged

`timing_tables_evidence.md`, Table 8-3, row `(d16,PC)`, column `(xxx).L`: **32(5/2)** — the exact cell F-10 flagged, quarantined at R0326, explicitly excluded by name at R0327 ("it remains quarantined, untouched"). ADR-0014 Decision 5 is binding on it. Neither ADR-0017 nor the evidence document mentions the quarantine. Opcode `0x23FA`, currently unimplemented — squarely inside the 218 cells R0361 adds.

### D.6 The cross-check that *would* have caught it

The ADR's own proposed cross-check, run in full: **62 constants, 62 matches, 0 mismatches** — and blind to the defect, because the defective cell has no frozen constant. **For the 218 cells the release adds, it cannot catch a wrong cell, by construction.**

The additive invariant instead:

```
Table 8-2: additive model base=(4,1,0) -> 108/108 consistent, 0 anomalies
Table 8-3: additive model base=(4,1,0) -> 107/108 consistent, 1 anomaly
    src=(d16,PC) dst=(xxx).L  printed=(32,5,2)  additive-model=(32,6,2)
```

**215 of 216 consistent; the single anomaly is the quarantined cell.** The model independently confirms F-10's flag from the table's own internal structure — the same method R0326's Gate 2 used to condemn RTR 20(2/0) — and derives 32(6/2), which the access pattern also requires (fetch 1 + displacement 1 + source long 2 + destination address words 2 = 6 reads). Covers **100%** of cells, needs no second human transcription, is a dozen lines of test code.

**One further free cross-check:** MOVEA's 24 frozen constants pin the `An` column of the same tables. Measured **24/24, 0 mismatches** — raising validated coverage from 44/192 to 68/216 at zero cost.

---

## 7. Finding E — Decision 6 preserves the models, with three unrecorded consequences

**Exactness survives** (0 PARTIAL cells measured). **The all-attached invariant survives**, and the trap path is already covered because `am_cpu_raise_address_error` publishes its own cell.

**(a) Table growth unstated:** 1,176 − 62 + 280 = **1,394 rows**.

**(b) Dispatch depth for the hottest instruction triples:**
```
MOVE row indices now: min=212 max=1175 mean=358.8
after R0361 (append):  rows=1394, MOVE at 1114..1393, mean=1253.5
```
A **3.5× increase in mean scan depth** for the instruction a compiler uses constantly. §7.3 ranks Performance fifth, so this cannot fail the ADR — but §7.2 requires disclosure and §24.3 requires a resolution path.

**(c) ADR-0007's pre-registered revisit trigger has been reached and is not discharged in writing.** ADR-0007 also states the expectation that "every new instruction this project decodes is expected to add exactly one row and one static handler"; 280 rows behind one handler amends that sentence.

**(d) There is no disjointness assertion over `k_opcode_table`.** First-match-wins hides overlap silently. With 280 generated rows and the ADR's "9 destinations" arithmetic pointing at MOVEA's encodings, this is the highest-probability generator bug.

---

## 8. Finding F — what retiring 62 handlers destroys is ~6× larger than the ADR accounts for

```
62 MOVE handlers: 557 lines of doc comment, 2051 lines of body
distinct spec documents cited: 14      distinct Releases cited: 28
MOVE _MASK constants: 62   doc-comment lines attached: 3517
```

**3,517 lines** of derivation live on the 62 **public** mask/match constants — six times the volume the ADR accounts for. Decision 5 plus Decision 6 would, taken literally, retire those 62 public header symbols: an API change ADR-0017 never mentions.

It also **falsifies the ADR's own first mitigation**:

```
references to AM_CPU_OPCODE_MOVE_[BWL]_* in tests: 87 across 8 files
     64 test_cpu_move.c            8 test_cpu_timing_access_count.c
      5 test_cpu_address_error_data.c   4 test_cpu_timing_exposure.c
      3 test_cpu_address_error_move_cmpi_tst.c   1 each: add, sub, movea
```

If the constants go, those tests do not compile, let alone "run unchanged" — and that claim is the entire basis on which Decision 5 justifies replacing rather than duplicating.

**The mitigation is aspirational.** The ADR's enumeration is incomplete; at minimum two more first-order idioms appear nowhere in it:

- **The masked-preserve idiom** — *"overwrite ONLY the low byte of the destination; bits 31-8 survive untouched."* A generic `ea_write(..., size=1, ...)` into `Dn` that zero-extends would break every byte and word form.
- **The widen-for-flags-only idiom** — `set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result)`, *"NOT from the stored value, and the stored value is NOT sign-extended."* Passing the raw 32-bit register gets N and Z wrong at byte and word for every cell.

---

## 9. Finding G — the pc rule is uniform and provable, and the ADR never states it

```
pc_advance = 2 + ext(src) + ext(dst)
ext(Dn)=ext(An)=ext((An))=ext((An)+)=ext(-(An))                = 0
ext((d16,An))=ext((d8,An,Xn))=ext((xxx).W)=ext((d16,PC))=ext((d8,PC,Xn)) = 2
ext((xxx).L)                                                   = 4
ext(#imm) = 2 at byte and word, 4 at long

62 handlers checked against the model -> mismatches: 0
```

Four things a second implementer would get wrong: (1) a byte immediate consumes 2 bytes, not 1; (2) `(xxx).W` is sign-extended; (3) PC-relative base is `ext_pc`, not `cpu->pc` — correct by luck of the encoding for MOVE, worth writing down now; (4) the two EAs are evaluated sequentially with the source's side effect committed before the destination's EA is computed, which determines every same-register aliasing case (`MOVE.L -(A0),(A0)`, `MOVE.L (A0)+,-(A0)`, `MOVE.L -(A0),-(A0)` — none implemented or tested today).

---

## 10. Finding H — every point that would yield two different CPUs

| # | Under-specified point | Divergence |
|---|---|---|
| H1 | Pending vs committed side effect | Breaks R0360's atomicity and net-+8 assertions |
| H2 | Sequential EA evaluation, source committed before destination EA | Every same-register aliasing cell differs |
| H3 | Partial-width destination register write (masked-preserve) | Upper bits zeroed vs preserved |
| H4 | Width-dependent N/Z derivation | N from bit 31 instead of 7/15 |
| H5 | When flags are written relative to the destination access | Flags set vs untouched on a faulting destination |
| H6 | Byte immediate consumes a full word | pc wrong by 1 for every `#imm.B` cell |
| H7 | `(xxx).W` sign extension | Destinations above $8000 land in the wrong megabyte |
| H8 | Whether `pc` may advance between operands | Wrong PC in the Group-0 frame |
| H9 | Exactly one publication, success path only | Double publication, or publishing over a trap |
| H10 | "Generated data" — build-time or committed? | A new build dependency with no precedent |
| H11 | `[3][12][8]` vs two tables | Byte and word transcribed twice, free to diverge |
| H12 | `An` destination column present-but-unused or absent | Dead cells with no consumer |

---

## 11. Finding I — "MOVE alone" is the right *instruction* boundary; it is not the right *change* boundary

**MOVE alone is correct.** The rejection of Option C on §6.5 grounds is the right instinct correctly applied, and the Future Implications' honesty about read-modify-write is exemplary.

**But R0361 bundles three separable changes**, and one is the refactoring §6.5 warns against:
- (a) the generic layer — **required**;
- (b) retirement of the 62 handlers — **required**;
- (c) **re-transcription of Tables 8-2/8-3 from scratch, retiring 62 already-validated constants** — **not required**.

(c) takes 186 proven numbers and re-derives them. Under §7.3 the deciding consideration is Historical Fidelity (1st), not Maintainability (3rd). The fix does not require splitting the release: keep the 62 constants as the authority and make the tables' agreement with them a **compiled or asserted invariant**.

---

## 12. Priority Order (§7.3)

1. **Historical Fidelity** — advanced by 218 cells; threatened by Decision 4 as an unlabelled hardware claim and by the quarantined cell entering as data.
2. **Architectural Correctness** — advanced; blemished by the Decision 1/4 contradiction.
3. **Maintainability** — advanced for future work, reduced for present readability, under-priced 6×.
4. **Reproducibility** — *at risk*; the priority the release currently serves worst.
5. **Performance** — degraded measurably and acceptably (359 → 1,254).
6. **Development Convenience** — correctly not deciding.

**No priority inversion.** The defects are of execution and specification, not of priority.

---

## 13. Boundaries

§14.2 preserved. §14.3 untouched. §14.4 not engaged (silence is correct; recorded so it is deliberate). §15.6 preserved in substance, at risk in Decision 1's wording. §15.7 preserved if publication happens exactly once on the success path. **§16.2 weakened** — a `static` layer serving 280 cells is reachable only through MOVE, and only 62 of its entry conditions are reachable by any test. **§16.3 at risk** — closed by Condition 2. §24.2 preserved for the 62, redefined for the 218 (legitimate, if explicit). **ADR-0014 Decision 4 weakened; Decision 5 violated.**

---

## 14. Does this need an ADR? (§7.5)

**Yes**, on three independent triggers: a mechanism with no precedent; the retirement of 62 handlers, 62 public constants and 3,517 lines of recorded derivation (§11.2 makes documented intent authoritative, so it must be re-recorded before the implementation carrying it is deleted); and it answers a question ADR-0007 explicitly deferred. The document satisfies §7.5's structure well — Option C's rejection and the Future Implications are its strongest passages. **These conditions are amendments to a good ADR, not a demand for a different one.**

---

## 15. Send-back

**Gate 0 (scope): NO send-back.** "MOVE alone" is correct.
**Gate 1 (specification): YES — bounded.** The evidence document must be amended (quarantined cell flagged and withheld, 60 → 62, the additive invariant added, the MOVEA cross-check added), and the release folder currently contains **no Release Document and no `specs/`**.

---

## CONDITIONS

**1–4 blocking; must be discharged in an amended ADR-0017 and amended Gate 1 evidence, re-submitted to Francesco, before Gate 3 opens.**

1. **Quarantine the `(d16,PC)→(xxx).L` MOVE.L cell explicitly.** The compliant mechanism already exists and must be named: give that single dispatch row `publishes_timing = 0`, so the dispatcher publishes `{UNAVAILABLE,0,0,0}` for it while every other MOVE row publishes `EXACT`. The state file's open-transcription-check entry stays open, with R0361 recorded as having touched the cell without resolving it. **Do not adopt 32(6/2)** — the additive model derives it, but ADR-0014 Decision 5 requires a page-image check or a numbered convention, and this review is neither.

2. **Resolve Decision 1 against Decision 4, in Decision 4's favour, in writing.** The layer commits; `out` carries no pending effect; delete "pending" from Decision 1. Add the sequencing rule: *the source operand is fully evaluated — including its side-effect commit — before the destination's effective address is computed.* `ea_read`'s contract must say in its first sentence that it may modify an address register.

3. **Relabel H-EA1 honestly and give it a hardware citation.** Rewrite as a hypothesis about MC68000 behaviour, cite the Programmer's Reference Manual for sequential per-operand evaluation (§4.3.1), and require Gate 4 to assert at least `MOVE.L -(An),(An)`, `MOVE.L (An)+,-(An)`, `MOVE.L -(An),-(An)` (same register), and one destination-write failure with a consuming source at each of `(An)+` and `-(An)`.

4. **Replace Decision 7's cross-check with the additive structural invariant, and restore ADR-0014 Decision 4.** (a) adopt additivity as a **test-enforced** property over all cells of both tables; (b) adopt the MOVEA An-column cross-check (24/24); (c) assert the tables equal each of the **62** frozen constants; (d) state explicitly that ADR-0014 Decision 4 remains in force and how it is satisfied for the 218 new cells. "Reading across a row" must be struck.

5. **Specify H1–H12 in the release's `specs/`**, with the observable consequence of each — particularly masked-preserve, widen-for-flags-only, the byte immediate's full word, `(xxx).W` sign extension, the verified pc formula, and the normative statement that `pc` advances **only after both operands have succeeded**.

6. **Do not retire the 62 public `AM_CPU_OPCODE_MOVE_*` constants, or state and cost the retirement explicitly.** 3,517 lines of derivation, 87 references across 8 test files. Either keep them and have the generated rows use them, or amend the ADR to state the API change and withdraw "run unchanged."

7. **Correct the factual errors:** 9 → 8 destinations with the derivation `3 × 12 × 8 − 8 = 280`; "271 (97%)" → the measured **250**, or show the enumeration; evidence "60 constants" → **62**; "roughly forty Releases" → **28**.

8. **Discharge ADR-0007's revisit trigger in writing**, including the amendment to its "one row and one static handler" expectation, the table growth (1,176 → 1,394) and the measured dispatch-depth change (359 → 1,254), with §7.3's rank-5 justification.

9. **Add a dispatch-table disjointness assertion.** None exists today; first-match-wins hides overlap; 280 generated rows built from the erroneous factorisation would collide with MOVEA.

10. **Settle "generated data."** Generated once and committed, or generated at build time? If build-time, that is a new dependency with no precedent and needs justification against ADR-0001.

11. **Publish a named inventory of the reasoning being migrated** — itemised, each item mapped to where it will live and to the test that pins it. Not "must be preserved verbatim."

12. **Decide and record whether Gate 3 needs escalation.** **This review's recommendation: yes — Gate 3 on Opus at maximum available effort.** One code path serves 280 cells, of which 218 have no test, 41 of 42 side-effect-interaction cells have no witness, and 148 of 192 table cells have no frozen-code validation. That is the definition of a change where a defect is systemic rather than local.

---

## RECOMMENDATIONS

1. **Place the 280 MOVE rows at the front of `k_opcode_table`,** not appended — recovers the 3.5× dispatch-depth regression. Safe only once Condition 9's assertion exists.
2. **Index the timing tables by size *class*.** All 18 B/W constant pairs are identical (verified, 0 differing); `[3][12][8]` duplicates 96 cells and lets byte and word diverge silently.
3. **Add a 280-cell systematic sweep test** — execute every cell, assert none returns NOT_IMPLEMENTED, assert every cell publishes EXACT (except the quarantined one, UNAVAILABLE), assert the pc advance. The only proposed check whose coverage is 100%.
4. **Carry the additive invariant beyond MOVE.** It found a real defect in one line of Python and covers 216 cells; Table 8-4 and the other composed tables are candidates.
5. **Order the release's `specs/` around the layer's contract, not around MOVE** — the layer outlives MOVE's adoption of it.
6. **Distinguish "illegal on hardware" from "not yet implemented" in the dispatch model.** Pre-existing and out of scope, but R0361 makes MOVE the first family where every remaining no-row encoding is genuinely illegal. Register as a future item.
7. **Have the amended ADR carry the additivity table itself** as an appendix. It is the strongest evidence in the submission and currently exists nowhere in the release record.

---

## Reproduction

```bash
cmake -S . -B /tmp/build_review -DCMAKE_BUILD_TYPE=Debug && cmake --build /tmp/build_review -j4
cd /tmp/build_review && ctest --output-on-failure          # 118/118
gcc -Iinclude -o /tmp/probe/matrix /tmp/probe/matrix.c /tmp/build_review/libaminds_machine.a
/tmp/probe/matrix > /tmp/probe/matrix.psv                  # TOTAL=280 IMPLEMENTED=62 (22.1%)
python3 /tmp/probe1.py                                     # 62 handler effect sequences
```

---

## Verdict, restated

**PASS WITH CONDITIONS.** Twelve conditions, of which 1–4 are blocking and require an amended ADR-0017 plus an amended Gate 1 evidence document before Gate 3 opens; seven recommendations.

The approach is right. The document is not yet correct, and one of its numbers is provably wrong and already under a quarantine the project itself imposed. Fix those, and this is a good ADR for a change worth making.

Submitted to Francesco for approval. This review does not pass the release forward.
