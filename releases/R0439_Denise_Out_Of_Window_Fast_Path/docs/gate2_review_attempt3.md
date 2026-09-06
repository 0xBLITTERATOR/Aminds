# R0439 — Gate 2 Architecture Review (blind, attempt 3, narrow)

- **Model:** Opus 5 (`claude-opus-5`), invoked through the
  `gate-architecture-review` subagent, whose frontmatter carries
  `model: opus`. This is the rule-13 escalation the release document
  decided at Gate 0 ("Opus for Gates 2 and 3, as R0433"), recorded here
  under rule 14. **The Machine Timing design-phase override does NOT
  apply** — that milestone and its design phase closed 2026-08-24
  (`CLAUDE.md`, the retained section), so this Gate runs on the
  frontmatter default. No `model: fable` invocation was attempted for
  this Gate and no fallback was observed; nothing further is owed under
  rule 14's no-silent-escalation clause.
- **Date:** 2026-09-06.
- **Kind:** blind — **attempt 3, NARROW**, by attempt 2's own
  disposition: "the D5 addendum's mutation table and scenario list, spec
  §2.1, the A-i paragraph and the six condition edits. Nothing else in
  this release needs to be re-read blind." Attempt 2 FAILed with 2
  blocking, 6 conditions, 6 minor (14 findings), all reported applied in
  commit `84e65e4`.
- **Under review (the narrow scope, and nothing else):**
  `docs/adr/0042-denise-quiescence-gate.md` — the **R0439 addendum to
  D5** (files list, scenarios (ix)–(xiii), obligations, mutations) and
  D3' where the addendum depends on it; `specs/…§1.4, §2, §2.1, §3`;
  `docs/research_gate0.md` — the A-i paragraph (both sweeps), the six new
  A-ii rows, F-OW6's numbers; `docs/guides/GATE0_RESEARCH_PROTOCOL.md` —
  the new A-iv-quinquies item; the release document's counts and Gate
  plan; the state file's R0439 §1 block and ledger row.
- **Method.** The 14 attempt-2 findings audited one by one against the
  amended text, strictly (RESOLVED only if the requested fix is present
  **and correct**); then a fresh read of the same narrow scope at the
  same standard. **Both AHRM sweeps were re-executed** over the 746-node
  cache (wrapped and unwrapped phrase sweep; the register-name sweep),
  and the sweep outputs were diffed against the record's own
  enumerations and against the A-ii table, node by node. Every code
  claim was re-checked against `src/machine/am_chipset.c` and
  `tests/…` at the line. **Three probe programs were built against
  `build/libaminds_machine.a` and run**, so the decisive statements about
  scenario (xiii) and about scenario (ix)'s non-witness are measured, not
  argued.

---

## VERDICT

**FAIL** — **2 blocking, 2 conditions, 8 minor**. Of attempt 2's 14
findings: **13 RESOLVED, 1 PARTIALLY, 0 NOT**.

**Attempt 2's substance is confirmed by measurement.** Scenario (xiii)
is the right witness and its stated expectation is exactly what the
model produces: on an idle Denise at DIWSTRT `$2C81` / DIWSTOP `$2CC1`,
with a per-clock CLXDAT read, the record reads `$0001` on hpos **64
through 224** and `$0000` outside, with `den_pf_quiet = den_spr_quiet =
1` on every clock of the line (probe, below). Scenario (ix)'s
non-witness is likewise confirmed: on a DMA-fed open line with the
guest's own bitplane pattern, `den_pf_quiet` is **0 at hpos 64 and at
hpos 224**, and is 1 only for hpos 10–62. The two sweeps reproduce
exactly (55 wrapped / 61 unwrapped; 37 register nodes; 37 − 18 = the
nineteen names the record now lists, in the record's order), and all 79
swept nodes are dispositioned in A-ii. **No design fault; nothing
touches ADR-0047 D2, the equivalence, or the shape D3' transcribes.**

Both blockers are, once more, artifact statements — and both are of the
one class Francesco ruled on at ADR-0047's ratification (**R2: a
citation that does not carry the claim is blocking wherever found**),
applied here without downgrade by precedent:

- **B-1.** F-OW6's *replacement* explanation of the 5.23 %/5.24 %
  difference — the fix attempt 2 itself prescribed — is a derivation
  ADR-0047 does not carry and that the arithmetic refutes: 23.9 % × 74
  does **not** produce 5.24 % under the denominator that reproduces
  ADR-0047's own other two rows (it produces 5.27 %). The C-6 defect was
  repaired by substituting a second unsourced derivation for the first.
- **B-2.** Spec §2.1 (xi) attributes `cop_tick`'s wake-then-two-fetches
  sequence to "**ADR-0036 D8, the slot rule**". ADR-0036 D8 is "Status
  and interrupts: BBUSY, BZERO, BLIT, the Copper's BFD"; it decides the
  blitter-finished gate only. The slot rule and the WAKEUP slot claim are
  **ADR-0027 D3 and D4**.

