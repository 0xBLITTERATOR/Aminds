<!-- R0412 Gate 2, re-attempt - verdict PASS WITH CONDITIONS. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. All three attempt-1 blockers verified repaired by execution (slot map against the frozen function; the three state-machine walks; the Copper timing behind CC-21 re-derived; the full steal table rebuilt from the live engine, 12/12). Eleven conditions C-16..C-26 - three pre-Gate-3 (CC-21's false equivalence; the gate-off semantics; the half-theft precision + flagship suite row), eight record repairs. Applied as the rev 3 condition pass. -->

I have completed the re-attempt. Every claim below was executed; the executions are shown.

---

# ADR-0028 — Gate 2 Architecture Review (attempt 2, revision 2)

*R0412 (Sprite DMA), Gate 2 re-attempt. Fresh context by design. Run on Opus 5 (this subagent's frontmatter default). Effort: read, not assumed — the user-level `~/.claude/settings.json` names `effortLevel: xhigh` and `model: claude-fable-5[1m]`; this repository's `.claude/settings.json` carries a `permissions` block and no model pin. The Machine Timing design-phase override is CLOSED (`CLAUDE.md`); the active milestone is Custom Chipset, so the Gate Model Policy's ordinary rule-13 escalation governs and Opus is correct for this Gate. No fallback observed. Review only — **no repository file was modified**. Sources: the 745-node AHRM cache, the repository's own frozen code driven through its public API, and arithmetic re-executed rather than read. This is a recommendation for Francesco's approval, not a completed gate-pass.*

## Verdict

**PASS WITH CONDITIONS.**

All three attempt-1 blockers are genuinely repaired, and I verified each by execution rather than by reading the revision's own account of itself. F-1's closed form now reproduces the frozen grid exactly against the real `am_chipset_slot_class`. F-2's three failure cases each walk cleanly through the rev-2 machine, and the machine has acquired a property rev 1 lacked: it is **stateless within a line** (every decision re-derives from vpos and slot position, so no hidden per-line sub-state exists to desynchronise) and **bounded per field** (CC-21 caps every pathological trajectory at one field). Those two properties, not the individual case fixes, are why F-2 is closed rather than patched. F-3's restart is numbered, carries its trigger and its rejected rival, and the node02D2 demonstration holds under R0411's actual `cop_tick` arithmetic, which I re-derived. The full steal table is correct in all twelve rows, both modes, both DDFSTRT values, BPU 1-6 — I re-derived it independently by driving the real bitplane engine, and every cell matches.

Eleven conditions follow, numbered C-16…C-26 continuing attempt 1's sequence. Three of them (C-16, C-17, C-18) are specification gaps that would otherwise become **silent Gate 3 decisions**, and under the Manifest's authority order (§11.1) that is the one thing a Gate 2 must not let through; they should land before Gate 3 opens. The remaining eight are record and precision repairs due with the same revision. None requires redesign, and none reopens a rev-2 decision.

---

## 1. What is genuinely new (Gate 2's own statement, restated at rev 2)

1. **The first FIXED-grid DMA client.** R0395 froze the sixteen odd positions of `$18-$37` as `AM_SLOT_CLASS_SPRITE` data; nothing has ever consumed them. Bitplane DMA (R0410) is conditional and window-derived; the Copper (R0411) rides the even class. This is the first engine whose slots the grid itself names. Verified: `am_chipset_slot_class` returns SPRITE for exactly those sixteen positions and nothing else.
2. **The first replicated per-channel state machine driven by beam comparison** — 8 × 7 fields, three states, all transitions bound to beam position and slot position. Nothing in the project has this shape; the Copper's is one machine, the bitplane engine's is a window predicate.
3. **The first per-field state restart that is a convention rather than a hardware event.** R0411's frame reload is anchored on COP1LC's own sourced behaviour; CC-21 is anchored on the AHRM's *silence*, chosen so the manual's own listing works. That is new, and rev 2 is right to number it.
4. **Narrower than rev 1 or attempt 1 framed it:** the intra-Agnus precedence is *not* new. `cop_tick` already reads `bpl_claimed` in the same colour clock (R0411, verified at `src/machine/am_chipset.c` — the slot rule tests `chipset->bpl_claimed != 0u`). What R0412 adds is a *second* reader of that scalar, which makes the tick ordering doubly load-bearing. The ADR does not overclaim here; it states the ordering as a constraint, which is the correct response either way.
5. **Not new:** the 48 registers (R0411's decode table plus rows — 40 existing selects, growing to 87, inside `uint8_t`, no new class), the composing pointer pair, W-only reads, the NULL-storage bench posture, one write path with side effects.

---

## 2. The three blockers, verified repaired

### F-1 — the slot map. **REPAIRED, verified against the frozen function itself.**

I compiled a harness against `build/libaminds_machine.a` and asked the real `am_chipset_slot_class` which positions it calls SPRITE, then compared the rev-2 closed form:

```
frozen SPRITE positions (16): $19 $1B $1D $1F $21 $23 $25 $27 $29 $2B $2D $2F $31 $33 $35 $37
rev2 $19+4n/$1B+4n     (16): $19 $1B $1D $1F $21 $23 $25 $27 $29 $2B $2D $2F $31 $33 $35 $37
SET EQUAL: YES    IN ORDER (sprite0 lowest .. sprite7 highest): YES
any even sprite slot: no ; any CPU-eligible sprite slot: no
```

One spelling in both documents (`docs/adr/0028-sprite-dma.md:52`, `sprite_dma_design.md:33`) and in the release document. The `$19+8n` form survives **nowhere** outside the archived attempt-1 report, where it belongs as history — grep across all `.md` returns only that file. The suite assertion demanded by the repair is specified (design §3 and group 2), which closes the loop that let a formula disagree with the grid silently. Decision 4's "sprites deny nobody" is re-verified structurally by the same run: no sprite slot is even, and `am_chipset_slot_is_cpu_eligible` returns 0 for all sixteen.

### F-2 — the state machine. **REPAIRED.** I walked all three cases by hand against the rev-2 (line, slot, action) sequences.

**(a) Zero-height (VSTOP == VSTART).** Line L, slot A: WAIT_VSTART matches → ACTIVE → ACTIVE's slot-A action runs this line → `vpos == VSTOP` is true → slot A fetch → POS, slot B fetch → CTL → WAIT_VSTART. The pair is consumed **on the matching line**, and both documents now say exactly that (`0028:83-89`, `design:57-60`); rev 1's "next line" survives only inside its own retraction. This is also the reading node00C8 supports — *"If the count of VSTOP - VSTART equals zero, no sprite output occurs. The next data word pair will be fetched, but it will not be stored into the sprite data registers"* (verbatim, verified) — and it cannot exceed node00C4's two-words-per-line budget, because only one pair fits between slot A and slot B. Where the *next* control pair carries a VSTART at or below L, node00BD's own sentence ends the reuse and the disclosed edge covers the equality case.

**(b) The null sprite (VSTART = VSTOP = 0, node02D2's one all-zero longword).** Under CC-21 there is no fetch on line 0; the control pair loads at line 1 from the Copper-refreshed pointer; VSTART = 0 is then below every later evaluation point, and slot-A evaluation means there *is* no evaluation point before line 2. Quiet for the whole field, two fetches per field per parked channel. The rev-1 defect — a channel streaming two data words per line all field through the manual's own recommended posture — is gone, and it is gone by node00BD's own mechanism rather than by a special case. The ADR's phrase "safe twice over" is accurate: either half alone would suffice.

**(c) A persistently denied slot B.** This is the case I judge most carefully, because it is the release's flagship and because rev 2's fix is structural. Under CC-20 rev 2 the channel at its VSTOP line takes the control branch at slot A and leaves ACTIVE when slot B's *position* passes, whether or not slot B fetched. In the **fully** denied case (lores `$18` BPU ≥ 4) nothing is fetched, POS/CTL are unchanged, VSTART is below the beam, and the channel is quiet for the rest of the field — it terminates, exactly as the design asserts. In the **half** denied case — which is the flagship, `$37` only — the channel also always leaves ACTIVE, but its new POS came from a sheared stream, so it may re-arm later in the same field with a stale VSTOP. That trajectory is bounded: CC-21 restarts every channel at the next field boundary, and sprite DMA reads chip RAM and writes only registers, so no runaway can corrupt memory or deny any other participant. The rev-1 failure (a channel that *never reaches* its VSTOP transition and walks to the frame wrap) is genuinely closed. The residual is a wording and coverage matter, not a design one — see **C-18**.

**The worked spaceship, checked against the source rather than the record.** node00BD's own structure, read verbatim: `$6D60,$7200` + five descriptor pairs + `$0000,$0000` = 14 words. VSTART `$6D` = 109, VSTOP `$72` = 114, height 5. Under rev 2: control at line 1; WAIT matches at line 109 slot A; data at lines 109-113 (five pairs, 10 words); line 114 takes the VSTOP branch and loads the terminator into POS/CTL; VSTART 0 ends the field. **2 + 10 + 2 = 14, exact.** The design's group-3 assertion "DATA/DATB receive the pairs low-then-high" is likewise sourced, not assumed: node00B9's Table 4-1 prints N+2 as *"Color descriptor low word"* and N+3 as *"Color descriptor high word"*, and node00BC's binary rendering of the spaceship's first line reproduces `$0990` (low) and `$07E0` (high) exactly.

**The disclosed edge** (a VSTART equal to the control-fetch line cannot match) is present in both documents and correctly generalised — it covers both CC-21's line-1 fetch and any in-field reuse fetch, not just the frame case.

### F-3 — the field restart. **REPAIRED**, with one wording defect (C-16).

CC-21 is numbered, its trigger is stated as the AHRM's own silence, its rejected rival (restart at (0,0)) is recorded with the reason, and the demonstration is executable. I re-derived the timing claim rather than accepting it. `cop_tick` reloads COP1LC at `hpos == 0 && vpos == 0` as an internal transfer that does not consume the slot; the slot rule is `AM_SLOT_CPU_ELIGIBLE(hpos) && !bpl_claimed`; each fetch claims one even slot, so a MOVE completes at hpos `4k-2`. node02D2's list, read verbatim from the cache, is **2 bitplane-pointer MOVEs + 16 sprite-pointer MOVEs = 18**, with no WAIT before them; on line 0 the vertical gate is shut (DIWSTRT `$2C81` → VSTART 44, and `bpl_vertical_open` is the gate), so no bitplane cell competes, and the Copper cannot lose a slot to the CPU. The 18th MOVE's IR2 therefore lands at hpos 70 = **`$46`**, comfortably before line 1's first sprite slot `$19`. All eight channels control-fetch from fresh pointers. The rejected rival's five-of-eight stale-pointer table is a consequence of the same arithmetic and is correctly attributed to the reviewer rather than to a source.

---

## 3. The full steal table — re-derived independently, twelve rows, all correct

I did not check the table against the record's derivation; I built a machine, configured DDF/BPLCON0/DMACON through `am_chipset_custom_write`, scanned a whole line through `am_bus_elapse`, and read `am_chipset_bitplane_claims` at every hpos, for both modes × `$30`/`$18` × BPU 1-6. Every published row matches:

| row | design says | executed |
|---|---|---|
| lores `$30` BPU 1 | `$37` → 7 slot B | `$37` ✓ |
| lores `$30` BPU 2 | +`$33` → +6 slot B | `$33 $37` ✓ |
| lores `$30` BPU 3 | +`$35` → 7 fully | `$33 $35 $37` ✓ |
| lores `$30` BPU 4 | +`$31` → 6 fully; 5/6 add even only | `$31 $33 $35 $37`; BPU 5 adds `$36`, BPU 6 adds `$32 $36` — even ✓ |
| lores `$18` BPU 1 | `$1F,$27,$2F,$37` → 1,3,5,7 slot B | exact ✓ |
| lores `$18` BPU 2 | +`$1B,$23,$2B,$33` → all eight lose B | exact ✓ |
| lores `$18` BPU 3 | +`$1D,$25,$2D,$35` → 1,3,5,7 fully | exact ✓ |
| lores `$18` BPU 4 | +`$19,$21,$29,$31` → whole region | all sixteen ✓ |
| hires `$30` BPU 1 | `$33,$37` → 6,7 slot B | exact ✓ |
| hires `$30` BPU ≥2 | +`$31,$35` → 6,7 fully | identical for BPU 2-6 ✓ |
| hires `$18` BPU 1 | every `4k+$1B` → all eight lose B | `$1B $1F $23 $27 $2B $2F $33 $37` ✓ |
| hires `$18` BPU ≥2 | every odd cell → whole region | all sixteen, BPU 2-6 ✓ |

The rev-1 error C-10 named ("DDFSTRT `$18`: the whole region contested") is corrected, and the corrected claim is exactly right: at `$18` lores BPU 1 only the four second slots fall. ADR D5's cell attribution is also exact — with `k_bpl_cell_plane_lores = {0,4,6,2,0,3,5,1}` anchored at `$30`, cells 1/3/5/7 are planes 4/2/3/1, i.e. `$31`=P4, `$33`=P2, `$35`=P3, `$37`=P1, and BPU 1 therefore hits `$37` alone at every depth — node0089's sentence true unqualified, as claimed. The clamp corollary holds: `AM_CHIPSET_DDF_MIN` is `$18`, the sprite region's own start, so refresh/disk/audio are structurally unreachable.

---

## 4. The five record repairs (C-1…C-5), each re-executed

- **C-1 — node0088.** Re-dispositioned USED and joined to F-SP12's convergent set. The quote is verbatim: *"NOTE: Fetching an extra word for scrolling will disable some sprites."* Repair landed. One wording nuance survives — see **C-26**.
- **C-2 — the containment claim.** Replaced by an executed diff, and I re-executed it: the union of the register-name and "attach" sweeps falls outside the sprite-110 in exactly fourteen nodes — `node0070 node0071 node0083 node0084 node0285` (register names) and `node0006 node00D7 node00E7 node00F2 node01AB node0211 node0227 node022F node024A` ("attach"). The record's list is exact, node for node. A minor reproducibility gap remains in the per-family *counts* — see **C-23**.
- **C-3 — the USED count.** The sweep still returns exactly 110 (`grep -lai sprite` over 745 nodes); the disposition table has exactly 110 rows, and `comm` against the sweep shows zero missing and zero extra. But the count is now wrong in the other direction: **48 USED + 62 CONSULTED**, while the record's closing line still says "the 47 USED nodes". C-1's own repair moved the number. See **C-19**.
- **C-4 — SRC-3.** Stated accurately, and I read all three nodes verbatim. node003F prints *"06-04 X Not used"* and jumps straight to bit 02 — **no row for bit 3 exists**. node00BB prints *"Bits 6-3 Unused (make zero)"*; node00CE prints *"Bits 6-3 are reserved for future use (make zero)"*. The disagreement is real, correctly attributed, correctly declared non-behavioural (the raw word is stored), and given a trigger. This is the SRC-2 precedent applied properly.
- **C-5 — F-SP14.** The search is shown and the node is real: I read node0171 in full. It concerns the ROM overlay, the ID word, and the RESET instruction; it never says "sprite" (`grep -ci sprite` = 0) and is silent on custom-register reset state. The adjacent statements A-v requires are both verbatim: node00C2's *"An uninitialized sprite could cause spurious sprite video to appear"* and node0022's *"(reset on power up)"*. Folding the sprite registers under CC-13's already-decided reasoning is the right disposition.

**Protocol checklists, re-run:** A-i PASS (110, unfiltered). A-ii PASS (110 rows, 110 unique, zero drift, no "not read"; node0088's disposition now correct). A-iii PASS on substance, minor gap at C-23. A-iv PASS (vacuous). A-v now PASS (was the attempt-1 FAIL). B-i PASS. B-ii PASS. B-iii PASS on substance — no counting is used, and the record says so explicitly — with the wording nuance at C-26. B-iv PASS.

---

## 5. C-6…C-15, each located and checked

| condition | landed | verified how |
|---|---|---|
| C-6 ten memcmps | ADR Consequences | `grep -rln machine_state_equal tests/` returns exactly **10** files |
| C-7 casualty prediction | ADR Consequences + design group 9 | three DMACON sites confirmed by parse: **line 691 `$FFFF`, 748 `$83FF`, 764 `$FFFF`**, and they are the only SET+DMAEN+SPREN writes in the file. One inaccuracy — see **C-21** |
| C-8 ordering as a decision | ADR D2 preamble + design §4 heading | both halves stated (`bpl_tick` before `spr_tick` mandatory; `cop_tick` free). Manifest §16.4 is indeed *Component Communication Model*, whose closing line is "The architecture must avoid relying on accidental execution ordering" — the citation is correct |
| C-9 evaluation point and cost | ADR D2, design §4 | point chosen and stated; "each CCK, free" retracted. Cost not quantified — **C-25** |
| C-10 full steal table | design §6 group 7 | re-derived, §3 above |
| C-11 SRC-1 closes, I-9 inherits | ADR D5, design §7 | both stated; I-9 is unused elsewhere in the register (I-6/I-7/I-8 exist), CC-19/20/21 and SRC-3 likewise free of collisions |
| C-12 stored-not-consumed rows | ADR Consequences | `spr_armed` and HSTART named with the LACE/I-6 shape; F-SP11 deferrals name owning releases |
| C-13 chip-column rule | ADR Consequences | stated once, with node00CF's sentence as its anchor and §15.6 ownership plain |
| C-14 48 explicit rows | ADR Consequences | argued. The "table" is in fact a `switch` on offset, so "explicit rows are the table's own idiom" is literally true |
| C-15 trace gap | ADR Consequences | deferred to the blitter release with node012B's open-slot rule as the reason |

One supporting observation on C-7 that strengthens the ADR's own framing: the casualty is structurally bounded, because sprite DMA **reads** chip RAM and writes only registers. There is no path by which an armed channel on pointer 0 can alter memory contents or deny any other participant. "State churn, not a hang" is if anything conservative.

---

## 6. Coherence sweep — clean

I grepped the three targets plus the release document and the milestone state file for every rev-1 formulation: `$19+8`, "each CCK, free" in a WAIT context, "next line's pair", "stall" as state-freeze, "no state change", "whole region contested" at `$18`, "38 USED", "contained in". **Every surviving occurrence is inside an explicit retraction** ("rev 1's *next line* wording … is retracted"; "rev 1's stall … rejected at rev 2"; "the rev-1 *each CCK, free* was neither"), which is the correct treatment — the R0411 lesson was silent survivals, not visible retractions. The two "whole region" hits are the new, correct ones (lores `$18` BPU 4 and hires `$18` BPU ≥ 2), which my execution confirms. No rev-1 text contradicts a rev-2 decision anywhere.

---

## 7. Findings of this attempt (C-16 … C-26)

### C-16 — CC-21's parenthetical claims an equivalence that is false in reachable cases. **Condition, highest weight; must land before Gate 3.**

ADR D2 and design §4 both read: *"every channel `spr_state := FETCH_CONTROL` at the **vpos 0→1 boundary** (equivalently: no sprite engine fetch on line 0)"*.

The two clauses are not equivalent. A channel that is ACTIVE when the field ends *will* fetch on line 0 under the first clause: at slot A it evaluates `vpos == VSTOP`, and either takes the data branch (two data words on line 0) or, if VSTOP happens to be 0, takes the control branch and consumes a pair before the boundary then consumes another on line 1. Both antecedents are reachable by ordinary register writes: VSTOP is nine bits (0-511) while PAL has 312 lines, so any VSTOP ≥ 312 leaves the channel ACTIVE across the wrap, and VSTOP < VSTART does the same. This is not exotic — it is what a sprite programmed to run past the bottom of the display does.

The consequence is small in magnitude and large in kind: an implementer at Gate 3 will implement the *rule* and the *parenthetical* will then be false of the model, which is the two-spellings defect this project keeps catching, arriving inside the very convention that was written to repair F-3.

**Repair (one word plus one clause).** Decide whether CC-21 is one rule or two, and say so. Either: "…at the vpos 0→1 boundary, **and** the engine performs no fetch on line 0 regardless of state" (two clauses, the safer and, I think, the intended reading — it makes line 0 unconditionally the software's, which is what the demonstration relies on); or delete the parenthetical and state explicitly that a channel still ACTIVE at the wrap fetches normally on line 0 before being reset. Name the reachable case that distinguishes them, so the choice is visible as a choice.

### C-17 — the enable gate's evaluation point and its effect on sequencing are unspecified. **Condition; must land before Gate 3.**

Both documents state the gate (`DMAEN|SPREN` both set, F-SP6) and neither says when it is evaluated or what a mid-line transition does. CC-20 rev 2 carefully specifies **denial** (no fetch, no advance, sequencing proceeds) but says nothing about **gate-off**, and the two are different mechanisms with different natural answers: `bpl_tick`'s own gate is evaluated per slot and "a mid-line disable stops the next cycle and takes nothing back", while design group 5's "enable mid-frame picks up at the state machine's current state" hints at a frozen state. A channel whose SPREN is cleared between slot A and slot B is reachable in this very repository — `test_agnus_skeleton.c:713` clears DMACON mid-line — and the two readings differ observably (whether the FETCH_CONTROL → WAIT_VSTART transition happens that line, and hence whether the following line re-fetches POS from an unadvanced pointer).

**Repair.** One clause in CC-20 rev 2: the gate is evaluated at each slot, and with the gate shut the engine does nothing at all — no fetch, no advance, **no positional sequencing** (state frozen) — which is distinct from denial and matches `bpl_tick`'s precedent. Or choose the other reading. Either is defensible; silence is not.

### C-18 — "termination and reuse still work under theft" is stronger than the mechanism supports for slot-B-only theft, and the suite does not assert the flagship case. **Condition; must land before Gate 3.**

ADR D2 says theft leaves termination and reuse working; design group 7 asserts *"a **fully-denied** channel still TERMINATES at its VSTOP line (… the CC-20 rev 2 assertion F-2(c) demanded)"*. But F-2(c)'s own scenario is the **half**-denied one — lores DDFSTRT `$30` BPU 1 denies `$37` and nothing else, as my execution confirms — and in that case what rev 2 guarantees is that the channel always *reaches its VSTOP transition and leaves ACTIVE*, not that it stays quiet: the control pair it loads is sheared by one word, so it may re-arm later in the same field with a stale VSTOP. That is bounded (CC-21 caps it at one field; sprites deny nobody; no memory is written) and it is a defensible rendering of "this will disable sprite 7" — but it is the derivation's own consequence and the artifact states the weaker case instead.

**Repair.** (a) Precision: "every channel always reaches its VSTOP transition and leaves ACTIVE under theft; where only one slot of the pair is stolen the control pair it then loads is shifted by one word, so its subsequent behaviour follows the sheared data and is bounded by CC-21's field restart." (b) Coverage: add the `$37`-only assertion to group 7 — the release's own flagship — alongside the fully-denied one, asserting the leave-ACTIVE transition and the pointer/DATB shear explicitly. As written, the suite could pass green while the case that produced the blocker is never exercised.

### C-19 — the USED count is off by one again. **Condition (record).**
`research_sprite_dma_ground_truth.md:145` says *"the 47 USED nodes were read in full"*; the table now holds **48 USED and 62 CONSULTED** (executed by parsing the rows). C-1's promotion of node0088 moved the number and the sentence did not follow. Repair: 48/62.

### C-20 — the ADR's ground-truth line is stale. **Condition (record).**
`0028-sprite-dma.md:20` cites *"F-SP1…F-SP13"*; the record now ends at F-SP14, added by C-5's own repair, and the design correctly says F-SP1…F-SP14. Repair: one character.

### C-21 — one of the three casualty sites cannot arm anything. **Condition (record).**
The ADR describes all three DMACON sites as writes "that will arm eight channels on pointer 0". Line 764 is the **bench** write (`am_memory_write16(&bench, …)`, no chipset attached), and the test's own assertion says so: *"a bench DMACON write is swallowed by the same placeholder"*. Attempt 1 marked it "(bench)"; rev 2 dropped the qualifier. Repair: restore it, so Gate 3's sweep does not go looking for churn that cannot occur.

### C-22 — two precision slips in the F-3 demonstration. **Condition (record).**
(i) The exact figure is **hpos `$46`** (the 18th MOVE's IR2 at `4k-2` = 70), not "≈ `$48`". The direction is conservative and harmless, but the demonstration's whole value is that it is checkable arithmetic, so it should carry the checkable number. (ii) node02D2's list is described as "no-WAIT"; it in fact ends with `DC.W $FFFF,$FFFE`, the end-of-list WAIT. The substantive claim — nothing delays the eighteen MOVEs — is correct; say "no WAIT **before** the pointer MOVEs".

### C-23 — the register-name family counts are not reproducible as stated. **Condition (record), low weight.**
The record gives SPRxPOS-family 13 and SPRxPT-family 10; the obvious patterns give me 14 and 11 (`SPR.{0,2}POS`, `SPR.{0,2}PT`), while CTL 14, DATA 8, DATB 8, SPREN 3, VSTART 15, VSTOP 12, HSTART 14 and attach 26 all reproduce exactly. The load-bearing claim — the fourteen nodes outside the 110 — reproduces node for node, so nothing substantive turns on it; but A-iii's whole point is that a completeness claim is *shown*. Repair: state the exact patterns used, or align the two counts.

### C-24 — CC-19 has no trigger, and the freeze rows need owners. **Condition (freeze).**
CC-21's trigger is stated, CC-20 rev 2's is stated (Alternative B), SRC-3's and I-9's are in the record. **CC-19 has none.** Every disclosed convention in this repository carries an owner and a concrete reopening trigger in the live register — the standing rule, and the register's own format. Repair: give CC-19 the CC-17 shape ("trigger: hardware evidence; owner: the milestone release flow"), and confirm at freeze that all five rows (CC-19, CC-20 rev 2, CC-21, SRC-3, I-9-inheriting-SRC-1) land in `CUSTOM_CHIPSET_MILESTONE_STATE.md` with both fields.

### C-25 — C-9's cost half is still unstated. **Condition, low weight.**
The chosen evaluation point is stated and the false "free" is retracted, which was the substance. The number is still absent: it is 8 comparisons per line rather than 8 per colour clock — a factor of 227. One clause, and §7.2 is satisfied rather than nearly satisfied.

### C-26 — node0088 is promoted a little too far. **Condition, low weight, but on the protocol's own founding defect.**
F-SP12 now says that with node0088 as a third voice, "parameterized by BPU, **none of the three is an abstention any more**", and two sentences later still says "the **two** primary statements resolve WHAT". node0088's *"some sprites"* remains, precisely, compatible with either answer to *which* sprites — it corroborates the shape of the law (a scrolling fetch disables sprites at all) without discriminating. The record does not actually *use* it as a vote — "no counting was used" is stated, and the derivation plus node0089 carry the resolution — so this is wording, not reasoning. But B1's founding defect was upgrading abstentions, and this record is the protocol's first live test. Repair: "node0088 corroborates the law's shape; it does not discriminate which sprites, and is not counted", and reconcile "third voice" with "the two primary statements".

**Carried observation (not a condition, outside these artifacts):** `CUSTOM_CHIPSET_MILESTONE_STATE.md:152` still calls the sprites "component order position 4" while its own enumeration at line 188 (CIA A → CIA B → Agnus → Copper → Paula → Blitter → Denise) puts Paula at 4. Attempt 1 raised it; it is cosmetic and belongs to whichever release next touches that file.

---

## 8. Priority order (§7.3) and boundaries

**Historical Fidelity (1).** Rev 2 is fidelity-improved in the places that matter, and improved *by* the sources rather than around them: node00BD's own reuse sentence is now the termination mechanism instead of a special case; node00C8's comparisons are read as beam comparisons, which is what they are; the null-sprite idiom node00C2 *requires* now works; node02D2's listing runs. The one place fidelity is chosen rather than found (the restart line) is labelled a convention with its trigger. C-16 and C-18 are fidelity-adjacent precision, not fidelity errors.

**Architectural Correctness (2).** All boundaries hold, and I checked each rather than inheriting the check. **§14.2 Layer Responsibility:** the register map stays chipset-owned in the one decode switch; memory keeps window and byte lanes; the 48 new selects need no router edit and no new class (40 → 88 selects, inside `uint8_t`). **§14.3 No Leakage / §14.4 HAL:** untouched; no platform surface, ADR-0008's HAL Gate still fires at Paula. **§15.6 State Ownership:** one owner stated explicitly — the chipset owns all 56 fields, Denise will be a reader. **§16.2 Component Isolation:** the engine is independently testable and fully observable through the struct; `am_chipset.c` is 1799 lines today and the ADR's "passes 2100" is honest, with the split correctly deferred as not-this-release. **§16.3 No Hidden Coupling:** the one cross-engine dependency is an explicitly named scalar with its ordering constraint now written down. **§16.4 Component Communication:** satisfied by C-8's landing — and C-16/C-17 are exactly this section's concern, which is why they are conditions rather than nits. **§18.3 Arbitration:** verified structurally — no sprite slot is CPU- or Copper-eligible, so no arbiter change is possible, not merely none intended.

**Maintainability (3).** One spelling of the slot map, one write path for three writers, one decode table, one steal derivation. C-14's argument for explicit rows is sound given the table is a switch.

**Reproducibility (4).** Ten whole-struct memcmps cover the 56 new fields for free; `am_chipset_init`'s memset keeps padding zero; no new nondeterminism. CC-21 additionally makes the engine's per-field state independent of the previous field's pathology, which is a reproducibility gain worth noticing.

**Performance (5).** Improved against rev 1 by a factor of 227 (C-9's repair), correctly ranked fifth. C-25 is the last clause owed.

**Development Convenience (6).** Not decisive anywhere, including in Alternative C's rejection.

**§17.6** classification table present, honest, updated for CC-20 rev 2 and CC-21. **Milestone scope:** in scope — Roadmap §9's Custom Chipset milestone names Agnus, and sprite DMA is Agnus-side fetch machinery continuing R0410/R0411; Roadmap §10's one-concept-per-release rule is respected.

---

## 9. Does this need an ADR? (§7.5) — yes, and it exists

ADR-0028 remains the right vehicle: new machine state (56 fields), a new engine, a new convention class (CC-19/20/21), and the first consumer of a frozen grid region. "No new ADR" was never available, and no *additional* ADR is owed — the conditions above are revisions to ADR-0028 rev 2 and to the design, not new decisions with their own alternatives. Rev 3 should be bounded to: CC-21's second clause (C-16), CC-20 rev 2's gate clause (C-17), the theft-precision sentence and its suite row (C-18), and the eight record repairs. Decisions 1, 3, 4, 5, the Alternatives, and the Consequences block survive intact.

## 10. Does this send the release backward?

**No.** Unlike attempt 1, nothing here requires a Gate 1 re-decision: C-16 and C-17 are gaps to *fill* in an otherwise coherent specification, and C-18 is precision plus one test row. Gate 0's record is now in good order (A-v repaired, the containment claim shown, the dispositions correct); C-19/C-23/C-26 are corrections inside a record that passes its own protocol. Gate 0's scope cut — Agnus-side only, Denise deferred with a named list — remains right and I would not move it.

## 11. Process notes

- **Gate 3 model:** Opus per rule 13, as the ADR states. I see no reason to escalate further; the design phase's hard parts are decided, and what remains is mechanical against a specification that will be complete once C-16…C-18 land. Recording that judgement explicitly, per rule 14 and the scope-boundary rule in `CLAUDE.md`.
- **Still owed before Francesco approves:** the independent, structured second review of ADR-0028, run blind and archived in the release's `docs/` (his standing requirement, R0398 precedent). This report is the Gate 2 review and does not substitute for it.
- **Authority:** I may propose and analyse only. **PASS WITH CONDITIONS is a recommendation for Francesco's approval, not a completed gate-pass.**

---

**Archive this report at** `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/gate2_review_attempt2.md`.

---

## What this means for you, in four lines

- **Verdict: PASS WITH CONDITIONS.** All three attempt-1 blockers are really fixed — I re-executed the slot map against the frozen grid, walked all three state-machine cases, re-derived the Copper timing behind CC-21, and rebuilt the entire steal table from the live engine (12/12 rows correct).
- **Three conditions must land before Gate 3 opens:** C-16 (CC-21 says "equivalently" where it means "and" — false for a sprite still ACTIVE at the field wrap), C-17 (what a mid-line SPREN clear does is unspecified), C-18 (the "termination under theft" claim overstates the half-denied case, which is this release's own flagship, and the suite asserts only the fully-denied one).
- **Eight smaller record repairs** (C-19…C-26), the notable one being that the USED count is 48, not 47 — C-1's own repair moved it.
- **Your decision:** approve rev 3 with those eleven conditions and let Gate 3 start, after the independent blind second review of ADR-0028 you require is run and archived.

Key paths: `/home/francesco/projects/Aminds/docs/adr/0028-sprite-dma.md`, `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/sprite_dma_design.md`, `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/research_sprite_dma_ground_truth.md`, `/home/francesco/projects/Aminds/releases/R0412_Sprite_DMA/docs/gate2_review_attempt1.md`, `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/tests/machine/test_agnus_skeleton.c`, `/home/francesco/projects/Aminds/docs/guides/GATE0_RESEARCH_PROTOCOL.md`, `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`.