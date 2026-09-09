# Gate 2 — Architecture Review, R0445 (Denise pipeline hoists) — blind attempt 1

**Reviewer:** blind Gate 2 subagent, no part in drafting. **Model/effort:** Opus (frontmatter default at Max effort). The Machine Timing design-phase override does not apply — that phase closed 2026-08-24 and this release sits in the Custom Chipset milestone; no `model: fable` substitution was made or needed, so nothing to record under rule 14 on that axis.

**Scope of what I did beyond reading:** I re-derived D1's equivalence myself (6,893,568 states, 3-clock sequences, transcribed both the pre-change block from `main` and the branch's batched block into a standalone harness), exhaustively checked D2's `cpath` decode over all 2^16 BPLCON0, ran `tests/check_denise_structure.sh` (15/15, exit 0) and built and ran `test_denise_quiescence` on the branch (19 `denise_state_*` goldens byte-identical, ALL TESTS PASSED).

---

## 1. Verdict

**FAIL** — one BLOCKING finding (B1), a §6.4 misattributed citation, blocking by the letter of the project's own standing ruling regardless of consequence.

I want the shape of this verdict to be unambiguous, because it is easy to misread: **the engineering is sound.** I could not break D1 or D2, and I tried hard to. The FAIL is a record-integrity FAIL over one parenthetical clause, plus ten conditions that mostly harden a proof that has not been written yet. Remediation is bounded and small; a Gate 2 re-attempt should follow immediately, not after rework.

Recommendation for Francesco: fix B1 and apply C1–C10, then re-run Gate 2 blind. On the technical substance my recommendation would be PASS WITH CONDITIONS.

---

## 2. BLOCKING findings

### B1 — `docs/adr/0053-denise-pipeline-hoists.md:28-29` attributes the 1.15× criterion to a Manifest section that does not carry it, and asserts a Manifest correction that never happened (§6.4)

Text under review:

> RTF-3's operational criterion is busy + output ≥ **1.15×** (Manifest §4.5.1 as corrected 2026-09-08).

Evidence:

- `Aminds_Development_Manifest_v1.3.md:746-757` is the whole of §4.5.1. It classifies 50/60 Hz frame pacing, DMA slot timing, Copper timing and input latency as Historical Fidelity requirements. **It contains no numeric threshold at all** — `grep` for `1.15` and `1.25` across the Manifest returns nothing.
- The Manifest's last commit is `16407975`, dated **2026-08-25** (`git log -1 -- Aminds_Development_Manifest_v1.3.md`). No correction was made to it on 2026-09-08 or on any other date this milestone.
- The 1.15× is **Francesco's own decision under §4.5.1**, issued 2026-09-08, recorded in `CUSTOM_CHIPSET_MILESTONE_STATE.md` and phrased correctly by the ratified ADR-0052 at `docs/adr/0052-real-time-governor.md:31`: "`busy + output >= 1.15x` (Francesco, §4.5.1 — the 1.25× in earlier ADRs is stale)".

Both available parses of ADR-0053's parenthesis are false: either it claims §4.5.1 states 1.15× (it does not), or it claims §4.5.1 was corrected on 2026-09-08 (it was not). This is precisely "attributed to the wrong document / misattributed as saying something it does not", which Francesco ruled on 2026-09-06 at ADR-0047's ratification is **blocking wherever found, regardless of consequence, and may not be kept at condition level on precedent**. I note explicitly that the practical outcome does not change — the number 1.15× is right, and RTF-3's status is unaffected — and that this is exactly the case the ruling says must still be classified blocking.

**Remediation (one clause):** adopt ADR-0052's phrasing — "busy + output ≥ 1.15× (Francesco's §4.5.1 decision, corrected 2026-09-08; the 1.25× in earlier ADRs is stale)". Align `releases/R0445_Denise_Pipeline_Hoists/R0445_Denise_Pipeline_Hoists.md:52` ("§4.5.1 criterion 1.15×") to the same form.

---

## 3. Conditions (must be applied before ratification)

### C1 — D3(ii)'s "retained verbatim" is not achievable as described for D1, and C-M2's own hazard is live

ADR-0053:157-160 says the pre-change steps 1–3 block and the pre-change `den_colour` "are retained verbatim as `static` reference functions", citing ADR-0051's C-M2 rule ("NOT a re-typed copy — a hand-copy could carry a transcription error that silently agrees with a wrong table builder", `docs/adr/0051-denise-collision-lut.md:87-90`).

For D2 this is achievable: `den_colour` is a function on `main` and can be copied wholesale. **For D1 it is not.** The pre-change block never was a function — it was inline in `den_tick`'s per-period loop — and the branch has already deleted it (`git diff main -- src/machine/am_chipset.c` removes it entirely). At Gate 3 the "preserved reference" can only be a transplant, and if performed by hand it is exactly the re-typed copy C-M2 forbids.

