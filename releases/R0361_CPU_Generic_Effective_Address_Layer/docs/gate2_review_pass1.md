# Gate 2 — Architecture Review: ADR-0017, The Generic Effective-Address Layer

**Release:** R0361_CPU_Generic_Effective_Address_Layer
**Document under review:** `docs/adr/0017-generic-effective-address-layer.md` (Status: Proposed)
**Review date:** 2026-08-24
**Reviewer:** `gate-architecture-review` subagent — PASS 1 of 2

*Archived verbatim. This is the first of two independent reviews; the
second was run blind (launched in parallel, unable to see this one).*

---

## VERDICT: PASS WITH CONDITIONS (12 conditions, 7 recommendations)

The architectural decision itself — Option B, a generic effective-address layer expressing the 68000's own orthogonal operand definition once — is **sound, correctly motivated, and correctly ranked against Manifest §7.3**. I verified its two most load-bearing empirical claims independently and both are *exactly* true (Decision 3's alignment-uniformity measurement; the extension-word/pc accounting).

However, the ADR's **justification for accepting the systemic-defect risk rests on three claims that are demonstrably false against the code and the standing ADRs**, and one form inside MOVE's own matrix is under an explicit data prohibition from an Accepted ADR that ADR-0017 never mentions. These are amendable in text plus Gate 1 specification; they do not overturn the decision. Conditions C1 and C2 send the release backward before Gate 3 can open.

This verdict is a **recommendation for Francesco's approval**, not a completed gate-pass. Final authority rests with him (Manifest, *Human and AI Collaboration*; Roadmap §3).

---

## 0. Model and provenance statement (Gate Model Policy rule 14)

Per `CLAUDE.md`, the Machine Timing design-phase model override is **CLOSED (2026-08-24)** and the Memory System milestone state file records "**No milestone-specific pin exists unless Francesco sets one.**" This invocation therefore runs at this subagent's ordinary frontmatter default. **Configured model: Opus (running as Opus 5), effort Max.** No fallback was observed in this session.

## 0.1 What I read, and what I could not

Read in full: the ADR; Manifest v1.3 §4.1, 4.6, 6.3, 6.5, 7.2, 7.3, 7.5, 11.2, 14.2–14.4, 15.6, 15.7, 16.2, 16.3, 24.2, 24.3; Roadmap v1.3 scope; ADR-0007, ADR-0010, ADR-0011, ADR-0014; `MEMORY_SYSTEM_MILESTONE_STATE.md`; `src/machine/am_cpu.c` (all 62 MOVE handlers, the shared helpers, `am_cpu_raise_address_error`, `am_cpu_execute_instruction`, the ADDX/SUBX/ABCD/SBCD/CMPM multi-operand handlers, the dispatch table); `include/aminds/am_cpu.h` opcode-constant and timing contract; `tests/machine/test_cpu_move.c`, `test_cpu_timing_access_count.c`; `releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md` (finding F-10, Tables 8-1/8-2/8-3).

**Could not read — because they do not exist:** the release folder contains six empty directories and nothing else. There is **no Release Document (Gate 0) and no Technical Specification (Gate 1)**. This is Condition C1.

---

## 1. What is genuinely new

1. **A second decode authority inside the CPU.** Since ADR-0007, `k_opcode_table` has been the *sole* decoder: a row identifies a form and its handler embodies that one form. ADR-0017 introduces a handler that **re-derives** mode/register/size from the opcode word itself, with the 280 rows demoted to a pure legality gate that passes no information to the handler.
2. **A shared, cross-form mutation path.** `ea_read`/`ea_write` become the first code in `am_cpu.c` that mutates `An` on behalf of *many* dispatch rows.
3. **A deferred, out-of-band side effect.** Nothing in the codebase today defers a register side effect across a function boundary; the 62 handlers all commit inline.
4. **Timing data promoted from 62 named scalars to two 2-D arrays** indexed by an internal canonical EA index — the first indexed timing lookup in a project whose 1,176 rows have until now each named their own cell.

The escalation was correct.

---

## 2. Evidence-backed answers

### Q1. Is Decision 4's side-effect rule actually equivalent to what all 62 handlers do?

