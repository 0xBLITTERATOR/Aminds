# Roadmap v1.6 — covering note

**Proposed 2026-09-29 on Francesco's instruction. Awaiting his approval,
together with Manifest v1.4 and ADR-0062.**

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

## What changed, and where

**Manifest v1.3 → v1.4** (a change to fundamental principles, so his
deliberate ratification is required by the Living Document Philosophy):

- **§2.9 Editions** — new. The concept of two editions and the one-line
  identity of each.
- **Part VI (§§38–41) — Aminds Fast, the Performance Edition** — new.
  Purpose and the question (§38); principles, including the priority order
  and the list of what is *not* abandoned (§39); architecture — separate
  tree, shared HAL, permitted means, the oracle, the platform (§40);
  governance — one process, two tracks, measurement discipline, knowledge
  flow, independence (§41).
- **Carve-out notes** at §4.4, §4.5, §4.5.1, §7.3, §7.6, §13.1, §13.5 —
  one italic line each, pointing at Part VI. **No sentence of Parts I–V is
  changed in substance.**
- **Appendix A** gains *Edition*, *Reference Edition*, *Performance
  Edition*, *Oracle Instrument*.

**Roadmap v1.5 → v1.6:**

- **§7** gains a second track diagram; **§8** a second table; **§9** the
  nine Fast milestone descriptions; **§12** admits the track to scope;
  **§14** gains the track's completion criterion. The Reference Edition's
  track is untouched.

**ADR-0062** records the structural decision — separate tree, shared HAL,
Reference as oracle — with the alternatives refused and why.

## The milestones, and why these nine

The design basis is the Deterministic Temporal Parallelism track. It mapped
which participants of the machine could move to another core and what
stopped each of them; what stopped them was exactness. Fast removes that
constraint, so the track's candidates become Fast's milestones in the order
the track's own dependency analysis gives:

| # | milestone | why it is here, and what it rests on |
|---|---|---|
| 1 | **Fast Foundation** | Nothing can be optimised against an undefined notion of "correct" or an unmeasured baseline. R0500's lesson — a target table built on a stale window — is why the baseline comes first, and R0499's — every claim verified at source — is why the oracle does. |
| 2 | **SMP Bring-Up** | The release the DTP track named as the prerequisite for every measurement it could not make (R0494 §5). Pure HAL. |
| 3 | **Decoupled Presentation** | R0494 proved this worker never touches the machine's history; it is the safest first gain. |
| 4 | **Blitter Worker** | The DTP's best-supported candidate (R0493 §2.1), freed of invariants I1–I3. |
| 5 | **Audio Worker** | Ranked last under determinism, cheapest without it. |
| 6 | **Decoupled Machine Clock** | R0500 measured the per-clock dispatch at 16.45 % of the heavy phase; this is where abandoning determinism pays on the core that keeps the CPU. |
| 7 | **GPU Presentation** *(Research)* | Genuinely unknown feasibility on bare-metal Pi 4. Roadmap §6: may fail. |
| 8 | **Fast CPU** *(Conditional)* | R0487 bounds the CPU at ≤ 10.5 % on Capricorn One, but *State of the Art*'s 3D may differ. Opened only on evidence. |
| 9 | **State of the Art** | The acceptance he named, plus the measured answer to the question he asked. |

## Three things put to Francesco explicitly, because they are choices

1. **"Correct" without determinism.** The Manifest deliberately does *not*
   define the oracle's tolerance; it makes that Fast Foundation's first
   deliverable. If he would rather fix it now — e.g. "frame-boundary images
   identical, audio within N dB" — it goes into §40.4.
2. **The two tracks' priority.** v1.6 says neither gates the other. It does
   not say which gets the next board sitting. That is his, sitting by
   sitting (ADR-0062 F-R4).
3. **The name of the acceptance demo.** He wrote *"Spaceball"*; the ADF he
   copied is *State of the Art (Spaceballs)* — the 1992 demo by the group
   Spaceballs. The Roadmap uses the demo's title and the group's name.

## What was not done

- **Nothing was implemented.** No `src/fast/`, no HAL change, no build
  target. Architecture before implementation (§4.1): these three documents
  are the architecture, and they wait for his word.
- **The Reference Edition's benchmark and determinism are unchanged**, as he
  confirmed on 2026-09-24.
- **The optimisation programme adopted on 2026-09-24 is not withdrawn by
  this note** — but it is now the Reference Edition's concern, and whether
  it continues in parallel with Fast is one of the priority questions above.