**Remediation:** D3(ii) must state the mechanism: the D1 reference is extracted mechanically from `main:src/machine/am_chipset.c` (name the base commit and the line range), its only permitted edits are the function wrapper and writing the per-period `b` into `ref_bq[q]`, and Gate 3 records a diff of the reference body against the `main` text demonstrating that nothing else changed.

### C2 — the D2 test as specified does not pin the decode that ships

The shipped decode lives inline in `den_tick` (`src/machine/am_chipset.c:7598-7603`); the new `den_colour` takes `cpath`/`pf2_in_front` and never sees BPLCON0. A test that sweeps "all 2^16 `bplcon0` × 2 PF2PRI × 64 `b`" (ADR-0053:162-164) must therefore compute `cpath` **in its own second spelling** of the ternary, then compare new-`den_colour` against old-`den_colour`. Both sides can be right while `den_tick`'s own spelling is wrong; the test would pass. Coverage would fall back to whatever BPLCON0 values the goldens happen to exercise.

This is the same single-spelling discipline ADR-0037 D8 already enforces for node0071's window rule, and the same reason D3(ii) extracts `den_shift_cck` for D1.

**Remediation:** extract the decode into a `static` helper (e.g. `den_cpath(uint16_t bplcon0)`) with one call site in `den_tick`, and have `test_denise_hoists` drive that helper. One spelling, tested.

### C3 — the D1 test must be sequential, and D3(i)'s "sharpest check" wording overstates the goldens

The `denise_state_*` per-clock record is `cck clxdat den_hold den_units den_out den_sr_left spr_out[8] spr_sr_left[8]` (`tests/machine/test_denise_quiescence.c:520-525`, header emitted at 1656-1658, matching ADR-0042 D4 at `docs/adr/0042-denise-quiescence-gate.md:258-263`). ADR-0053 D3(i)'s claim that they record `den_out` and `den_sr_left` every colour clock is **correct** — I verified it in the source and by running the suite.

But they record neither `den_sr[6]` nor `den_hist[6]`. Those reach the goldens only indirectly, through the per-line published `den_line`/`den_code` buffers, and only for periods inside the window. `test_denise_hoists` is therefore not merely supplementary coverage of "states the goldens may not reach" — for `den_sr` and `den_hist` it is the **only direct check**. D3(i)'s "the sharpest check for D1" should be corrected accordingly.

**Remediation:** (a) restate D3(i) honestly; (b) require the D1 test to compare `bq[0..3]`, `den_sr[6]`, `den_sr_left`, `den_out` **and** `den_hist[6]` (the ADR already lists these — keep them); (c) require **≥2 consecutive colour clocks per case**, not one. The single-clock form misses the two states that matter most: `den_out` carried across a clock boundary, and `den_sr_left` crossing zero between clocks rather than within one. My own harness ran 3-clock sequences precisely for this reason.

### C4 — the D2 test's domain must be pinned against aliasing

"a set of `den_hold`/colour-table values" (ADR-0053:164) is unspecified. If `den_color[0..31]` are not pairwise distinct, a wrong palette index passes; if `den_hold` is a single value, HAM's three modify arms (`& 0x0FF0 | data`, `& 0x00FF | data<<8`, `& 0x0F0F | data<<4`) cannot be distinguished from each other.

**Remediation:** state the domain: `den_color[i]` pairwise distinct across all 32 entries, and a `den_hold` set whose three 4-bit components are pairwise distinct and non-zero (a handful of values suffices; say which).

### C5 — D4's revert rule is not measurable as written

D4 (ADR-0053:186-188) reverts R0445 "if `den:window` reads worse than Boot 3's 204.3 cyc/CCK by more than the instrument's own run-to-run spread on that guest".

**That spread is not a number in this repository.** `den:window` on busy_real has exactly one reading ever taken: 204.3 cyc/CCK (`releases/R0443_Denise_Collision_LUT/tests/target/03-R0443_pmu_busyreal.log:18`). The same log says so itself: "A direct A72 before/after needs Image E, pre-R0443 busy_real — optional". The only same-guest repeats that exist are on **busy**, across sessions and across builds — 194.0 (session 2), 218.2 (R0439, `docs/adr/0042-denise-quiescence-gate.md:437`), 201.958 (session 3, `02-R0443_pmu_busy.log:16`) — which is build-to-build variation, not run-to-run spread. The 194 → 202 jump on busy for a change expected to be neutral-or-better is itself evidence the instrument carries meaningful cross-build variation, which is what makes the threshold matter.

Francesco's condition-trigger discipline is explicit: "Declare the exact rule before running the measurement, so the result cannot be re-litigated afterward." An undefined threshold cannot be declared.

**Remediation:** make D4 numeric before the session — e.g. take N ≥ 3 repeats of the `den:window` reading in the confirmation session itself to establish the spread, then apply a stated threshold; or simply pre-declare a fixed number (e.g. "> 204.3 at all, on ≥ 2 of 3 repeats"). Either is fine; leaving it as prose is not.

### C6 — D4's comparison is confounded by R0444, and is silent on a null result

