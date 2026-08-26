# CUSTOM CHIPSET MILESTONE — Persistent State

**Read this file first.** It is the resumption point for the active
milestone, the way `CORRECTNESS_CAMPAIGN_STATE.md` was for the
campaign. Non-normative: where this file and the Manifest, the Roadmap
or an ADR disagree, **they win** (§11.1) — fix this file.

**OPENED 2026-08-26 by Francesco's explicit instruction** ("apriamo
la milestone Custom Chipset"), the Roadmap decision that R0397 had
prepared and reserved to him. The milestone reconstructs the complete
OCS chipset; the objective is historical machine behavior rather than
hardware imitation (Roadmap §9).

The standing autonomy grants apply. **The one inviolable exception,
with no exceptions of its own: Bare-Metal Target Validation on
physical Raspberry Pi 4 hardware is performed by Francesco alone.
Never attempt it, never simulate having done it, and stop and hand off
cleanly when a release reaches that step.**

---

## 1. Where the work stands

**Last frozen release: R0404** — the milestone's own Gate 0 research
(`releases/R0404_Custom_Chipset_Ground_Truth/docs/research_custom_chipset_ground_truth.md`),
which also resolved the campaign's deferred P1-f by absorbing its
questions.

**Next action: the CIA architecture design** — the architecture
document and its ADR (Proposed) for the 8520 pair, built on R0404's
findings F-CC7…F-CC12, then Gate 2 with the independent review
**before freeze** (the R0398 rule, in
`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`). This is genuinely new
architecture — Gate 2 escalation per the Gate Model Policy is
indicated, via the `gate-architecture-review` subagent.

### Component order (Roadmap v1.4, unchanged)

**CIA A → CIA B → Agnus → Copper → Paula → Blitter → Denise.**

Standing schedule marks: **the prefetch trigger sits before the
Blitter release** (Francesco's decision, 2026-08-26); **ADR-0008's
HAL-interface Gate 2 fires at Paula**, and the multi-core principle
(Exec Architecture v1.4 §25) is due for ratification no later than
that Gate; the **per-component performance cadence** (R0375 frozen
method, executed by Francesco alone) runs after each component.

### Already in hand

- **The fixed DMA slot grid** (R0395) — Figure 6-9 as checked data;
  Agnus builds the arbiter on it.
- **The bus trace instrument** (R0396) — how contention gets observed;
  point it at H-2/H-3 first.
- **Machine profiles** (R0394/ADR-0020, ratified) — PAL and NTSC both
  composable; Agnus asks the machine.
- **The interrupt entry** (ADR-0012) — autovector $18+level, already
  implemented and now primary-source-confirmed (R0404 F-CC2).
- **The Exec Architecture v1.4** with its two annexes — advisory
  inputs to the Platform Output ADR and the Denise Gate 2.

## 2. The live register (inherited from the campaign, updated at R0404)

The full register text lives in `CORRECTNESS_CAMPAIGN_STATE.md` §5.4
(now closed history); this table is the delta-adjusted index. **A
range is not an enumeration** — every live item is listed.

| item | state | this milestone's involvement |
|---|---|---|
| **H-1** (NTSC long-line phase) | open | Agnus beam counter work |
| **H-2** (intra-instruction bus placement) | open | bus-trace evidence; R0404 F-CC5 confirms no source shortcut exists |
| **H-3** (CPU slot phase / mis-phase wait) | open | first real DMA competitor (Blitter) stresses it |
| **H-6** (IACK duration + E phase) | **3/4 discharged at R0404** | residual: per-phase VPA duration table — interrupt-integration release |
| **H-7** (IPL sample point) | open | CIA/interrupt work re-reads Figure 5-11 |
| **H-8** (pre-fault clocks) | open | bus-trace evidence |
| **H-9** (CIA TOD wiring) | **limb 1 VERIFIED, limb 2 corrected at R0404** | residual: TICK's physical origin — A500 schematics |
| **H-M1/M3** (unmapped/device conventions) | open | windows claimed as components arrive |
| **H-M2** (no mirrors) | open; **CIA don't-care decode is the first documented partial decode (F-CC7)** | the CIA release decides whether to model the documented mirror |
| **H-M4** (CIA pages UNCONDITIONED) | **ground truth established at R0404** (E = 5 CCK) | the CIA release implements E-synchronized access and discharges it |
| **H-M5/M6** (ROM write / overlay width) | open | Historical Boot |
| **H-M7** (custom-reg ARBITRATED, has a failing observable) | open — **watch it**: Agnus work exercises the 3-CCK pin | Agnus |
| **H-M8** (disk slots, three lowest odd) | open convention | Paula disk work |
| **DS-1** (prefetch) | decided: implement **before the Blitter** | its own release + ADR + Gate 2 |
| **DS-2** (TAS lock) | open, **strengthened at R0404** (AHRM disowns TAS on Amiga) | the chipset arbiter quotes F-CC4 |
| **DS-3/DS-4** | prefetch class | discharge with DS-1 |
| **Debt 1** (exception priority arbiter) | open | the release where interrupts, trace and errors first coincide |
| **G-1…G-4** (R0402's register) | open | G-1 (16 over-decoded MOVE-to-CCR/SR opcodes) deserves an early slot |

Exception-list classes (X-C, X-M, X-P) unchanged — see the campaign
file.

## 3. Deferred/owed items carried forward

| item | owner | trigger |
|---|---|---|
| **L1-d** license decision | Francesco | a date or event he names |
| **L2-d** Kickstart acquisition path | Francesco | before Historical Boot opens |
| Roadmap **v1.4 approval** | Francesco | at his leisure — the proposal is complete |
| Exec-Architecture **principle ratification** | Francesco | no later than ADR-0008's Gate 2 at Paula |
| ~~P1-f~~ | — | **resolved at R0404** (absorbed as this milestone's Gate 0) |

## 4. Instruments and how to run them

Unchanged from the campaign: `cmake --build build --target verify`
(25,522 PASS / 124 suites at opening); the corpus sweep via
`tools/vecflat.py` + `build/am68k_vectors` (317,500 cases, 0 gaps);
MCL68 to `ALL_DONE`; the R0375 frozen method for target measurements
(**Francesco alone**). The campaign file §3 has the details and the
two corpus properties worth not rediscovering.

## 5. Release ledger (this milestone)

| release | content |
|---|---|
| **R0404** | Gate 0 research: H-M4 ground truth, H-6 3/4, H-9 1/2, Q1/Q2 as silences, the CIA dowry, P1-f resolved |