Both are one-sentence repairs in a Gate 0 and a Gate 1 artifact. The two
conditions and eight minors are equally local. **Nothing here returns to
Gate 0's scope decision, to ADR-0047, or to the design.**

Presented as a recommendation for Francesco's approval; this review does
not pass the Gate.

---

## TASK 1 — Resolution audit of attempt 2's 14 findings

| # | attempt-2 finding | status | evidence |
|---|---|---|---|
| **B-1** | neither position-drop mutation has a witness in (ix); add scenario (xiii); re-attribute the three mutation rows; record (ix)'s non-witness reason; the dropped-conjunct/argument-substitution note; counts to five/twenty-nine everywhere | **RESOLVED** | **(xiii) is present in both, with the same definition.** ADR `:590-601`: "an idle Denise (no bitplane, no sprite: both quiescence flags 1 for the whole line — `setup_idle`'s stage) at the guest's window, DIWSTRT `$2C81` / DIWSTOP `$2CC1`, with CLXDAT **read at every colour clock** (`script_clxidle`'s `chip_clx` idiom …), one line inside the vertical window: … `$0001` on hpos 64 through 224 and `$0000` outside"; spec `:207-222` says the same and adds the two line cites, which I verified exactly (`setup_idle` at `test_denise_quiescence.c:811`, `script_clxidle` at `:1082`, `setup_dmawake` at `:905`, `setup_spridle` at `:952`). **Measured, not argued** (probe 1, `libaminds_machine.a`, `setup_idle`'s stage + `$2C81`/`$2CC1`, MODE_REGISTER order — read-clear, elapse, sample): `clxcon=0000 pf_quiet=1 spr_quiet=1`; `hpos 63 → 0000`, `hpos 64 → 0001`, … `hpos 224 → 0001`, `hpos 225 → 0000`; "first clock with clxdat=0001: 64; last: 224; other nonzero: 0". The closed form is as claimed: with CLXCON = 0, `((clxcon >> ENBP) & clxcon & MVBP) == 0` so `hits = AM_CHIPSET_CLXDAT_PF1_PF2` = `$0001` (`am_chipset.c:7348-7350`; `AM_CHIPSET_CLXDAT_PF1_PF2 = 0x0001`, `am_chipset.h:996`), ORed at `:7465`, cleared by the read at `:2935-2936`. hpos 64 (p0 = 128 out, p1 = 129 in) and hpos 224 (p0 = 448 in, p1 = 449 out) are the two split clocks under `p = 2*hpos + (q >= 2)` (`:7717`) ✓. **The three rows are re-attributed to (xiii)** with correct arithmetic and the explicit "**Colour, code and presence do NOT diverge** … CLXDAT is the only observable the window half protects" (ADR `:622-634`) — true of the code: under `den_pf_quiet` the in-window path writes `rgb = den_color[0]` with `code` untouched at 0 (`:7737-7739`) and `den_sprites` returns at its first statement with `present = 0` (`:6986-6989`). **(ix)'s non-witness reason is recorded** (`:634-639`) and measured true (probe 2: `first hpos with pf_quiet=0: 1 … last hpos with pf_quiet=1: 62`; pf = 0 at both hpos 64 and hpos 224) — one imprecision in its stated *mechanism*, m-2 below. **The dropped-conjunct note** is present and correct (`:640-644`): a dropped conjunct takes check (16)'s count 4 → 3; an argument substitution leaves it at 4 and leaves the statement's three names intact. **Counts:** ADR obligation (11) "the **five** new goldens … (twenty-nine in all)" `:612-613`; spec `:124`, `:128-130`; release document `:57-58`, `:97-98`; ledger `:906`. `k_scenarios[]` holds 24 today and `tests/machine/frozen/` holds 24 `denise_state_*.golden` ✓ 24 + 5 = 29. |
| **B-2** | the register sweep's enumeration false against its own output | **RESOLVED** | I re-ran the record's own command over the 746-node cache: **37 nodes**, exactly. The eighteen "new" names (`:110-112`) are all in the 37; **37 minus those 18 is exactly the nineteen the record now lists** — `node002E 0060 0070 0071 0077 0083 0084 0092 00A8 00AD 00B1 0169 01AC 0253 025F 02CC 02CD 02D1 02D2` — set-identical to my computed difference, and every one of the nineteen is also returned by the phrase sweep (checked node by node), so "already dispositioned by the phrase sweep" is true. The record also says where the first enumeration went wrong, which is the right record to leave (`:106-109`). |
| **C-1** | the `.{50}` wrapper is a context printer; six nodes never seen; protocol note owed | **RESOLVED** | Re-ran both forms: wrapped **55**, bare alternation **61**, and the six extra are exactly `node0021 node0082 node01E7 node024B node0257 node0262` — the six the record names (`:83-92`). All six have rows in A-ii and the dispositions are apt (Appendix-A modulo registers; the memory-allocation formula; the glossary's *display window*, quoted correctly; three page indexes). **Coverage is now complete and I checked it mechanically:** the union of the two sweeps is **79** nodes and **all 79 appear in the A-ii table**; the only two table entries not returned by a sweep are node015A/node015B, the deliberately added adjacent-statement nodes of A-v. The protocol note is installed as its own item, **A-iv-quinquies** (`GATE0_RESEARCH_PROTOCOL.md:121-129`), in the guide's checkbox/installed-after form, and its content is accurate ("55 against 61"; "a sweep's node count is evidence only when the matcher and the printer are different commands"). |
| **C-2** | the D5 addendum still said `static inline` and "in the file" | **RESOLVED** | ADR `:534` "(new, plain `static`, beside `den_tick`)"; `:544-549` "spelled exactly once in the **model code**, inside `den_in_window` (the research-only `am_ep_den_class` carries its own `p0`/`p1` copy under `#ifdef AM_ENGINE_PROFILE` — check (6)'s recorded exclusion, which check (16) reuses)". The ADR and the spec (`:34`, `:15-22`) now say the same thing. |
| **C-3** | (xii)'s DMACON enabled sprite DMA against its own manual arming | **RESOLVED** | Spec `:190-194`: "DMACON DMAEN|COPEN — **sprite DMA off**: the sprite is armed manually (node00C7's manual mode, as `setup_spridle` does, `:952`; with SPREN on and SPR0PT unset the DMA-fetched control pair would rewrite SPRxPOS/SPRxCTL and disarm the channel — F-DS1)". Verified: `setup_spridle` (`:952-965`) writes **no DMACON** ✓; and the failure mode is real — `spr_tick` gates on `DMAEN|SPREN` (`am_chipset.c:4411-4412`), every channel resets to `SPR_FETCH_CONTROL` (`:527-534`) with `spr_pt[] = 0` (`:479-486`), and the control-pair path calls `spr_deliver(…, 0/1, word)` (`:4491-4497`), which dispatches an `am_chipset_custom_write` to SPRxPOS/SPRxCTL — a CTL write being exactly what disarms (F-DS1, node0040: "DATA arms, CTL disarms"). One loose word only, m-8 below. |
| **C-4** | (xi)'s landing-clock sentence contradicted the code | **RESOLVED (content) / see B-2 (citation)** | Spec `:174-188` now derives it correctly and I verified every step against `cop_tick` (`am_chipset.c:4089-4125`): WAITING → condition met → `COP_WAKEUP`; then the slot test `if (!AM_SLOT_CPU_ELIGIBLE(timing->hpos) || chipset->bpl_claimed != 0u) return;`; then **the WAKEUP branch claims the slot and returns** (`:4106-4110`) — so the wake consumes the eligible slot **in the same tick**; FETCH1 and FETCH2 on the next two eligible unclaimed slots; `cop_execute(chipset, timing)` at the **end** of the FETCH2 tick (`:4125`). `AM_SLOT_CPU_ELIGIBLE(cck)` is `(cck & 1) == 0` (`am_chipset.h:2734`), so hpos 226, 0 and 2 are all eligible; `bpl_claimed` is set only by `bpl_tick`'s fetch (`:3771`) inside DDF (`$38`–`$D0` → hpos 56–208), so none of the three is claimed ✓. `am_chipset_tick` calls `cop_tick` at `:8455` and `den_tick` at `:8538` — cop first ✓, so the new COLOR00 is read by **the first of that clock's four periods**, as the spec now says. The ADR's own (xi) sentence still carries the older phrasing (m-1). |
| **C-5** | the ADR licensed a comment edit the spec forbade | **RESOLVED** | ADR `:536-538`: "the D3 **playfield-skip banner inside the loop** amended to name D3' (the function banner — 'a scan line is not an event in Denise' — is not touched)"; spec §1.4 `:109-114` the same. The two banners exist where the spec says (`am_chipset.c:7576-7602` the playfield-skip banner inside the loop; the function banner above `den_tick`, whose sentence sits at `:7500`), so Gate 4's bounds audit can now tell the hunks apart. |
| **C-6** | 5.23 %/5.24 % reconciled with a number no document carries | **PARTIALLY** | The invented "5.236 % unrounded" is **gone**, and both printed values are cited correctly (`pmu_profile.md:352` prints 5.23 %; ADR-0047 `:101` prints 5.24 %). But the replacement is a second unsourced derivation, and this one is checkably false → **B-1 (new)**. |
| **m-1** | 33.67 % vs 33.66 % | **RESOLVED** | `research_gate0.md:349-350`: "`den:window` 58.19% at 194.0 (33.66% as `pmu_profile.md` prints it; ADR-0047's table 33.67%, its own rounded inputs)" — both figures verified at `pmu_profile.md:350` and ADR-0047 `:99`, and for **this** row the "own rounded inputs" account does reproduce the number (58.2 × 194 ÷ 335.4 = 33.67 %). It is the border row where the same account fails (B-1). |
| **m-2** | the release document still counted twenty-four goldens | **RESOLVED** | Release document `:57-58` "(ADR-0042 D4's twenty-four, plus this release's five new scenarios (ix)–(xiii) — twenty-nine in all)" and `:97-98`; ledger `:906` "twenty-four … plus five new scenarios (ix)–(xiii) — twenty-nine". A repo-wide sweep of the count words finds no residual "twenty-eight"/"four new" anywhere. |
| **m-3** | one stale sentence in the state file | **RESOLVED** | `CUSTOM_CHIPSET_MILESTONE_STATE.md:41-43` now reads "Resume at the Gate 2 reviews: `…/gate2_review_attempt{1,2}.md` (both FAIL on artefact statements, no design fault, all applied; attempt 3 narrow)". The "is being written" sentence is gone. A different sentence four lines above is now stale instead (m-6). |
| **m-4** | `grep -A3` covered the predicate only just | **RESOLVED** | Spec `:252-254`: "the line and the next **four** (`grep -A4`; the statement is five lines as §1.2 spells it — the idiom checks (4) and (8) use with `-A2`/`-A4`)". §1.2's statement is indeed five lines (`:64-68`), and the script does use `-A2` at `check_denise_structure.sh:252` and `-A4` at `:347` ✓. |
| **m-5** | two under-specifications in check (16) | **RESOLVED** | Spec `:235-247`: (a) the body range is named — `sed -n '/^static int den_in_window/,/^}/p'`, check (12)'s idiom, which the script really uses (`check_denise_structure.sh:422`); (b) the expected attribution set is spelled **`"den_in_window den_tick "`** with the reason. I re-derived it against the script's awk/sed pair (`:417-421`): the definition line matches `^[a-zA-Z_].*\(` and is itself an occurrence of `[^a-zA-Z_]den_in_window\(`, so with `den_in_window` in the alternation it resolves to its own name; `sort -u` then orders `den_in_window` before `den_tick` ✓. |
| **m-6** | (ix) is nearly an existing scenario; say so | **RESOLVED** | Spec `:140-148` and ADR `:562-566` both name `setup_dmawake` as the base and enumerate the four differences (BPL1MOD 0 against the stage's −40, DMA on from the start, the Copper list, a full-frame length). I checked the stage register by register (`test_denise_quiescence.c:905-926`) and against the guest (`tests/execution/busy.c:167-185`: DIWSTRT `$2C81`, DIWSTOP `$2CC1`, DDF `$38`/`$D0`, BPLCON0 `$1200`, BPL1MOD 0) and the Copper list (`:122-131`: WAIT `(line << 8) | 1` at hpos 0, lines `$40`…`$F0` step `$10`, then the wait-forever pair) — the spec's description of both is exact. |

**Totals over the 14 rows: 13 RESOLVED, 1 PARTIALLY (C-6, carrying the
new B-1), 0 NOT.**

---

## TASK 2 — New findings (narrow scope)

### Blocking

#### B-1 — F-OW6's new account of the 5.23 %/5.24 % gap is a derivation ADR-0047 does not carry, and the arithmetic refutes it

**Evidence.** `research_gate0.md:344-348`:

> "`den:border` 23.86% of CCK at 73.6 net cycles = **5.23%** of the busy
> run as `pmu_profile.md` computes it — ADR-0047's ratified table prints
> **5.24%**, computed from its own rounded inputs (23.9% × 74): the two
> documents divide different inputs, and the bound below uses the
> ratified 5.24%"

ADR-0047 nowhere states how that cell was computed, and the arithmetic
does not support the account:

- The denominator implied by ADR-0047's own other two rows is ≈ 335.4
  cycles/CCK (`den:window` 58.2 × 194 → 33.67 % ✓; `den:vertical
  closed` 17.95 × 70 → 3.75 % ✓).
- **Under that same denominator, 23.9 × 74 = 17.686 → 5.27 %, not
  5.24 %.** No denominator reproduces all three of the ADR's rows from
  its rounded inputs.
- The 5.24 % is in fact carried from ADR-0047's own cycles table
  (`:126`: "**B — Denise border** | 2.367e9 | 1.58 s | **5.24%**"), and
  both documents divide the **same** measured cycles: 2.367e9 ÷ 45.2e9 =
  5.2367 % → 5.24 % (the ADR's rounded run length), against 2.367e9 ÷
  (30.245 s × 1.495 GHz = 45.216e9) = 5.2349 % → 5.23 % (the profile's,
  `pmu_profile.md:342-344`). **One measurement, a last-digit rounding of
  the divisor — not "different inputs".**

This is the same class of defect as attempt 2's C-6, repaired by
substituting a second unsourced derivation for the first, in the very
record whose job is to keep §6.4 and §7.2. Graded blocking under
Francesco's ADR-0047 ratification note **R2** ("a fabricated citation is
blocking wherever found"), without downgrade by precedent.

**Fix (exact, and checkable):**

> "`den:border` 23.86% of CCK at 73.6 net cycles = 2.367e9 cycles.
> `pmu_profile.md:352` divides that by the real busy run (30.245 s ×
> 1.495 GHz ≈ 45.216e9) and prints **5.23%**; ADR-0047's ratified gap
> table `:126` divides the same 2.367e9 by its rounded 45.2e9 and prints
> **5.24%** — one measurement, the last digit differing by the rounding
> of the divisor. The bound below uses the ratified **5.24%**."

Apply the same discipline to the `den:window` sentence at `:349-350`
(33.66 % / 33.67 % is the same one-measurement, last-digit case; the
"its own rounded inputs" parenthetical happens to reproduce that row but
asserts a computation ADR-0047 does not state either).

#### B-2 — Spec §2.1 (xi) attributes the Copper's slot rule to ADR-0036 D8, which does not carry it

**Evidence.** Spec `:175`:

> "`cop_tick`'s sequence (**ADR-0036 D8, the slot rule**): the satisfied
> WAIT turns WAITING into WAKEUP and, in the same tick if the slot is
> CPU-eligible and unclaimed …, the **wake consumes that slot** …"

`ADR-0036` **D8** is titled "**Status and interrupts: BBUSY, BZERO,
BLIT, the Copper's BFD**" (`docs/adr/0036-blitter.md:694`). Its only
Copper content is the BFD gate — "while `cop_state` = WAITING the WAIT
condition becomes `cop_condition_met(...) && (BFD || !blt_busy)`" — a
gate this scenario does not exercise (no blitter). It decides nothing
about slots, wakes or fetch cadence.

The rule the sentence describes is **ADR-0027**'s: Decision 3 "Slot
claiming — the EVEN class" and Decision 4's WAIT semantics, which state
it in the words the spec is paraphrasing — "**On satisfy: one WAKEUP
slot claim** (F-CP1's 'one extra memory cycle to wake up' …); the
wake-up claims the FIRST eligible slot at-or-after satisfaction"
(`docs/adr/0027-copper.md:220-226`). The even-slot predicate itself is
R0396's `AM_SLOT_CPU_ELIGIBLE` (ADR-0013 H-3's class).

A reader following the pointer is sent to a decision about the blitter's
status register for a claim about the Copper's bus discipline. Blocking
under R2, as above; the repair is two words.

**Fix (exact).** "`cop_tick`'s sequence (**ADR-0027 D3's even-slot
class and D4's WAIT semantics** — 'on satisfy: one WAKEUP slot claim',
F-CP1; ADR-0036 D8 adds only the BFD gate, which this scenario does not
exercise): …" — the rest of the sentence stands as written and is
correct.

### Conditions

#### C-1 — Scenario (xiii) does not state CLXCON, which is the operand its whole expectation depends on — and the script it cites rewrites CLXCON every clock

(xiii)'s expected record (`$0001` on every in-window clock) holds **only
while CLXCON = 0**: `den_collide`'s closed form yields `PF1_PF2` iff
`((clxcon >> ENBP_SHIFT) & clxcon & MVBP_MASK) == 0`
(`am_chipset.c:7348-7350`). `setup_idle` leaves CLXCON at its reset 0
(`:876`, convention C-CX4) — so the expectation is right — but **neither
the ADR (`:590-601`) nor the spec (`:207-222`) says so**, and the idiom
both cite, `script_clxidle`, does not merely read CLXDAT per clock: its
body **writes CLXCON at every clock**, walking the six ENBP bits against
the six MVBP bits (`test_denise_quiescence.c:1082-1097`). A Gate 3
implementer who copies the cited script — the natural reading of "the
`chip_clx` idiom, `:1082`" — produces a golden that does **not** match
the stated `$0001`/`$0000` record, and the mutation attributions that
rest on it lose their stated arithmetic.

**Fix.** In both documents: "**CLXCON is left at its reset value 0**
(`am_chipset_reset`, C-CX4), which is what makes the closed form write
`PF1_PF2` on every in-window period (F-OW3); (xiii) borrows **only**
`script_clxidle`'s per-clock `chip_clx(m)` read, **not** its CLXCON
walk."

*(For the record, and because it makes the golden's shape predictable:
the suite's MODE_REGISTER driver runs the script, then `elapse1`, then
samples — `test_denise_quiescence.c:1694-1706` — so the read clears the
previous clock's bit before the clock being sampled, and each recorded
`clxdat` belongs to exactly one colour clock. That is what my probe
reproduced.)*

#### C-2 — Obligation (12) still names (ix)–(xii): the invariants are not owed on the new witness scenario

ADR `:613-615`: "(12) obligation 2's invariants re-run on **(ix)–(xii)**
unchanged". Obligation (11) was moved to five goldens and twenty-nine
when (xiii) was added; obligation (12) was not. Obligation 2's per-flag
safety and liveness invariants are exactly what (xiii) exercises most
directly — it is the one new scenario in which both flags are asserted
to hold for a whole line, which is the premise of every mutation row now
attributed to it.

**Fix.** "(12) obligation 2's invariants re-run on **(ix)–(xiii)**
unchanged."

### Minor

- **m-1 — the ADR's own (xi) still carries the phrasing the spec was
  made to abandon.** ADR `:582-585`: "(xi) … the granularity witness
  (F-OW4): **the next period's unit carries the new colour** in both
  builds", against the spec's now-exact "the new COLOR00 is read by **the
  first of that clock's four periods**, hpos 2 of line `$61`". Under
  §11.1 the ADR outranks the spec, so the less exact sentence is the
  governing one. Align the ADR's clause to the spec's.
- **m-2 — the (ix) non-witness parenthetical names the wrong mechanism
  at hpos 224, and is pattern-dependent.** ADR `:635-638`: "on every
  open line of a DMA-fed display `den_pf_quiet` is 0 at both those
  clocks (the plane-1 landing clears it from hpos ≈ 62 and **the
  serializer drains past hpos 224**)". Measured (probe 2): at hpos 224
  `den_sr_left` is **0** — attempt 2's own probe printed the same
  (`sr_left=0 hist=3030f000`); what holds the flag at 0 there is the six
  **histories**, not the serializer. Measured further (probe 3): with an
  all-zero fetched pattern the flag oscillates back to 1 between fetches
  and **is 1 at hpos 224**, so the statement is true of (ix)'s fixed
  non-zero pattern rather than of "a DMA-fed display" in general. The
  conclusion is unaffected (both mutations are attributed to (xiii)
  anyway). Fix: "…the plane-1 landings keep it 0 from hpos ≈ 62 to the
  line's end — the serializer is reloaded every eight clocks and, once
  the last word has drained, the six histories still hold the fixed
  pattern's bits (measured)". The spec's own version (`:216-218`, "from
  hpos ≈ 62 to the line's end") is already accurate.
- **m-3 — spec (xiii) cites F-OW3 for a claim F-OW3 does not make.**
  `:220-222`: "(colour, code and presence cannot diverge under them —
  **F-OW3**)". F-OW3 is the collision finding; the colour/code/presence
  half is F-OW1 (step 4's else branch and the `den_pf_quiet` shortcut,
  `am_chipset.c:7737-7739`) and F-OW2 (`den_sprites`' quiet return). I
  graded this minor rather than blocking — unlike B-1/B-2 it is an
  internal pointer to an adjacent finding in the release's own register,
  and the ADR's parallel sentence states the reason inline before citing
  — but the fix is one token: cite **F-OW1/F-OW2** there.
- **m-4 — (xi)'s list order silently drops the guest's own line-`$60`
  pair.** Spec `:167-174` says "**two added** WAIT/MOVE pairs" and then
  enumerates "…the existing `$40`, `$50` pairs; then WAIT (line `$60`,
  hpos `$E2`) then MOVE COLOR00; then `$70` … `$F0`" — the busy guest's
  list contains a `$60`/hpos-0 pair (`busy.c:122-131`) that the
  enumeration neither keeps nor declares removed. Say which: "the
  guest's own line-`$60` pair is **replaced** by this one" (or "kept,
  immediately before it"). The landing derivation is unaffected either
  way.
- **m-5 — the release document's Gate plan and the ledger still count
  the pre-C-1 sweep.** Release document `:124-126` "Gate 0 … 55/746
  nodes dispositioned"; ledger `:906` "Gate 0: 55+18 nodes
  dispositioned". After C-1 the phrase sweep disposes **61**, and the
  two families together **79** (verified). Update both to "61 + 18 = 79
  nodes dispositioned".
- **m-6 — the state file's §1 header is one attempt behind.**
  `CUSTOM_CHIPSET_MILESTONE_STATE.md:25` still reads "Gate 2 in progress
  (**attempt 1 FAIL applied**)" while `:41-43`, sixteen lines below,
  correctly names both reviews as applied. Replace with "(attempts 1 and
  2 FAIL, both applied; attempt 3 narrow)".