Two gaps in the same rule:

1. Boot 3's 204.3 was measured on the **R0443-shipped image**. The proposed confirmation is "a PMU image of main", which by then will also carry R0444's governor (branch pushed, image staged, target session deferred to this evening per the state file). A worsening would not be attributable to R0445. **Remediation:** pin the comparison to two images differing only by R0445, or measure both arms in the same session.
2. D4 names only a **worsening** as a trigger. A null result — R0445 measurably improves nothing on the A72 — is the outcome R0439 actually produced on the host, and the ADR is silent on it. Given that a change to the frozen model's hot path with no measured benefit is exactly what R0439's own Gate 4 refused to ship (`releases/R0439_Denise_Out_Of_Window_Fast_Path/R0439_Denise_Out_Of_Window_Fast_Path.md:134`), the rule should say what a null reading means. **Remediation:** state it.

### C7 — F-DH5 claims a complete enumeration and omits two ratified sentences R0445 falsifies

`releases/R0445_Denise_Pipeline_Hoists/docs/research_gate0.md:47` heads the list "The touched ratified text, **enumerated** with dispositions", and the Gate 0 protocol's completeness family is what this record substitutes for the AHRM corpus search. Two items are missing:

**(a) ADR-0037 D3's Gate 3 rendering R-4** (`docs/adr/0037-denise-playfield.md:278-281`): "HIRES, BPU, PF1H, PF2H and the window bounds are read once at the head of each colour clock **and BPLCON0/BPLCON2/the palette per period** — behaviourally identical to 'read at the emit period', because no writer runs between two periods of one colour clock." After D2, BPLCON0 and BPLCON2 are read once at the head; only the palette and `den_hold` remain per period. This sentence needs the same in-place annotation ADR-0053 D5 already promises for ADR-0037.

**(b) ADR-0037's own 2026-09-04 R0433 annotation** (`docs/adr/0037-denise-playfield.md:340-356`): "D3's steps 1, 2 and 3 now sit under ONE SKIP … **both INSIDE the per-period loop**" and, at 355-356, "**nothing moves above the loop**". This is the twin of the ADR-0042 D3 sentence ADR-0053 does name at its own line 8 — and F-DH5 dispositions ADR-0037 D3 as "*unchanged, the tail is still per period*", which is not true of this annotation.

**Remediation:** add both to F-DH5 with dispositions, and annotate both in place at Gate 3.

### C8 — the ADR-0042 D3 amendment is scoped to the prose sentence and leaves the normative code sketch false

ADR-0053 amends `docs/adr/0042-denise-quiescence-gate.md:194` ("Nothing moves above the loop"). Verified: that sentence exists and reads as claimed. But D3's illustrative block at `0042:199-218` places `if (!chipset->den_pf_quiet) { ... the existing shift / history / tap block ... }` under the heading "**Per period q:**". That sketch becomes false with D1.

Separately, and to be fair to the drafters: I checked whether D2's "Not invalidated, with the reason" list (`0042:183-190`, BPLCON0/1/2 need not clear `den_pf_quiet`) survives R0445. **It does** — under quiescence `den_colour` is not called at all and `b` is 0 regardless of BPLCON0 — so no amendment is owed there.

**Remediation:** extend the ADR-0042 annotation to the D3 sketch, or state explicitly that the sketch is illustrative and now stale.

### C9 — Gate 4 must record the Amiga-speed multiple, and D4(c) must name its referent guest

Francesco's standing rule of 2026-09-04 (ADR-0040 ratification): "**Every component release owes a measurement at Gate 4**: run the frozen R0375 method … and record wall clock **and Amiga-speed multiple** in the release's validation report." R0443 complied (`releases/R0443_Denise_Collision_LUT/docs/gate4_result.md`: busy_real 6.12× → 7.45×, busy 7.66× → 7.58×). ADR-0053 D4(c) and the release document's Gate 4 criteria state only seconds (5.118 → 4.892; 5.073 → 4.858).

Second half: D4(c) says "not a regression on either guest", which is stricter than R0443's outcome and therefore fine — but the condition-trigger discipline fixes **busy** as the criterion's normative referent, and D4's A72 revert rule then switches to **busy_real** alone. Say which guest arbitrates which decision.

**Remediation:** add the Amiga-speed multiple for both guests to Gate 4's criteria; name the referent guest in D4(c) and in the revert rule.

### C10 — the "~1.21×" projection is unexplained arithmetic (§7.2)

ADR-0053:243-244: "Busy+output on the A72 projects from 1.18× toward ~1.21× (ESTIMATED from the host delta; A72 TO VERIFY)." The label is honest, but the number is not derivable from anything stated: 1.18 × 1.044 = **1.232**, not 1.21. If the difference is a deliberate discount (e.g. because "output" is a separate cost the model speedup does not touch), that reasoning is the constant's explanation and must be present. Same figure repeated at `R0445_Denise_Pipeline_Hoists.md:59-60`.

