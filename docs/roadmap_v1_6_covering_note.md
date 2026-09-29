# Roadmap v1.6 — covering note (revision 4)

> **WITHDRAWN 2026-09-29, never in force.** This draft was built on a reading
> Francesco corrected the same day — *"Forse sono stato poco chiaro e mi
> scuso. Devo rivedere interamente l'architettura di Aminds. Rendendo
> indipendenti tutte le elaborazioni e trascurando il determinismo a ciclo di
> cck."* He then confirmed the shape: **not a second edition beside a living
> Reference, but a re-architecture of Aminds itself** — every component an
> independent process, synchronised **per scanline**, cycle-level determinism
> dropped; the deterministic machine **frozen as a measurement reference**;
> correctness judged by **perceptual equivalence** to it at VBLANK (±1
> scanline, spectral audio); the acceptance set *State of the Art*,
> *Capricorn One*, *Workbench 1.3*. That is a **Manifest v2.0**, drafted
> separately. This file is kept as history of what was proposed and refused,
> including three blind Gate 2 reviews whose findings remain instructive.


**Proposed 2026-09-29 on Francesco's instruction; revision 4 the same day.
Three blind Gate 2 reviews: two FAIL on three blocking findings each, all
verified at source and applied; the third PASS WITH CONDITIONS, applied
here. Awaiting his approval, together with Manifest v1.4 and ADR-0062.**

## What Francesco asked for, verbatim

> *Vorrei che sul Manifest venisse introdotto una ulteriore versione di
> Aminds, denominata "Aminds Fast". Questa versione abbandona in maniera
> assoluta il determinismo, questa versione punta esclusivamente alle
> performance e deve rispondere alla domanda quanto può essere veloce una
> emulazione A500 su RPI4 sfruttando al massimo tutte le risorse hardware
> (4 CPU, GPU etc..). Dove necessario Aminds Fast utilizzerà dei layer HAL,
> il target è sempre Arm64 e HAL serve per implementare l'interfaccia HW.
> La Roadmap deve contenere tutte le milestone previste per raggiungere la
> Milestone: State of the Art — Spaceball gira in maniera fluida e corretta
> su Aminds Fast.*

And later the same day: *"Includi anche la FPU"* — the floating-point and
SIMD unit is a resource Fast exploits (Manifest §38.1, §40.3; ADR-0062 D11),
with the one constraint §39.3 imposes: where its result reaches the compared
output it must match the Reference's integer arithmetic bit for bit, which
integer NEON does and floating-point must prove.

## What the first review corrected, because he should know it

**Revision 1 misstated the research record in the Manifest's own
motivation.** It said the DTP track found that multicore fails *under
determinism* and that Fast "removes the one constraint". The track said the
opposite in two places — R0494 §5: *"neither fails on determinism"*; R0499
§1: *"Exactness … is not the obstacle. Economics is."* It **proved** the
workers exact and refused them because their cross-core cost was never
measured and because the largest costs are historical per-clock coupling.
**Fast inherits both obstacles.** Revision 2 says so, and makes the second
milestone a go/no-go on exactly those unmeasured costs.

**The review pointed at `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md`**, the
Reference's earlier deterministic multi-core design. **Francesco ruled it
out as an input** (*"non considerare il documento Multi-core exec"*), so
revision 2 derives the SMP Bring-Up scope from the hardware sources alone
and cites that document nowhere.

**Revision 1's "shared HAL" could not be built:** `main.c` includes the
Reference machine's headers and asserts its struct sizes. Revision 2 shares
only the substrate — drivers, boot, MMU — gives Fast its own integration
layer, and gates every substrate change on the Reference's regression suite
and a board benchmark, because the substrate is Core 0's own boot path.

**Revision 1 left "correct" undefined and proposed a tolerance.** Revision 2
defines it in the Manifest: **exact, in Amiga time, at the machine's own
output** — per-field image and audio stream, by hash — with host execution
free. The tolerance answer given to Francesco's question 1 is withdrawn;
ADR-0062 alternative (E) records why.

## What changed, and where

**Manifest v1.3 → v1.4** (a change to fundamental principles):

- **§2.9 Editions** — new.
- **Part VI (§§38–41)** — new: purpose (§38, with the research cited for
  what it found); principles, including **§39.6, the clause-by-clause reading
  of Parts I–V for Fast**, with an explicit default rule (§39); architecture
  — complete copy, shared substrate with a regression gate, permitted means
  *in kind*, golden-output oracle on host and board, platform (§40);
  governance (§41).
- **Carve-out notes** at §1.6.1, §4.3, §4.4, §4.5, §4.5.1, §7.3, §7.6,
  §13.1, §13.5 — all pointing at §39.6.
- **Appendix A** gains four terms.

**Roadmap v1.5 → v1.6:** §2 amended; §7, §8, §9 gain the Fast track (now
**ten** milestones); §12 admits it and records that it supersedes the
2026-09-24 "no new milestone" decision for this track only; §14 states the
one-time dependency on the Reference.