- **m-7 — (xii)'s "`den_spr_quiet` = 0 for the line".** Spec `:205-206`.
  Precisely: 0 **from the arming write to the end of that line** — before
  the write the flag is 1 and the fast path fires on the line's earlier
  out-of-window clocks, correctly. Worth one clause, because the
  scenario's golden will show exactly that.
- **m-8 — "armed manually … as `setup_spridle` does, `:952`".** Spec
  `:191-192`. `setup_spridle` stages the scenario and writes no DMACON
  (which is the half the citation is doing work for); the manual arming
  itself is `script_sprarm`'s `arm_sprite(m, 4u, 200u, …)`
  (`test_denise_quiescence.c:976-980`). Cite the pair, or say "as
  scenario (iv) does (`setup_spridle` `:952` + `script_sprarm` `:976`)".

---

## What I verified and found correct

**Scenario (xiii), by measurement.** Probe 1 reproduced `setup_idle`'s
stage (`am_machine_init`, the parked Copper) plus DIWSTRT `$2C81` /
DIWSTOP `$2CC1`, then walked line 101 in the suite's own MODE_REGISTER
order (script read-clears, `elapse1`, sample): `den_pf_quiet` and
`den_spr_quiet` are **1 on every clock of the line**, CLXCON is 0, and
the per-clock `clxdat` record is `$0000` up to hpos 63, **`$0001` on
hpos 64 through 224**, `$0000` from hpos 225 — with no other non-zero
value anywhere on the line. That is precisely what the ADR and the spec
assert, and it makes all three re-attributed mutation rows sound: a
window-half mutation fires on every in-window clock and zeroes the whole
run; the `2·hpos+1` drop fires at hpos 64 alone; the `2·hpos` drop at
hpos 224 alone.