**Remediation:** show the arithmetic, give a range, or drop the number.

---

## 4. Minor

- **M1 — superadditivity is stated as fact.** ADR-0053:55-57: "The combined gain exceeds the sum **because** the two hoists leave `den_tick`'s per-period loop with fewer memory-resident operands, which the optimizer exploits jointly." Plausible (findings §7 documents the aliasing-forced reloads), but unmeasured. The three figures being compared were also taken against three different baselines in different QEMU sessions — findings §5's 5.116 s, §8's 5.275 s ("QEMU drifted slower this run"), R0445's 5.118 s — so part of the 3.0% → 4.4% gap may be session variance. Label it an inference.
- **M2 — new comment, slightly inexact.** `src/machine/am_chipset.c:6860`: "HOLD-AND-MODIFY: HOMOD, !DBLPF, !HIRES, **BPU 5/6**". The condition is `bpu >= 5`, which also admits BPU 7. No behavioural consequence (BPU 7 masks every plane, so `b` = 0, ctrl = 0, `den_color[0]`), and the wording is inherited from the pre-change comment — but R0445 wrote this line, and ADR-0037 D4 itself says "BPU ≥ 5".
- **M3 — dead initialiser reads as a claim.** `src/machine/am_chipset.c:7696`: `uint8_t last = chipset->den_out;`. `q = 0` always takes case A (HIRES, or `q` even), so `last` is overwritten before `outq[0]` is stored, in both resolutions, always. Harmless and arguably defensive, but it invites a reader to infer that the latch can hold across a colour-clock boundary at `q = 0`, which it cannot. Three words of comment would close it.
- **M4 — the strongest ratified support for D2 is not cited.** ADR-0037 D3's Gate 3 rendering R-4 (`0037:278-281`) already states, ratified, that "no writer runs between two periods of one colour clock". ADR-0053 D2 argues instead from ADR-0037 D6's engine order (a weaker form of the same fact). Citing R-4 would be stronger — and, per C7(a), R-4 is text this release must annotate anyway.
- **M5 — one figure attributed to a section that carries a different one.** F-DH4 cites "findings §5, §8" for "S1 −1.7%". §8's table does say −1.7% (`research/Denise_Cost/findings.md:245-248`); **§5's own table says ~1.6%** (5.116 → 5.036 s, line 122). Both readings exist and §8 is the later reconciled one — this is not a fabrication — but the citation should point at §8 for 1.7%, not at both jointly. Same for ADR-0053:40 ("the shift-register loops ~1.7%"), where §6's cost map says 1.6% and §8 revises it.

---

## 5. Verified sound

I traced these by hand and, where noted, mechanically. All correct.

**A. Exactness of D1 — no state found where the two differ.**

- **Hand traces, all matching the pre-change per-period semantics:** HIRES with `den_sr_left` ∈ {0, 1, 2, 3, 4, 16}; LORES with `den_sr_left` ∈ {0, 1, 2, 16}. The run-dry-mid-clock case is reproduced exactly: for `j ≥ k` the batched form emits 0 and the pre-change form, with `den_sr_left == 0`, takes the `else` arm of case A and assigns `den_out = 0` — the same value, at the same period.
- **Case B (LORES odd `q`) interacting with a dry serialiser:** `outq[q] = last` holds the latch; when the serialiser runs dry at the even period, `last` is 0 and the odd period repeats 0 — identical to the pre-change hold of a `den_out` just set to 0. The `j = q >> 1` mapping is right: only even `q` shift, and they are shifting periods 0 and 1.
- **`den_out` at end of clock:** `outq[3]` in both forms (in LORES, `outq[3] = outq[2]` by the hold).
- **History push order and tap:** the pre-change loop pushes at **every** period (the push is outside the case-A guard, inside the quiescence guard), so 4 pushes per clock in both resolutions. `(den_hist[i] << 4) | push` with `outq[0]` at bit 3 is exactly four successive `<< 1` pushes. Period `q`'s tap was read after its own push with `3 − q` pushes still to come, so it is bit `tap + 3 − q` of the final register = bit `(3 − q)` of the 4-bit field at `tap`. The code's `bq[0]←field>>3 … bq[3]←field&1` is that mapping. No bit is lost: `tap + 3 ≤ 39 < 64`.
- **BPU masking:** applied at the tap in both forms, from the same once-per-clock `bpu`. The push happens **before** the mask test in both, so the history is maintained regardless of BPU — correct per ADR-0037 D3 ("BPU is a DISPLAY decision, not a loading one"). BPU = 7 → no plane contributes, all `bq` = 0. BPU = 0 → `i+1 <= 0` false for every `i`, all `bq` = 0. `(i+1) <= bpu` is ADR-0037's "b_i := 0 for i > BPU".
- **PF1H/PF2H maximum:** `d ≤ 15`, `tap = 6 + 2·15 = 36`, field spans bits 36–39. `den_hist` stays 64-bit; the ADR's amended comment ("at most bit 39") is right.
- **Shift-by-k identity:** `(uint16_t)(x << k)` equals `k` successive `(uint16_t)(x << 1)` under mod-2^16 truncation; `k ≤ 4` so no UB on the promoted `int`.
- **Mechanical confirmation:** I transcribed `main`'s per-period block and the branch's batched block into an independent harness and swept `hires ∈ {0,1}` × `pf_quiet ∈ {0,1}` × `den_sr_left ∈ [0,16]` × `bpu ∈ [0,7]` × `pf1h ∈ [0,15]` × sampled `pf2h` × 24 random `den_sr[6]`/`den_hist[6]`/`den_out` seeds, **three consecutive colour clocks each**, comparing `bq[0..3]` and the full state after every clock. **6,893,568 clock comparisons, 0 differences.**

