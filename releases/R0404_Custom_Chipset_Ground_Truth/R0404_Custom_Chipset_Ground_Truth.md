# R0404 — Custom Chipset Ground Truth

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none (a
research release decides nothing; the shape is R0325's and R0354's own
milestone-opening precedent, and R0371/R0383's empty-`src/`-diff
precedent).

**This release opens the Custom Chipset milestone**, on Francesco's
instruction of 2026-08-26. The milestone's persistent state file is
`CUSTOM_CHIPSET_MILESTONE_STATE.md`, now the active state file named
by `CLAUDE.md` item 1.

## 1. P1-f — the trigger fired, and this release is its resolution

The Roadmap-campaign item P1-f (a source-consultation release for H-6,
Q1 and Q2) was **DEFERRED, owner Francesco, trigger "before the Custom
Chipset milestone opens."** Opening the milestone fired the trigger.

The resolution: **the milestone's own Gate 0 research absorbs it** —
which is what the recommendation argued for, and what the project's
own precedent prescribes anyway: Machine Timing opened with R0325's
research record and Memory System with R0354's, so the Custom Chipset
milestone opening with its own ground-truth research is not an extra
release, it is the established shape. H-6's questions were consulted
here rather than on the CIA release, which unloads the densest release
of the opening group — exactly P1-f's stated point.

## 2. What the research established

The full record, with verbatim quotations and per-node citations, is
`docs/research_custom_chipset_ground_truth.md`. The headlines:

- **H-M4's ground truth: the CIA φ2 clock IS the 68000 E clock, at
  1/10 the CPU clock — exactly 5 CCK per E period**, fully derivable
  from Master Machine Time. (AHRM App. F, node014D, verbatim.)
- **H-6 is three-quarters discharged**: E = 10 clocks, 6 low / 4 high;
  power-on phase undefined *by specification* (so the model's phase
  convention is licensed, not apologetic); autovector = VPA at IACK,
  vector $18+level — matching ADR-0012's implementation; VPA sampled
  at S4. Only the per-phase VPA-cycle duration table remains, from
  Figure 10-6 or as a numbered convention, at the interrupt-integration
  release.
- **H-9: limb 1 verified** (CIAB TOD counts horizontal sync, verbatim);
  **limb 2 corrected** — the AHRM says "50/60 Hz event counter (VSync
  or line tick)", not mains; the physical origin stays with the A500
  schematics.
- **Q2 answered: a documented silence.** All four "prefetch" passages
  in the UM are MC68010 material. H-2 and DS-1 do not close together
  from this source; the prefetch design question stays at its
  implementing release's Gate 2, as the Roadmap records.
- **Q1 answered: a documented silence**, scope stated — the AHRM's
  DMA-slot material treats CPU accesses generically.
- **DS-2 strengthened**: the AHRM's own text declares TAS "cannot
  serve their intended purpose and are not supported by the Amiga
  architecture."
- **The CIA implementation dowry**: full address decode with the
  documented don't-cares (the first primary-sourced partial decode —
  H-M2's entry now cites it), both register maps, ICR semantics
  (read-clears, set/clear mask protocol), TOD semantics (stop-on-write
  / start-on-LSB / latch-on-MSB-read), timer structure, and the
  complete INTENA/INTREQ bit-and-level table — the CIA→ICR→/IRQ→
  PORTS/EXTER→level 2/6→$18+level chain is primary-sourced at every
  stage.

## 3. Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| Open the milestone | state file + CLAUDE.md pointer | **DONE** | `CUSTOM_CHIPSET_MILESTONE_STATE.md`; CLAUDE.md item 1 updated per its own R0400 rule | — |
| P1-f / H-6 | consult UM §3.7, §5, App. B | **DONE (3 of 4 parts)** | F-CC2, verbatim; residual = per-phase duration table | interrupt-integration release |
| P1-f / Q1 | AHRM ch.6 on fetch vs slots | **DONE** | F-CC6 — silence, scope stated | narrows if other chapters surface fetch text |
| P1-f / Q2 | UM on the prefetch cycle's position | **DONE** | F-CC5 — silence; all prefetch text is '010 | the prefetch release's own Gate 0 |
| CIA ground truth | App. F in full | **DONE** | F-CC7…F-CC11 | — |
| Interrupt architecture | ch. 7 + register summary | **DONE** | F-CC12 | — |

**`git diff` on `src/`, `include/`, `tests/`, `CMakeLists.txt`:
empty.** `verify` unchanged: 25,522 PASS, 124 suites, 0 FAIL.