**Scenario (ix)'s non-witness, by measurement.** Probe 2 (the
`setup_dmawake` stage with the guest's BPL1MOD 0 and DMAEN|BPLEN|COPEN
from the start, plane data as the stage writes it) gives, on an open
line: `den_pf_quiet` = 1 only for hpos 10–62, **0 at hpos 63 onward**,
including at hpos 64 (`sr_left = 12`) and at hpos 224 (`sr_left = 0`).
Attempt 2's finding is confirmed independently.

**The boundary control (x), re-derived.** DIWSTRT `$3C70` → VSTART 60,
HSTART 112 (even); DIWSTOP `$1CB0` → V half `$1C` = 28 with bit 7 clear
so V8 = /V7 = 1 → VSTOP 284; HSTOP = `$B0` + 256 = 432, even, and
432 < 454 → an ~11-colour-clock right border. With both edges even, both
lores positions of every colour clock fall on the same side of the
window, so **neither position-drop mutation can change the predicate
anywhere on the line** — which is exactly what makes (x) the boundary
control, as the ADR now says.

**The mutation table's remaining rows.** The sprite-half row is sound
for (xii) (the mutated predicate fires on the border clocks where
`den_pf_quiet` = 1 and the presence bits are lost); the
`den_sprites`/`den_collide` move-out and duplicate-in rows are true of
the script (checks (10) and (12) assert one call site attributed to
`den_tick`, `check_denise_structure.sh:380-395`, `:415-428`); the
per-period-predicate row's "no golden fails" is true (it computes step
4's own test) and check (16)'s "assigned once, above the loop" does
catch it; and the F-OW9 "**not a mutation**" line is still the right
call.