**The reorder is safe, which is the non-obvious half of D1.** Pre-change, steps 1–3 were interleaved with the per-period tail; now all four periods' steps 1–3 run first. I verified by exhaustive grep that nothing in the tail writes any input of the batched block: `den_sr[]` is written only at `am_chipset.c:902` (reset), `6764` (`den_load`) and `7746`; `den_sr_left` only at `905`, `6766`, `7748`; `den_out` only at `906`, `7749`; `den_hist[]` only at `903`, `7808`. `bplcon0/1/2` are written only at `416`, `896-897` (reset) and `1380`, `1505`, `1514` (the register write path) — none reachable from `den_sprites`, `den_collide` or `den_colour`. And `den_out`'s intermediate per-period values are read by nothing outside the block; the end-of-tick quiescence re-derivation (`7990-7996`) reads the final values, which are identical.

**`den_pf_quiet` is genuinely invariant across the four periods.** Cleared in exactly one place, `den_load:6761`; `den_load`'s only two callers are `am_chipset_custom_write`'s BPL1DAT case (`1484`) and `bpl_tick` (`3786`), and `bpl_tick` runs at `8568`, before `den_tick` at `8671`. Set at `310` (init), `923` (reset) and `7996` (after the loop). Structural check 15 pins exactly this. So the one guard above the loop reads what four guards would have read — the ADR's argument at 96-99 is correct, and the in-code comment at `7680-7690` states it accurately.

**B. Exactness of D2.**

- `cpath`'s ternary reproduces ADR-0037 D4's precedence exactly, and the fall-throughs are preserved because **every branch of the old chain returns**: the DBLPF block returns on all three sub-paths (`6852`, `6855`, `6857`), and HAM's `switch` returns on all four arms (`6888`, `6890`, `6892`, `6894`) — so no path can fall out of HAM into the EHB test. The two named edge cases behave identically: **HOMOD with HIRES** → old chain reaches ordinary (`homod` fails EHB's `!homod`), new gives `cpath = 0` → ordinary; **HOMOD with BPU < 5** → same, ordinary. The comment at `6936-6938` documenting exactly this fall-through remains true.
- The conditions are mutually consistent by construction (`homod` and `!homod` are exclusive), so the ternary's ordering introduces no ambiguity.
- **Mechanically confirmed exhaustively:** all 65,536 BPLCON0 values, old chain vs new `cpath` + the three `cpath ==` tests, **0 differences**. Bit macros verified against `include/aminds/am_chipset.h:1289-1292`.
- `pf2_in_front` reads the same register bit through the same macro (`AM_CHIPSET_BPLCON2_PF2PRI`, bit 6, `am_chipset.h:1319`).
- **`den_hold` is the only remaining per-period input**, and it is still read inside `den_colour` per period (`6890`, `6892`, `6894`), preserving C-DN2/C-DS9. The palette is likewise still read per period through `chipset`, preserving C-DN1's mid-line COLOR00 timing. `den_tick` has no early return (checked), so the top-of-function decode is always reached; there is exactly one `den_colour` call site (`7870`).

**C. The ADR-0042 D3 interaction.**

The claim that this is not alternative (G) is **correct**, and I checked it against (G)'s actual text (`0042:410-418`) rather than the ADR's paraphrase. (G) was rejected for six specific consequences: a second spelling of node0071's window rule, a third `bpl_vertical_open` caller (check 6), a fourth `den_spr` assignment (check 8), a second `den_hold` site (check 11), a third `clxdat` writer (check 14), and making `den_tick` a second producer of presence and collision bits. **D1 causes none of them** — the window compare, colour selection, sprite merge, collision, the three buffer writes and the hold all stay inside the per-period loop (`am_chipset.c:7820-7951`), consuming `bq[q]` where they consumed `b`. Alternative (J) (`0042:431-448`) is also correctly distinguished: (J) *added* a per-period branch, D1/D2 *remove* per-period work.