**For the 62 MOVE handlers: yes. As a statement about the codebase: no — and the ADR states it as the latter.**

Verified equivalent for MOVE across postincrement source and destination, predecrement source and destination, the A7 byte exception in both roles, the trapped path (a trap is not a success), the two-side-effect case (`handle_move_l_pi_pi`), and the value-before-decrement ordering of `handle_move_l_an_pd`. **I found no MOVE handler whose behaviour Decision 4 would change.**

But Decision 4 says it "replaces **every** per-form ordering convention". Inside the same file, `handle_addx_l_pd`, `handle_subx_l_pd`, `handle_abcd_pd` and `handle_sbcd_pd` implement the **opposite** convention — all-or-nothing commit: both register updates happen only at the end, so (a) a failing destination read rolls the source predecrement back, and (b) for `ABCD -(A0),-(A0)` **both** operands are read from `A0-1` and A0 nets `-1`, where Decision 4's sequential rule gives src at `A0-1`, dst at `A0-2`, A0 netting `-2`. `handle_cmpm_l` uses per-operand commit and *does* agree with Decision 4.

The codebase holds **two contradictory in-force conventions**, MOVE follows one, and the ADR asserts uniformity that does not exist.

**Decision 4 also silently defines new behaviour** for combinations no handler and no test covers: predecrement source with a memory destination, `(An)+` source with `-(An)` destination, and same-register byte-size cross-combinations. **H-EA1 is therefore wrong as written.**

**One further consequence the ADR does not name.** `am_cpu_raise_address_error` pushes the frame at `cpu->ssp - 14`. Under Decision 4, `MOVE.L (A7)+,(A1)` that traps on its destination write has *already* committed `A7 += 4`; in supervisor mode A7 *is* `ssp`, so the committed side effect relocates the exception frame.

### Q2. Does Decision 3's alignment claim hold?

**Verified TRUE. This is the ADR's strongest claim and the measurement is exact.**

- **38** handlers perform a word/long data access at a computed address; **all 38** route it through the ADR-0011 wrappers. Zero exceptions.
- **17** handlers perform a byte data access at a computed address; **all 17** call `am_memory_read8`/`write8` directly.
- **7** handlers touch no computed address at all.

38 + 17 + 7 = 62. **No form newly raises or newly suppresses an Address Error.**

Two specification gaps inside an otherwise-correct decision: `(xxx).W` addresses are **sign-extended**, and a **byte-sized immediate occupies a full extension word**. Neither rule is stated in the ADR.

### Q3. Transcription risk in Decision 7 — is the proposed cross-check sufficient?

**NOT sufficient. It is structurally blind to the one field most at risk, and it conflicts with ADR-0014 Decision 4.**

**(a) The `--wrap` instrument cannot check `n` at all.** It validates `r` and `w` only. A mistyped `n` is invisible to it — and `n` is the quantity ADR-0015's charging engine consumes.

**(b) 218 of the 280 cells have no test at all today.**

**(c) ADR-0014 Decision 4 already mandates a stronger check:** *"The acceptance tests carry an independent per-form transcription of the same cells, so a transcription error must be made twice, identically, in two differently-shaped records to survive."* Decision 7 proposes one transcription plus two checks that cannot see `n`. That is a regression against a standing Accepted ADR.

**A much stronger cross-check exists.** Both tables are exactly decomposable into per-source and per-destination costs. Across all 216 cells: **zero `n` violations, and exactly one `r` violation** — `(d16,PC) → (xxx).L` at Long, printed `32(5/2)` where the structure gives `32(6/2)`. That is precisely the cell R0325's F-10 flagged as transcription-suspect.

**Note the asymmetry the decomposition exposes:** the destination `-(An)` cost differs from the source `-(An)` cost (4 vs 6 at byte/word; 8 vs 10 at long). A destination predecrement is charged as if it were `(An)`. An implementer who "simplifies" the 2-D table into one shared EA-cost vector gets **24 cells wrong by 2 clocks each**.

**And the flagged cell is a live blocker.** `MOVE.L (d16,PC),(xxx).L` is one of the 280 cells R0361 implements. ADR-0014 Decision 5 states that cells flagged transcription-suspect *"may not carry data until their batch either verifies the page image or registers a numbered convention."* ADR-0017 is silent on it while Decision 6 requires all 280 rows to publish.