**Check (16), re-derived against the script.** Four occurrences of
`[^a-zA-Z_]den_in_window\(` in `model_code` (definition + two predicate
calls + step 4) ✓; `p >= hstart && p < hstop` reduced to one occurrence,
inside the one-line helper body ✓; the `sed`-range and awk-attribution
idioms exist in the script exactly as the spec names them
(`check_denise_structure.sh:252`, `:303-308`, `:347`, `:387`, `:417-428`);
the expected attribution set `"den_in_window den_tick "` is what the
script's own pipeline will produce; and `grep -A4` covers §1.2's
five-line statement.

**Both Gate 0 sweeps, re-executed.** Phrase sweep 55 wrapped / 61 bare,
with the six extras named exactly; register sweep 37, with the nineteen
already-dispositioned names set-identical to 37 − 18; **79 swept nodes,
79 dispositioned in A-ii**, no "not read" disposition; the protocol's new
A-iv-quinquies item accurate and in the guide's style; A-iii's 746-node
datum reproduces (`ls ahrm_full/node*.html | wc -l` = 746).

**Priority order (§7.3), unchanged from attempt 2 and still right.**
Historical Fidelity first — the change is an equivalence proven before it
is measured, and this attempt's blockers are again *record* defects, not
fidelity ones. Architectural Correctness second — the single-site guards,
producers and layer boundaries survive; the one structural novelty is
pinned by a new check. Maintainability third — one spelling of the window
rule, moved rather than copied (ADR-0037 D8). Reproducibility fourth —
goldens from the unmodified engine in commit 1, reproduced in commit 2.
Performance fifth — the bound is measured, the projection labelled, and
Gate 4's figure recorded rather than made a criterion. Development
Convenience last, and nothing here was traded for it.