**ADR-0062**, revision 4: eleven decisions, eight alternatives refused, seven register items.

## The milestones, and why these ten

| # | milestone | why, and what it rests on |
|---|---|---|
| 1 | **Fast Foundation** | The tree; the oracle *instrumented* (its definition is now the Manifest's); and the baseline — which requires ***State of the Art* to run and be frozen on the Reference first**. It never has. |
| 2 | **SMP Bring-Up** | Scope from the hardware sources — **and it needs a source ruling from him first** (F-R7: the firmware's core parking is undocumented, `CPUECTLR_EL1` is in the Cortex-A72 TRM, the GIC has its own manual). Acceptance: **the three of R0499 §12's seven a bare substrate can measure — a go/no-go**. The track may stop here with an honest number. |
| 3 | **Decoupled Presentation** | R0494 proved this worker never touches the machine's history. Entry gate: the drop rate. |
| 4 | **Denise Worker** *(new)* | The largest single participant on every host profile — 27.3 / 26.37 / 32.50 % [M, host] — and revision 1 had no milestone that moved her *work*. Reconciles at CLXDAT reads, CLXCON writes and the register-write log. |
| 5 | **Blitter Worker** | Proved exact by R0494 under a stated condition; **Fast owes exactly the same Amiga-time materialisation** — revision 2's "drops their host-time form" was wrong, there was no host-time form. Entry gate: the late fraction. |
| 6 | **Audio Worker** | Ranked last for mass, not for determinism; its gain is whatever the baseline's sink-attached profile measures. |
| 7 | **Batched Machine Clock** | A deterministic technique (the Reference's O-3), applied where Fast can afford to. 15.66 per-clock points on Capricorn One. |
| 8 | **GPU Presentation** *(Research)* | May fail. **Cannot start without two rulings from Francesco** (F-R2). |
| 9 | **Fast CPU** *(Conditional)* | Only on evidence, and it must still charge every DMA-stolen cycle. |
| 10 | **State of the Art** | The acceptance he named — exact on the board's own hash stream, over N runs — plus the measured capacity. |

## The second review's correction, and the honest ceiling it exposes

Revision 2 still claimed that abandoning determinism "loosens the joins".
**It does not.** R0494's worker designs already joined only at Amiga-time
flush clocks with no lock and no wait; Fast's workers owe exactly that. What
Fast buys is a *place* to build those designs without touching the
Reference, release from the constitutional bars, presentation latency as
fluidity, and no single-core ordering — organisational freedom, not a new
technique.

**And that has a consequence Francesco must hear before he ratifies.**
Because §39.3 makes Fast's output bit-identical to a deterministic
Reference, **Fast is deterministic wherever the guest or the oracle can
look.** "Abbandona in maniera assoluta il determinismo" survives as freedom
in *host* scheduling and presentation — far narrower than the words. What
can leave Core 0, on Capricorn One's host profile [M, host]: **at most**
Denise ≈ 26 points (the per-clock landing stays, the split unmeasured), the
blitter's per-slot work 11.3–11.6 of R0485's 14.3 (R0500's 15.85 is a later,
different profile), the audio mix. What can be
batched on Core 0: ≈ 15.7 points of per-clock dispatch. What **stays per
clock on Core 0 whatever the core count**: bitplane DMA, the 68000's bus
accounting, the blitter's slot stream, Paula's countdown, the Copper. **So
four cores will not scale near linearly; the answer to §38.1 is likely a
modest multiple, bounded by Core 0's serial fraction** [I, host — not a
board figure]. If he wanted raw speed regardless of correctness, the
acceptance demo he chose — a 1992 production that, on the hypothesis of its
content (it has never run here), is raster-synchronised — is the one that
forbids it.

## What is Francesco's, stated once

1. **Ratify the definition of "correct"** (Manifest §39.3): exact in Amiga
   time at the machine's output; host execution free. **He chose (b) — fix it
   in the Manifest now — and it is fixed. But the content differs from the
   tiered scheme he was shown**: the review argued, and the session agrees,
   that a tolerance hides the errors that matter and cannot recover a drifted
   timeline (ADR-0062 alt. E). §39.3 is what he is asked to ratify; if he
   prefers the tiered scheme it is one section.
2. **Two rulings for the GPU** before its Research can open: admitted ground
   truth for V3D, and whether Mesa-derived code may be read or used.
3. **Confirm the GPU's status.** He asked for *"tutte le risorse … GPU"*; the
   Roadmap makes the GPU Research that may fail, because its sources are
   unknown. If he wants it committed, it needs (2) first.
4. **The two tracks' priority**, sitting by sitting (F-R4).

## Disclosures

- **R0500 is abandoned** (his instruction of 2026-09-29). Its profiles are
  cited here as measurements that remain facts; the release does not.
- **The optimisation programme of 2026-09-24** belongs to the Reference
  track; its O-1 was R0500. Whether it continues is part of question 4.
- **Nothing is implemented.** No `src/fast/`, no substrate change, no build
  target.