### Q4. Is Decision 6 consistent with ADR-0007, and does the all-attached invariant survive?

**Consistent; the invariant survives *if* the handler's early-return discipline is specified.**

- **The invariant is currently 100%:** 1,176 rows, zero with `publishes_timing == 0`.
- **Decision 6's "if and only if" holds.** Rows are mutually exclusive, cannot shadow MOVEA, cannot shadow another family.
- **ADR-0007's own revisit trigger is engaged and unaddressed.** ADR-0007 pre-registers revisiting "*if/when the table's size or decode-dimension count (e.g. a matched top-level opcode needing its own addressing-mode sub-decode) makes linear scan or a flat table a genuine constraint*." R0361 does **both**: 1,176 → **1,394 rows** (+18.5%) *and* the addressing-mode sub-decode. No Magic (§7.2) requires the answer be stated.
- **The all-attached invariant depends on an unstated discipline:** every wrapped handler returns `AM_OK` on `trapped` **before** `timing_publish_cell`. The generic handler must reproduce this exactly. ADR-0017 never says so.

### Q5. Decision 5 retires 62 handlers — what is lost, and is the mitigation enforceable?

**Real loss; the mitigation as written is a vague promise, and the sentence that makes the retirement safe is false.**

~700 lines of doc comment record *derivations*: R0031's A7 byte exception and R0035's deliberate refusal to reuse `postincrement_byte_amount` from a predecrement site; R0053's `pc + 2` PC-relative base with its Musashi cross-check; R0009's widen-for-flags-only idiom with the explicit warning that the *stored* value is never sign-extended; R0041's brief-extension-word layout; cross-references to ~30 frozen `specs/*.md`.

"Must be preserved verbatim" is **not enforceable at Gate 3**: it names no source list, no destination, and no check.

**More seriously, the mitigation that justifies the retirement is false.** Decision 5 says the tests *"run unchanged."* They will not. `test_cpu_move.c` contains 17 assertions of `AM_ERROR_OPCODE_NOT_IMPLEMENTED`; **exactly six become false**:

| Test | Encoding | Form |
|---|---|---|
| `test_move_w_ai_dn_does_not_misdecode_an_direct_source_shape` | `0x3008` | `MOVE.W An,Dn` |
| `test_move_w_pi_dn_does_not_misdecode_an_direct_source_shape` | `0x3008` | `MOVE.W An,Dn` |
| `test_move_w_pd_dn_does_not_misdecode_an_direct_source_shape` | `0x3008` | `MOVE.W An,Dn` |
| `test_move_l_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode` | `0x2090` | `MOVE.L (An),(An)` |
| `test_move_w_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode` | `0x3090` | `MOVE.W (An),(An)` |
| `test_move_b_dn_ai_does_not_misdecode_memory_to_memory_shaped_opcode` | `0x1090` | `MOVE.B (An),(An)` |

The remaining eleven use byte-size An encodings, which stay genuinely illegal.

### Q6. Extension-word ordering and pc advancement

```
pc += 2 + ext_bytes(src) + ext_bytes(dst)
  Dn An (An) (An)+ -(An) ............................. 0
  (d16,An) (d8,An,Xn) (xxx).W (d16,PC) (d8,PC,Xn) .... 2
  (xxx).L ........................................... 4
  #<data> .................................. 2 for B/W, 4 for L
```

Applied mechanically to all 62 handlers: **62 checked, zero mismatches.** Minimum 2, maximum 10.

Source-before-destination ordering is confirmed by only **two** existing handlers, both from R0360, both with an immediate source. The rule is correct but the ADR should state that its in-repository evidence is two handlers.

**The PC-relative base rule must be written down.** The correct formulation is **`base = ext_pc`**, not `cpu->pc + 2`. For MOVE the two always coincide; they stop coinciding the moment the layer is reused by a family where the `<ea>` is not the first operand. **This is the single most likely latent systemic defect in the whole design.**

### Q7. Under-specified points