**Boundaries touched (§14.2, §14.3, §14.4, §15.6, §16.2, §16.3) —
unchanged from attempts 1 and 2 and re-confirmed in the narrow scope.**
Layer Responsibility: the edit lives entirely inside `den_tick`'s
per-period loop, the machine layer's Denise engine; no HAL, Platform
Output or bus surface is touched (ADR-0047 D3 owns the presentation
side). No Leakage: nothing new crosses a layer; the new helper is
file-static and called only from `den_tick`. HAL boundaries: untouched;
`sizeof(am_machine_t)` unchanged and asserted through the existing
`_Static_assert` in `src/hal/rpi4/main.c`. State Ownership: **no new CPU
or chipset state** — the predicate is a function-local `int`; the two
flags keep their single clearing sites (`den_load`, the SPRx write
case) and their single re-derivation sites. Component Isolation: no new
caller, no new cross-engine call, no new producer of colour, presence or
collision bits — the fast branch writes the constants the kept steps
already write. No Hidden Coupling: the engine order the derivation
relies on (`cop_tick` before `den_tick`) is ADR-0015 D4's, already in
force and now cited correctly in the spec.

**No new ADR — the conclusion stands, and this attempt gives it no
reason to move.** The architectural decision is ADR-0047 D2, ratified,
whose "Amends" clause defers only its transcription to R0439; the
correct instrument is the in-place amendment D3' plus the D5 addendum,
both marked as pending Gate 2 in the ADR's own header. R0439 introduces
no new state, no new component relationship, no new convention and no
new boundary crossing. **The count of new ADRs for this release is zero**
— to be recorded as such in `CUSTOM_CHIPSET_MILESTONE_STATE.md` at Gate
5, beside the one new structural check and the five new goldens.

