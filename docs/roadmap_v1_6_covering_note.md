# Roadmap v1.6 — covering note (revision 2)

**Proposed 2026-09-29 on Francesco's instruction. Revision 2 the same day,
after the blind Gate 2 of the first revision returned FAIL on three
blocking findings, each verified at source. Awaiting his approval, together
with Manifest v1.4 and ADR-0062; a second blind review precedes it.**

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

**ADR-0062**, revision 2: nine decisions, eight alternatives refused.

## The milestones, and why these ten

| # | milestone | why, and what it rests on |
|---|---|---|
| 1 | **Fast Foundation** | The tree; the oracle *instrumented* (its definition is now the Manifest's); and the baseline — which requires ***State of the Art* to run and be frozen on the Reference first**. It never has. |
| 2 | **SMP Bring-Up** | Scope from the Cortex-A72 and BCM2711 sources alone. Acceptance is **the seven quantities R0499 §12 named as never measured — a go/no-go**. The track may stop here with an honest number. |
| 3 | **Decoupled Presentation** | R0494 proved this worker never touches the machine's history. |
| 4 | **Denise Worker** *(new)* | Denise is 26–27 % of the machine core on every profile and revision 1 had no milestone that moved her *work*. Reconciles at CLXDAT reads. |
| 5 | **Blitter Worker** | Proved exact by R0494; keeps the invariants' content at observation points, drops their host-time form. After the go/no-go, because its worst case is a loss. |
| 6 | **Audio Worker** | Ranked last for mass, not for determinism; its gain is whatever the baseline's sink-attached profile measures. |
| 7 | **Batched Machine Clock** | A deterministic technique (the Reference's O-3), applied where Fast can afford to. 15.66 per-clock points on Capricorn One. |
| 8 | **GPU Presentation** *(Research)* | May fail. **Cannot start without two rulings from Francesco** (F-R2). |
| 9 | **Fast CPU** *(Conditional)* | Only on evidence, and it must still charge every DMA-stolen cycle. |
| 10 | **State of the Art** | The acceptance he named — exact on the board's own hash stream, over N runs — plus the measured capacity. |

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