1. PC-relative base: `ext_pc` vs `cpu->pc + 2`.
2. Byte-sized immediate extension width (2, not 1).
3. `(xxx).W` sign-extension — never stated.
4. **Destination field bit order.** The source is `mode:reg` (bits 5-3, 2-0) but the destination is **`reg:mode`** (bits 11-9, 8-6). This reversal is the classic MOVE implementation bug and the ADR never mentions it.
5. Trapped-path publication.
6. Whether the handler trusts the table's legality gate.
7. Where the 280 rows are inserted, and whether ordering is normative.
8. What "generated data" means — by what, when, checked in or built?
9. The canonical EA index is in fact *identical* to the 68000's own mode/register encoding order, which is also Table 8-2/8-3's row order.

### Q8. Is "MOVE alone" the right scope?

**Yes — and it is the strongest scope decision in the ADR.** MOVE is where the gap is; it has no read-modify-write complication; it has the deepest frozen assertion corpus. Not touching MOVEA is exactly §6.5. **Scope: approved as drawn.**

---

## 3. Priority Order (§7.3)

1. **Historical Fidelity — improved**, with the flagged cell unresolved (C4).
2. **Architectural Correctness — net positive**; the second decode authority must be documented, not eliminated.
3. **Maintainability — decisively positive.** This is the argument that carries the release.
4. **Reproducibility — currently the weakest axis, and fixable.**
5. **Performance — degraded, unquantified, unmentioned.** §7.3 permits accepting this; §7.2 does not permit leaving it unsaid.
6. **Development Convenience — correctly not the deciding factor.**

**The decision is correctly ranked.**

---

## 4. Boundaries

§14.2, §14.3, §16.2 — no violation. §14.4 not engaged. §15.6 — no violation, but the deferred side effect deserves an explicit ownership sentence. §15.7 — compliant as designed. **§16.3 — the one genuine concern:** three new implicit couplings (rows vs decoder on legality; timing index vs mode decode; the `out`-carried side effect vs commit ordering). **§24.2 — the release's central obligation:** six frozen negative assertions are explicitly redefined; §24.2 permits this but "explicitly" is the operative word. **§11.2** — the ~30 frozen specs are never edited; the layer must carry forward references.

---

## 5. Does this require a new ADR? (§7.5)

**Yes, unambiguously — and ADR-0017 is the right instrument.** It introduces a mechanism whose contract outlives its release, modifies core architecture in §6.3's sense, and introduces conventions §7.2 forbids leaving implicit. No second ADR is needed.

---

## 6. Factual errors and material omissions

| # | Finding |
|---|---|
| F1 | **"12 sources × 9 destinations = 280" is arithmetically impossible** (3 × 12 × 9 = 324). MOVE has **8** destinations; 3 × 12 × 8 = 288, minus the 8 illegal byte-size An-source cells = 280. The 9th column is An, i.e. MOVEA. |
| F2 | "replaces **every** per-form ordering convention" — contradicted by ADDX/SUBX/ABCD/SBCD. True for MOVE only. |
| F3 | H-EA1's "restatement, not a new claim" is false for every two-side-effect combination other than postincrement/postincrement. |
| F4 | "their tests run unchanged" — six frozen assertions become false. |
| F5 | The `--wrap` instrument validates `r` and `w` only; it cannot see `n`. |
| F6 | Silent on the table growing 1,176 → 1,394, and on ADR-0007's revisit trigger. |
| F7 | Silent on the quarantined Table 8-3 cell inside MOVE's own 280. |
| F8 | The dispatch-table comment still reads "one thousand one hundred and sixty-five entries" (stale since R0360). |
| F9 | H-EA2 understates what is available: the natural index *is* the encoding order. |
| F10 | "Foreclosed: Nothing" — not quite; the six redefined assertions and the all-or-nothing convention are foreclosed. |

**Claims checked and found accurate:** the 62-handler count; the 38/17/7 split; 62/280 = 22%; MOVEA 24/24; the R0360 and R0034 assertions; the "1,176 rows, every row exact" property; the structural diagnosis of the gap.

---

## 7. Required Conditions

**C1.** Produce the Gate 0 Release Document and Gate 1 Technical Specification before Gate 3 opens. Record the release's milestone position and the standing instruction it proceeds under. *Sends the release backward to Gate 0/Gate 1.*