I ran `tests/check_denise_structure.sh` on the branch: **exit 0, all checks pass**. The script's header enumerates 15 numbered checks (check 15 covers both quiescence flags and prints two lines, which is why 16 `[PASS]` lines appear) — so the ADR's "fifteen structural checks" is **correct**, and every individual check number cited in the in-code comment at `7671-7676` (6, 8, 10, 11, 12, 14) maps to the right check. `am_ep_den_class`'s third `bpl_vertical_open` call is inside `#ifdef AM_ENGINE_PROFILE` (`8097`) and is pre-existing, not R0445's.

**D. The proof and acceptance — the parts that hold.**

- The goldens do record `den_out` and `den_sr_left` every colour clock, as claimed (verified in source and by execution).
- **I ran the suite on the branch: all 19 `denise_state_*` goldens reproduce byte-for-byte** against the pre-R0433 engine's output, including `denise_state_rundry` (C-DN5's run-dry case), `denise_state_bpuraise`, `denise_state_pfscroll` (PF1H 5 / PF2H 3), `denise_state_pfham`, `denise_state_pfdual`, `denise_state_idle100` (62,400 records) and `denise_state_pal313`. This is real, independently reproduced evidence for D3(i), and it is strong.
- ADR-0049 D6's prerequisite claim is **correct**: D6 (`0049:210-226`) closes Lever B to code until `den_tick`'s in-window cost is re-measured on the representative guest, and Boot 3 supplies it (204.3 cyc/CCK on busy_real). No D6 exception is needed, and the ADR is right to say so rather than borrowing R0443's.
- The `den:window` instrument brackets the **whole** `den_tick` call (`8670-8672`), classified per colour clock by `am_ep_den_class`. So the batched block stays inside the instrumented region and no work migrates between PMU classes — the revert rule's metric is at least well-defined in kind, whatever C5 and C6 say about its threshold and its baseline.
- The ship-before-A72 recommendation is **honestly argued**, and I say so having looked for the opposite. It names the R0439 counter-example, gives a mechanistic reason to expect a different sign (R0439 added a per-period branch; D1/D2 remove per-period work — confirmed against (J)'s own text), states that fidelity cannot regress, notes that tonight's pacing image is on a different branch and unaffected, and puts the choice in front of Francesco with both dispositions costed. It also does not hide that the A72 sign is "a measurement, not an inference" (F-DH4).

**E. Manifest discipline.**

- **§6.5 (smallest correct change): clean.** `git diff --name-status main` is five files: the ADR, the release document, the Gate 0 record, the state file, and `src/machine/am_chipset.c`. The source diff touches only `den_colour` and `den_tick`. No incidental refactoring, no drive-by fixes.
- **§7.2 (No Magic): the four explanations are present in the shipped code**, relocated to the batched steps as D5 promises — the 6 as F-DN7/C-DN10 (`7761-7771`), the 2·d as C-DN9/F-DN3 (`7773-7779`), the dry serialiser as C-DN5 with its hardware trigger (`7715-7724`), and the BPU mask as F-DN2/C-DN3 including the BPU = 7 and BPU = 0 cases (`7785-7802`). The prototype had dropped these; the branch has restored them. The new comments also correctly explain the two things a reader could not otherwise reconstruct: why `k = min(nshift, den_sr_left)` reproduces the dry case, and why period `q`'s tap is bit `3 − q` of the field.
- **§7.3 (priority order): correctly applied.** This is a Performance change (fifth) that is required to cost zero Historical Fidelity (first) and zero Architectural Correctness (second), and the ADR subordinates it accordingly: alternative (D) rejects "a tolerance or 'equivalent modulo timing' reading anywhere", and D4's failure branch says a golden difference is "a Gate-3 defect to fix, never a tolerance to add". That is the right ordering, stated in the right place.
- **§4.1 / no new architecture:** confirmed. No new CPU state, no new `am_chipset_t` field, no header change, no new engine, no new call site, no new PMU slot, no golden regenerated. `sizeof(am_machine_t)` stays 1,319,336, asserted at `src/hal/rpi4/main.c:140`.
- **Frozen guest figures check out:** busy/busy_real 134,784,170 CCK / 26,885,971 steps and rulez 134,782,603 / 26,916,013 both appear in the repository's own records.

**F. Measurement honesty.** The host measurement is labelled `MEASURED ON QEMU/M1` with A72 `TO VERIFY` in the ADR (55), the Gate 0 record (F-DH4) and the release document (26). The method is stated (interleaved ×4 against a fresh main baseline, medians, "every R0445 run below every main run"), which is the discipline this campaign settled on. The one projection stated with a number is flagged ESTIMATED — its arithmetic is the subject of C10, not its labelling.

---

## 6. Does this need a new ADR? Does it change Gate 0 or Gate 1 scope?

**A new ADR is not required, and ADR-0053's own existence is the right call — but for a reason worth stating rather than assuming.** R0445 introduces no new architectural surface, no new CPU or chipset state, and no new component relationship: `den_tick`'s inputs, outputs, state fields, call sites and engine position are all unchanged, and every Denise convention (C-DN1…C-DN10, C-DS9, C-CX*) is untouched. What it does change is the *implementation* of two ratified decisions and, consequentially, three ratified *sentences* about that implementation (ADR-0042 D3's placement sentence and its code sketch; ADR-0037 D3's R-4 rendering and its R0433 annotation). Under this project's established form — ADR-0051 for R0443 is the precedent, and it is a good one — a ratified ADR's implementation text is amended by a new, dated, implementation-only ADR that annotates the originals in place rather than rewriting them. ADR-0053 follows that form correctly. Recording the count in `CUSTOM_CHIPSET_MILESTONE_STATE.md` remains owed at Gate 5.

**Boundaries touched, explicitly:**

| Boundary | Touched? | How |
|---|---|---|
| §14.2 Layer Responsibility | No | Change is wholly inside the machine layer, one function pair in `src/machine/am_chipset.c`. No HAL, no bus, no CPU. |
| §14.3 No Leakage | No | `cpath`/`pf2_in_front` are passed as parameters from `den_tick` to `den_colour` — both already inside Denise. Nothing crosses an engine boundary that did not already cross it. |
| §14.4 HAL boundaries | No | `git diff --name-status main` shows no `src/hal/` file. |
| §15.6 State Ownership | **Yes, and correctly** | `den_sr`, `den_sr_left`, `den_out`, `den_hist` keep exactly the writers they had (`den_load`, reset/init, `den_tick`) — verified exhaustively by grep. D1 changes *when within one tick* `den_tick` writes them, not *who*. |
| §16.2 Component Isolation | No | `den_colour` remains a pure function of `(chipset, b, cpath, pf2_in_front)`; it is still `const am_chipset_t *`. Single call site preserved. |
| §16.3 No Hidden Coupling | **Yes, and it is the risk** | Hoisting steps 1–3 above the loop creates a *reordering* dependency: it is only exact because the per-period tail writes none of the batched block's inputs. That coupling is now load-bearing and was previously enforced by construction. This is exactly what C1–C3 are for — the preserved-reference test is what turns "true today" into "checked". |

**Nothing here should send the release backward to Gate 0.** The scope is right, the milestone is right (Custom Chipset, Roadmap v1.4), the escalation to Opus for Gate 2 by the R0443 precedent is right, and Gate 0's finding stands. **One Gate 1 specification change is required** and it is C2 (extract the `cpath` decode to a helper) — that is a change to D2's and D3(ii)'s specified implementation, not merely to the ADR's prose, and it should be made in the ADR before ratification rather than discovered at Gate 3. C1 and C3–C6 are ADR text; C7–C8 are annotation scope; C9–C10 are Gate 4 criteria and one number.

**On Gate 3's model:** ADR-0053 does not address whether Gate 3 needs escalation. The release document (line 12-14) assigns it to the main session on the grounds that the implementation already exists as the research prototype and adds only the helper split, the reference test and comments. I agree, and I record the judgement explicitly here because `CLAUDE.md`'s scope-boundary clause requires each release's own Gate 2 to make it rather than inherit it: **Gate 3 does not require escalation**, provided C1–C4 are carried into it as written obligations, because the remaining work is a mechanical extraction plus a test whose oracle is specified.

---

## 7. Citations checked

| Citation (ADR-0053 / Gate 0 record) | Status |
|---|---|
| Manifest §4.5.1 carries the 1.15× criterion, "as corrected 2026-09-08" | **WRONG** — §4.5.1 (`Manifest:746-757`) carries no number; Manifest last edited 2026-08-25 (`16407975`). See **B1**. |
| ADR-0042 D3's placement sentence "Nothing moves above the loop" | **OK** — `docs/adr/0042-denise-quiescence-gate.md:194`, verbatim. |
| ADR-0042 alternative (G), rejected at B-3 for the six named consequences | **OK** — `0042:410-418`; all six consequences present as described. |
| ADR-0042 alternative (J) = R0439's fast path, per-period branch added, A72 regression | **OK** — `0042:431-448`; `den:window` 194.0 → 218.2 and "~5% slower" both present. |
| R0439 host-neutral / A72 regression | **OK** — host: "F-3 the host proxy shows NO saving: −0.6% busy" (`R0439_Denise_Out_Of_Window_Fast_Path.md:133`); A72: (J) above. |
| ADR-0037 D3 steps 1–3, cases A/B, history register, BPU mask | **OK** — `0037:224-248`; the code implements each as written. |
| ADR-0037 D4's order of precedence (DBLPF → HAM → EHB → ordinary) | **OK** — `0037:376-397`; `cpath` reproduces it exactly (65,536/65,536 verified). |
| ADR-0037 D3 "the 6" = F-DN7/C-DN10, "the 2·d" = C-DN9/F-DN3 | **OK** — `0037:238-248`; restored in code at `7761-7779`. |
| ADR-0051's C-M2 preserved-reference rule | **OK** — `docs/adr/0051-denise-collision-lut.md:87-90`, says what is claimed. But see **C1** on whether R0445 can satisfy it as described. |
| ADR-0051's enrolment precedent (`test_collision_lut` in `verify`) | **OK** — `CMakeLists.txt:1096`, `2684`, `3056`, `3090`. |
| `denise_state_*` goldens record `den_out` and `den_sr_left` every colour clock | **OK** — `tests/machine/test_denise_quiescence.c:520-525`, `1656-1658`; ADR-0042 D4 at `0042:258-263`. (They do **not** record `den_sr`/`den_hist` — see **C3**.) |
| Boot 3: `den:window` 204.3 cyc/CCK, ~31% of run, busy_real | **OK** — `releases/R0443_Denise_Collision_LUT/tests/target/03-R0443_pmu_busyreal.log:18` (30.66%). |
| "the instrument's own run-to-run spread on that guest" | **NOT FOUND** — no such number exists in the repository. See **C5**. |
| Frozen guests: busy/busy_real 134,784,170 CCK / 26,885,971 steps; rulez 134,782,603 / 26,916,013 | **OK** — corroborated in `CUSTOM_CHIPSET_MILESTONE_STATE.md:788-789`, `research/PGO_Layout/findings.md:15`, `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md:1669-1670`. |
| "fifteen Denise structural checks" | **OK** — the script enumerates 15 numbered checks; 15/15 pass on the branch (exit 0). Individual numbers cited (6, 8, 10, 11, 12, 14, 15) all map correctly. |
| ADR-0049 D6's prerequisite met by Boot 3; no exception needed | **OK** — `0049:210-226`. |
| findings §4/§5 (S1 design and result), §7/§8 (S1b design and result) | **OK** — `research/Denise_Cost/findings.md:83-155`, `203-300`; all four sections exist and carry the claimed content. |
| "S1 −1.7%" attributed to §5 and §8 jointly | **PARTLY WRONG (minor)** — §8's table says −1.7% (line 245-248); §5's table says ~1.6% (line 122). See **M5**. |
| "verify 129 suites" | **OK by consistency** — matches the repository's own recent records (R0443, R0444); not independently re-run here, and it is Gate 4's to confirm. |
| `sizeof(am_machine_t)` = 1,319,336 | **OK** — asserted at `src/hal/rpi4/main.c:140`. |
| ADR-0016 C10 (no heap) | **OK** — `docs/adr/0016-*.md:59`; no allocation in the diff. |
| Francesco's decision 2026-09-09 ("ok procediamo con S1+S1b") | **OK (as recorded)** — `CUSTOM_CHIPSET_MILESTONE_STATE.md:30`. Not independently verifiable; it is a recorded instruction. |
| F-DH5's claim to be a complete enumeration of touched ratified text | **INCOMPLETE** — omits `0037:278-281` (R-4) and `0037:340-356` (the R0433 annotation). See **C7**. |

---

## 8. What Francesco has to decide

Three things, in order:

1. **Whether to accept the FAIL as I have classified it.** It rests entirely on his own 2026-09-06 ruling that a misattributed citation is blocking regardless of consequence. If he reads "(Manifest §4.5.1 as corrected 2026-09-08)" as the house shorthand for "his §4.5.1 decision, corrected on that date" rather than a claim about the Manifest's text, this drops to a condition and the verdict becomes PASS WITH CONDITIONS. I have applied the ruling's letter, as the ruling itself instructs, and I flag that the drafters may well have meant the shorthand — but ADR-0052's phrasing shows the shorthand has a correct form and this is not it.

2. **The D4 disposition — ship on host evidence, or hold for the A72.** This is his by the ADR's own construction and I do not displace it. My input is only that the recommended option's revert rule is not currently enforceable (C5) and not currently isolated from R0444 (C6); if he chooses to ship, those two should be fixed first, because the whole value of a pre-declared rule is that it cannot be re-litigated after the number arrives.

3. **Ratification of ADR-0053** once B1 and C1–C10 are applied, which is his alone under §6.3 — I propose and analyse only, and this verdict is a recommendation, not a gate-pass.

**Files:** `/home/francesco/projects/Aminds/docs/adr/0053-denise-pipeline-hoists.md`, `/home/francesco/projects/Aminds/releases/R0445_Denise_Pipeline_Hoists/R0445_Denise_Pipeline_Hoists.md`, `/home/francesco/projects/Aminds/releases/R0445_Denise_Pipeline_Hoists/docs/research_gate0.md`, `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/docs/adr/0037-denise-playfield.md`, `/home/francesco/projects/Aminds/docs/adr/0042-denise-quiescence-gate.md`, `/home/francesco/projects/Aminds/tests/check_denise_structure.sh`, `/home/francesco/projects/Aminds/tests/machine/test_denise_quiescence.c`, `/home/francesco/projects/Aminds/research/Denise_Cost/findings.md`, `/home/francesco/projects/Aminds/releases/R0443_Denise_Collision_LUT/tests/target/03-R0443_pmu_busyreal.log`, `/home/francesco/projects/Aminds/Aminds_Development_Manifest_v1.3.md`.