**What would send this backward, and what would not.** Nothing here
returns to Gate 0's scope decision or to ADR-0047 D2. B-1 is one
sentence of the Gate 0 record; B-2 is one parenthetical of spec §2.1;
C-1 is one clause added to (xiii) in both documents; C-2 is one
character in obligation (12); the eight minors are one-line corrections
spread over the ADR, the spec, the release document and the state file.
The release's scope, exclusions, model policy and Gate plan stand as
written.

---

## Gate 2 recommendation

**Gate 2 cannot be recommended to Francesco for approval as the
artifacts stand**, because two statements in them are of the class his
own ADR-0047 ratification note R2 declared blocking wherever found. The
design is not in question: the equivalence, the shape, the predicate,
the witness scenarios and the mutation attributions are, after this
attempt's measurements, correct as written.

**Is a fourth blind review needed? No — with one condition.** The design
has now been traced twice with no divergence, and this attempt's
findings are confined to four sentences and four bookkeeping lines, none
of which changes what is computed, generated or checked. What is owed
instead is that the session applying B-1 and B-2 **verifies the two
repairs against their sources itself** — recomputing 2.367e9 ÷ 45.216e9
and ÷ 45.2e9 for B-1, and reading ADR-0027 D3/D4 and ADR-0036 D8 for
B-2 — and records that check in the Gate 2 note, rather than
transcribing the fix text above on this review's authority. That is
precisely the failure mode of this attempt's B-1: attempt 2's prescribed
fix was applied verbatim and carried a defect of its own.