**C2.** Correct Decision 5's mitigation claim and enumerate the six redefined assertions; rewrite them in place, positively, following the R0261 / R0345 / R0360 precedent — never delete. Gate 4 must confirm no seventh exists.

**C3.** Make the documentation-preservation obligation enumerable: a **named inventory** mapping each retired handler's finding(s) and cited frozen spec path. Must include at minimum the A7 ±2 exception and R0035's two-helper reasoning, the PC-relative base with its Musashi cross-check, the widen-for-flags-only idiom, the brief-extension-word layout, `(xxx).W` sign-extension, source-before-destination ordering, and value-before-decrement.

**C4.** Resolve the Table 8-3 `(d16,PC) → (xxx).L` cell before it can carry data: either verify the page image, or register a numbered convention. The `--wrap` instrument *will* flag this cell, so leaving it unresolved guarantees a Gate 4 failure.

**C5.** Restore ADR-0014 Decision 4's two-independent-records rule, and adopt the structural invariant as the second record, with an explicit exception list (currently one entry).

**C6.** State plainly what the `--wrap` instrument can and cannot check, and close the `n` gap. Extend the access-count suite with a MOVE batch reaching every source mode, every destination mode, both memory-to-memory extremes, and the C4 cell.

**C7.** Write down the operand rules normatively: the destination field is `reg:mode` while the source is `mode:reg`; `ext_bytes` per mode and size with `#<data>` at byte size consuming 2; the verified pc formula; **PC-relative base = `ext_pc`**; `(xxx).W` sign-extended; brief-format layout; the alignment routing rule; and the trapped-path rule (return `AM_OK` without publishing and without committing).

**C8.** Document the three new implicit couplings (§16.3): whether the handler trusts the table, how the 280 rows are produced, and the ownership/lifetime of the `out`-carried side effect.

**C9.** Correct Decision 4's scope and H-EA1's status. Record the ADDX/SUBX/ABCD/SBCD opposite convention as architectural debt under §24.3 with a resolution path, and state that R0361 deliberately does not touch it.

**C10.** Address ADR-0007's pre-registered revisit trigger explicitly, including the table growth and where the rows are inserted.

**C11.** Fix the Context table's arithmetic and show the derivation of the ADD/SUB/AND/OR/CMP figure.

**C12.** Decide and record whether R0361's own Gate 3 needs escalation. **Recommendation: escalate to `gate-new-mechanism-implementation` (Opus), per Gate Model Policy rule 13.**

---

## 8. Recommendations

**R1.** Define the canonical EA index *as* the 68000 mode/register encoding order — retires H-EA2 as a hypothesis.
**R2.** Call out the destination-`-(An)` timing asymmetry explicitly; it silently affects 24 cells and the symmetric framing invites the error.
**R3.** Add a table-integrity self-check: rows pairwise non-overlapping, union exactly the legal set, none overlapping MOVEA, all publishing.
**R4.** Exercise the layer with R0359's compiled binaries and re-run the static decode audit at Gate 4.
**R5.** Prove the `MOVE.L (xxx).L,(xxx).L` Address-Error negative-remainder case ADR-0014 named as latent — R0361 is the first release in which that form exists.
**R6.** Fix the stale dispatch-table comment in the same edit that grows the table.
**R7.** Add one sentence of state-ownership language for the deferred side effect (§15.6).

---

## 9. What this review does *not* find

Decision 3 is right (38/17/7, zero exceptions). The pc/extension-word accounting is right (62/62). Decision 8's scope is right. Decision 6's exactness survives. Decision 4 is right *for MOVE* — the problem is the universality claim wrapped around it. Option C was correctly rejected. The alternatives are genuine.

---

## Verdict, restated

**PASS WITH CONDITIONS.** Twelve conditions, seven recommendations. The generic effective-address layer is the right architecture and is correctly ranked; the ADR's *justifications* need correction on four points of fact, and the release cannot proceed to Gate 3 until C1 and C4 are discharged.

Submitted to Francesco as a recommendation. Approval authority for this gate is his alone. No repository file was modified by this review.
