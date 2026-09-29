# Manifest v2.0 and Roadmap v2.0 — covering note

**RATIFIED BY FRANCESCO 2026-09-29 — all eight items below, at revision 4,
after three blind Gate 2 reviews (FAIL, FAIL, PASS WITH CONDITIONS).** Asked
whether *"Ok continuiamo"* was the ratification, he chose *"Ratifico tutti
gli otto punti"*: item 4 stays provisional until the blit-start rate is
measured; item 6's source rulings are given when the SMP Substrate and GPU
Presentation milestones open. In the same answer he ruled on the refusal he
had paused on that morning (*"respingo tutte le ADR… fermo tutto, ne
parliamo"*): **the Reference's ADR record stands as it is** — ADR-0001–0061,
with ADR-0052 A2 refused and ADR-0059 A3 ratified — and the blanket refusal
is superseded by v2.0. Manifest v2.0 and Roadmap v2.0 are in force; the
Frozen Reference milestone opened the same day
(`FROZEN_REFERENCE_MILESTONE_STATE.md`).

*Proposed 2026-09-29 on Francesco's instruction, after he confirmed the
shape question by question.* There is no separate ADR for this change
at his choice; the structural decision and its reasons live here and in
the Manifest's own revision entry.

## What he asked, and what he confirmed

> *Devo rivedere interamente l'architettura di Aminds. Rendendo indipendenti
> tutte le elaborazioni e trascurando il determinismo a ciclo di cck.*

Asked four questions whose answers change the shape, he chose: the
cycle-exact machine is **frozen as a measurement reference**; correctness is
**perceptual equivalence** to it at VBLANK, within one scanline and a
spectral audio tolerance; components resynchronise **per scanline**; the
software that must stay correct is **State of the Art, Capricorn One,
Workbench 1.3**. Earlier the same day: the FPU is a resource to use; the
project's earlier multi-core design document is not an input.

## The decision, in one paragraph

The machine's unit of execution becomes the **scanline**; the colour clock
remains the unit of horizontal position. Within a line every component
works independently from the state published at the previous barrier; at
the line's end all publish, and the next line starts from the merge. The
Copper keeps its exact horizontal position, because the acceptance set's
beam effects rest on it; the 68000's writes get a deterministic estimated
position from its own per-line budget; DMA is charged per line as a
budget, never interleaved per slot. **Determinism is dropped at the colour
clock and kept at the scanline** — a proposal beyond his words, made
because once the barrier exists its cost is bounded — per-line write
buffering and a merge — and without it the machine could not be tested by
comparison. The cycle-exact machine is tagged as the
Frozen Reference and never evolves; a Perceptual Oracle compares the new
machine's frames and audio with its output.

## Why this and not the alternatives

- **Not a second edition beside a living Reference.** That was the
  withdrawn v1.4/v1.6/ADR-0062 draft. He corrected it: one direction of
  development, the old machine frozen as an instrument.
- **Not exact equivalence in Amiga time.** The withdrawn draft's second
  reviewer argued for it and it was adopted; he chose perceptual
  equivalence instead. Exactness in Amiga time would have kept the 68000's
  cycle position within a line, which is the coupling that made the old
  machine serial.
- **Not a barrier per frame.** Copper and raster effects need a beam
  relationship finer than a field; the scanline is the coarsest unit at
  which they survive, and it is a boundary Aminds already had: ADR-0037 D5's
  per-line publication of Denise's output, whose 64 µs lifetime (C3) R0493
  (`parallelism_candidates.md:117`, `:438`) and R0499 §7 read as Denise's
  slack — and which R0499 §1 (`:242–243`) is careful to call *"an Aminds
  decision … not a property of the hardware"*. The scanline is chosen because
  it is the grain at which the machine already publishes, not because the
  hardware has 64 µs of slack.
- **Not free-running components with buffers only.** He chose the scanline
  barrier over it; without any barrier, beam-synchronised effects are not
  guaranteed and the machine is not testable by comparison.
- **Not a rewrite from scratch.** The Scanline Skeleton starts from the
  Reference's code and removes the per-clock interleaving; the Reference is
  board-validated and the research has mapped it.

## What the research track becomes

The Deterministic Temporal Parallelism track (R0485–R0494, R0499) found
that under colour-clock determinism the largest costs are serial by nature
and the movable ones were economically unmeasured. v2.0 does not refute it;
it changes the premise. Its map of who observes whom defines what each
component must publish at the barrier, and its slack map is where the
scanline came from.

## What carries over from the withdrawn draft's reviews — facts about the platform, verified in the code

- `main.c` includes the machine's headers and asserts `sizeof(am_machine_t)`;
  `am_fb_rpi4.h`, `am_pmu_rpi4.c` and `link.ld` are bound to the Reference
  machine. The platform layer is **not** neutral; an include audit comes
  first.
- The FPU and SIMD unit are **off** in today's image: `-mgeneral-regs-only`,
  and no `CPACR_EL1` write anywhere.
- SMP has a **ground-truth gap**: the firmware's core parking is undocumented
  (`boot.S` says so), `CPUECTLR_EL1.SMPEN` is in the Cortex-A72 TRM, the GIC
  has its own manual. A source ruling from Francesco is required.
- The GPU's V3D block is **undocumented** in the BCM2711 datasheet; Mesa
  would be third-party code. Two rulings required.
- *State of the Art* has **never run** on any build of Aminds.

## Revision 2 — what the first blind review found, in plain words

Four blocking findings, all applied. **Two were architectural and the
review was right.** As first written, the barrier contract said a component
reads *nothing* of another's until the line ends. Under that rule the 68000
could not see its own `BLTSIZE` take effect — `WaitBlit` would return at
once and the next blit's registers would overwrite the first before it ran
— and could not see its own interrupt acknowledge, so a handler that clears
`INTREQ` and returns would be re-entered until the line ended. Workbench,
Capricorn One and State of the Art all do exactly these things. The contract
now lets a component observe any deterministic function of published state,
**its own writes**, and closed-form durations; the machine stays
deterministic at the scanline and the holes close. Second: "all frozen" was
false — Platform Input is open, several releases are unfrozen, and the
Reference cannot be named until they are dispositioned; the first milestone
now does that. Third: "scanline determinism costs nothing" was false; it
costs per-line write buffering and a merge, stated. Fourth: a citation to
ADR-0054 for a figure that lives in ADR-0037.

## Revision 3 — the second review, and a correction of my own

The second blind review found four more blocking defects, all in the
barrier contract and the Oracle, and all applied: interrupt raises were
published at the barrier *after* the CPU's positioned acknowledge, so a
cleared interrupt came back — now every raise is a positioned event merged
with acknowledges by position; the "one permitted wait" contradicted the
Blitter working from line-start state — now a blit starts at the barrier
after its `BLTSIZE`, a choice put to him below; a Copper pointer or modulo
write was deferred a line, which breaks split screens — now every Copper
write is honoured at its exact position; and the Oracle's whole-frame offset
rejected the very displacements the contract produces — now the rule is
local and event-bound. **And a correction of my own:** revision 2 named
R0462, R0463, R0465, R0472 and R0475 as unfrozen, copied from the first
review without opening the rows. R0462, R0463 and R0465 carry freeze
markers in the ledger; R0475's own document says frozen; **only R0472 is
plainly open.** The text now says so and sends the count to a Gate 0 sweep.

## What Francesco is asked to ratify explicitly

1. **Scanline-level determinism kept** (Manifest §4.4) — the step beyond
   *"trascurando il determinismo a ciclo di cck"* — **with its cost stated**:
   per-line buffering of chip-RAM writes and a merge at every barrier.
2. **Where the two machines live** (§2.3.2): the scanline machine in the
   machine tree as Aminds; the Frozen Reference as a complete separate copy
   of tree and headers at the named commit. A §6.3 structural decision.
3. **The priority orders** (§4.5, §7.3) with Performance third, and scanline
   determinism stated as a constraint above both.
4. **When a blit starts** (§17.3) — **provisional, decided on a measurement**:
   at the barrier after its `BLTSIZE` — simple, deterministic, cross-core
   without waits, but at most about one blit per scanline (≈ 312 a frame) for
   software that waits between blits, which a vector demo's line-draw loop
   may exceed; or mid-line, with a per-blit acyclic in-line wait on the CPU.
   The Frozen Reference milestone measures the acceptance set's peak
   blit-start rate; he decides on that number.
5. **The Oracle's translation of "±1 scanline"** (§17.8): rows exact except
   within one line of an estimated-position event, where a displacement
   inside its error bound must explain the difference; Progress per stage,
   and reachability-plus-quiescence for Workbench.
6. **The source rulings** the SMP Substrate and GPU Presentation milestones
   cannot open without.
7. **What "independent" became.** *"Tutte le elaborazioni indipendenti"* is,
   in the text, *independent except the named schedule*: inside a line the
   Copper runs before the CPU, both before Denise (one line behind), and the
   CPU may wait once on a blit's output. This is what his word turned into,
   and it should be ratified as such.
8. **What "frozen" allows.** The Reference must be *corrected* until the
   acceptance set runs on it before it is named, and may be corrected after,
   through releases, when shown wrong against ground truth. *State of the
   Art* has never run on any build: making it run on the Reference is likely
   the largest single cost in the plan, and it comes before anything new.

## Revision 4 — the third review: PASS WITH CONDITIONS

Nothing blocking. *"The core of §17.3 now holds together: the in-line waits
cannot deadlock, cleared interrupts are not re-raised, every Copper write is
honoured at its exact position, and a blit started by the CPU is well
defined."* Its nine conditions and five minors are applied: the blit-start
choice made provisional on a measured number (item 4); a Copper-started
blit specified; the one cross-core wait widened to the blit's zero flag;
Denise's line-N publications merge before line N+1's events, and
`CLXDAT`'s read-to-clear is a positioned write; the Oracle pairs frames at
the measured drift; the Copper's blindness to the CPU's same-line writes,
and a barrier-started blit's view of post-`BLTSIZE` writes, disclosed in
§17.6; "exact at the scanline" corrected at three sites; the Roadmap's
stale Oracle wording and duplicated step removed. Items 7 and 8 above are
the two further steps beyond his words the reviewer asked him to hear.

## Ratification checklist — what changes the day he ratifies

- `CLAUDE.md`: the priority order in "Non-negotiables", the active state
  file (Platform Input closes into the Frozen Reference milestone), the
  Manifest and Roadmap version bullets.
- The Gate protocol's references to deterministic execution.
- The memory files that cite v1.x priorities.
- The two 100 % benchmarks of 2026-09-21 survive as the Reference's board
  baselines; the scanline machine is measured against them.

## What was not done

Nothing is implemented. No tag, no exporter, no `src/` change. v1.3 and
v1.5 remain in force.