*Recommendation for Francesco: **FAIL**, with the two blocking repairs,
two conditions and eight minors above applied and self-verified; then
Gate 2 may be carried to him for approval without a fourth blind review.
This review does not pass the Gate; approval is his.*


---

## Author's verification of the two blocking repairs (2026-09-06, the reviewer's condition for no fourth review)

Done against the sources, not by applying the prescribed text verbatim
— which is how attempt 2's C-6 repair carried this attempt's B-1:

- **B-1, recomputed.** `den:border` net cycles = 73.611 × 32,154,424 =
  2.3669e9. ÷ 45.216e9 (30.245 s × 1.495 GHz) = **5.2347%** → 5.23
  (`pmu_profile.md`); 2.367e9 ÷ 45.2e9 = **5.2367%** → 5.24 (ADR-0047's
  gap table, `:126`). The withdrawn "23.9% × 74" route gives **5.274%**.
  One measurement, divisor rounding. Written into F-OW6 as such, with the
  withdrawal stated; the `den:window` sentence aligned (no computation of
  the ADR's asserted).
- **B-2, read.** `docs/adr/0036-blitter.md:694` — "### D8 — Status and
  interrupts: BBUSY, BZERO, BLIT, the Copper's BFD" (the blitter's
  decision; its Copper content is the BFD gate only).
  `docs/adr/0027-copper.md` — "## Decisions" item 3 (`:129`) "Slot
  claiming — the EVEN class, the arbiter's second real …", item 4
  (`:155`) "Execution semantics — the sourced cycle shape", and the WAIT
  clause at `:220-226`: "On satisfy: one WAKEUP slot claim (F-CP1's 'one
  extra memory cycle to wake up' …); the wake-up claims the FIRST
  eligible slot at-or-after satisfaction". Spec §2.1 (xi) now cites
  ADR-0027 Decisions 3/4 with that quotation and names ADR-0036 D8 as
  the BFD gate only.

C-1, C-2 and m-1–m-8 applied, each checked against the cited line
(`setup_idle` leaves CLXCON at reset; `script_clxidle`'s per-clock CLXCON
walk at `:1082-1097`; `script_sprarm` at `:976`; the busy guest's `$60`
pair at `busy.c:122-131`; the sweep counts 61 / 37 / 79).
