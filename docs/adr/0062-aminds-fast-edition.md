# ADR-0062 — Aminds Fast: a second edition, a separate tree, a shared substrate, and the Reference Edition's golden output as its oracle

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


- **Status:** **WITHDRAWN 2026-09-29** (was PROPOSED, revision 4 the same day, on Francesco's instruction. **Awaiting his ratification** (Manifest §6.3) together with Manifest v1.4 and Roadmap v1.6. Three blind Gate 2 reviews: attempts 1 and 2 FAIL on three blocking findings each, all verified at source and applied; **attempt 3 PASS WITH CONDITIONS**, its six conditions and six minors applied as this revision. The FPU amendment (D11) landed during attempt 3 and was reviewed by it.
- **Model in force:** Fable 5.1, recorded per Gate Model Policy rule 14.
- **Amends:** nothing in the Reference Edition. Introduces Manifest §2.9 and Part VI (§§38–41). **On Francesco's instruction of 2026-09-29 (*"non considerare il documento Multi-core exec"*), `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` is NOT a design input to Aminds Fast** and is not cited here; the SMP scope below is derived from the hardware alone.

## Context

On 2026-09-29 Francesco instructed the introduction of a second edition of
Aminds, **Aminds Fast**, in his words: it *"abbandona in maniera assoluta il
determinismo"*, it *"punta esclusivamente alle performance"*, and it must
answer *"quanto può essere veloce una emulazione A500 su RPI4 sfruttando al
massimo tutte le risorse hardware (4 CPU, GPU etc.)"*. The target remains
ARM64 through a HAL that implements the hardware interface. Later the same
day: *"Includi anche la FPU"* — the floating-point and SIMD unit of each core
is a resource Fast exploits. The Roadmap must
carry every milestone to *"State of the Art — Spaceballs gira in maniera
fluida e corretta su Aminds Fast"*.

Three facts of the record shape the decision, and the first must be stated
as the record states it:

1. **The Deterministic Temporal Parallelism track (R0485–R0494, R0499)
   proved two multicore candidates exact and refused them on economics and
   historical coupling — not on determinism.** R0494 §5: *"neither fails on
   determinism."* R0499 §1: *"Exactness, so conditioned, is not the
   obstacle. Economics is."* What could not move at all — bitplane DMA, the
   68000's bus accounting — is **Class A, historical per-clock coupling**.
   What could move was refused because its cross-core cost had never been
   measured: no core other than Core 0 has ever executed Aminds code. **Fast
   inherits both obstacles.** Revision 1 of this ADR said the opposite, and
   the blind review caught it against those two lines.
2. **That track produced a complete map of the machine** — participants,
   observers, slack, classification, and the exact reconciliation points of
   each candidate worker — which is what a multicore decomposition needs
   whatever its determinism policy.
3. **The Reference Edition is a working, board-validated, deterministic
   machine**, and its platform layer is not neutral: `src/hal/rpi4/main.c`
   includes `aminds/am_machine.h` and asserts `sizeof(am_machine_t)`.
   Anything that risks the Reference's determinism, fidelity or benchmark is
   forbidden by Manifest §4.4, §7.6 and Part IV.

The architectural question is therefore not *whether* to build Fast but
*where it lives, what it shares, what it is measured against, and what it
actually gains from abandoning determinism*.

## Decision

**D1 — Fast is an edition, not a mode.** Aminds has two editions (Manifest
§2.9): the Reference Edition and the Performance Edition. Fast is a distinct
machine with its own priority order (§39.2) and its own reading of Parts I–V
(§39.6), not a configuration of the Reference.

**D2 — A separate tree that begins as a complete copy.** Fast's machine model
and its public headers live under Fast's own namespace, created by copying
`src/machine/` **and** `include/aminds/` and diverging from there. It is
**never** a compile-time variant, flag or conditional path inside the
Reference's tree. The Reference tree does not know Fast exists.

**D3 — A shared substrate, a per-edition integration layer, and a
regression gate on the substrate.** What is shared is the platform
*substrate* — the files in `src/hal/rpi4/` that include no machine header,
found by a file-by-file **include audit** and not written from memory (two
attempts at a list here were both wrong) — illustratively `boot.S`, `mmu`,
`uart0`, `am_sd_rpi4`, `am_storage_rpi4`, `am_pwm_dma_rpi4`,
`am_audio_rs_window`, `am_sha256`, `freestanding.c`; with `am_fb_rpi4` and
`am_disk_select` **pending neutralisation**, since their `.h` pull in
`am_chipset.h` and `am_kbd_model.h` — and their extensions for Fast
(secondary-core release, per-core stacks and vectors, coherency, interrupt
controller, inter-core signalling, GPU access). What is **not** shared is the
platform-integration layer — `main.c`, `guest.c/.h`, `kbd_input`,
`am_audio_rpi4`, `am_pmu_rpi4` (the Reference's engine profile), the
`guest_image*` headers, `link.ld` (pins the Reference's hot symbols) — which
is an edition's, and Fast has its own. The list is fixed by an
**include audit** in Fast Foundation, not by this ADR's memory of the tree. **Because the
substrate is the code Core 0 runs at boot, every change to it passes the
Reference Edition's full host verification and a board benchmark against its
last frozen reading before it ships**, whether or not the Reference calls the
new paths. GPU code that implements machine semantics lives in Fast's machine
tree, not in the substrate (§14.4).

**D4 — Correctness is exact in Amiga time, and the oracle is Fast's,
consuming the Reference's golden output.** *Correct* means the machine's
per-field image and audio sample stream are **identical to the Reference's,
by hash, in Amiga time** (§39.3). What Fast abandons is run-to-run
reproducibility of **host** execution and presentation (§39.1) — not the
machine's behaviour at any point the guest can observe, which Fast must keep
or the demo's timeline drifts and no tolerance recovers it. The oracle
instrument (§40.4): the Reference, from a **named frozen release**, exports
golden hashes once; Fast produces matching streams on host **and on the
board** (a per-field hash stream over the UART); the comparison is exact,
over N runs; the oracle is validated against deliberately broken builds. The
instrument is a **Fast asset**; the Reference contributes a generic exporter
and learns nothing of Fast.

**D5 — One process, one identifier sequence, one repository.** Fast releases
use the same Gates, freeze and R-numbers, as read by §39.6, and state their
edition in their first line. Fast's milestones are a second Roadmap track.

**D6 — Independence, and the one dependency, named.** The Reference never
depends on Fast, and Fast may be deleted without a change to the Reference's
machine tree, tests or documents. **Fast depends on the Reference once and
then by pin**: its golden output requires the acceptance software to have run
and been frozen on the Reference first, and every Fast release names the
Reference release it is judged against.

**D7 — Measurement discipline is constitutional for Fast (§41.3).** Every
performance figure names environment and class; host figures are never
converted into board figures — Francesco's brief §19, promoted.

**D8 — The SMP substrate is scoped from the hardware, not from prior
Aminds design documents.** On Francesco's instruction, the Reference's
earlier multi-core design document is not a design input to Fast. The SMP
Bring-Up milestone's scope is what a Cortex-A72 cluster under Aminds'
control requires and nothing inherited: secondary-core release, per-core
stacks and per-core `VBAR_EL1` vector tables with disclosed fault handling,
coherency enablement against the Arm Architecture Reference Manual and the
BCM2711 datasheet, interrupt-controller bring-up and routing, and inter-core
signalling. Its first worker is whichever has zero fidelity exposure, chosen
at its own Gate 0.

**D9 — What abandoning determinism actually buys, stated so it is not
overclaimed — and revision 2 overclaimed it.** It does **not** buy a looser
join. R0494's worker designs already joined only at Amiga-time flush clocks
with no lock and no wait (its I1–I3, `determinism_proof.md:84–97`), the
D-word landing already stayed on Core 0 (R0493 `:91`), and Fast's workers owe
**exactly that same Amiga-time materialisation** under §39.3. What it buys is
four things: **(1)** a place to build those workers without regression
exposure to the Reference; **(2)** release from the constitutional bars
(§13.5, §4.4, §4.6) that forbade the Reference from trying; **(3)**
presentation latency and dropped fields as fluidity rather than fidelity;
**(4)** no single-core ordering constraint, so the machine core may batch
between observation points and the workers may run ahead. **The cross-core
cost is still unmeasured**, which is why the Fast track measures before it
builds, and why it may honestly stop.

**D10 — What the research's constructions carry, and what does not bind
Fast.** R0493's and R0494's worker constructions cite sections of the
Reference's earlier multi-core design document, which Francesco has excluded
as an input to Fast. The *observation points and reconciliation rules* those
constructions establish are the DTP track's own findings and bind Fast; any
core allocation, no-wait or degrade rule they inherit from the excluded
document **does not bind Fast unless re-derived** in a Fast release's own
Gate 0.

**D11 — The FPU and SIMD unit are admitted, with one constraint the oracle
imposes.** On the Cortex-A72 the VFPv4 floating-point and NEON SIMD
instruction sets share one unit per core; Fast may use both *in kind*
(§40.3) — no principle forbids the class, and each instance is still an ADR.
**The unit is off in today's image** (`-mgeneral-regs-only`; no `CPACR_EL1`
enablement anywhere), so its enablement — per core, with floating-point
state saved across exceptions, and a Fast compile-flag set — is SMP
Bring-Up's substrate work under §40.2's regression gate. The constraint is §39.3's: the Reference
computes its output in integer arithmetic on purpose, and Fast's output must
match it bit for bit. So integer NEON is free everywhere — planar-to-pixel
conversion, palette lookup, the audio mix — and floating-point is free
wherever its result never reaches the compared output; but a floating-point
path whose result *does* reach the per-field image or the audio sample stream
ships only on an exactness argument confirmed by the oracle — a finite corpus
cannot prove floating point exact by itself. This is not a restriction on speed:
the paths that benefit most from SIMD — Denise's composition, the mix, the
five-pole filter — are integer paths, and integer NEON reproduces integer
arithmetic exactly.

## Alternatives Considered

**(A) A compile-time variant inside `src/machine/`.** Rejected. It would put
non-deterministic paths into the deterministic machine's source — the exact
hidden coupling Part IV forbids — and every Reference release would have to
prove it left the Fast paths untouched. §7.6 forbids experimental paths in
the validated platform.

**(B) A separate repository.** Rejected. The shared substrate would be
duplicated or vendored, the identifier sequence and register would split,
and the golden-output pin (D6) would cross repositories. Independence is
achieved by a separate *tree* and a *pin*.

**(C) Sharing the whole HAL as it stands (revision 1's D3).** Rejected by the
review and by `main.c:29` and `:195`: today's platform-integration layer
includes the Reference's headers and asserts its struct sizes. Sharing it
would bind Fast to the Reference's memory layout at every change and make
every Fast platform edit a Reference edit.

**(D) The oracle as a Reference asset running both editions side by side
(revision 1's D4).** Rejected: it contradicts independence (§41.5) and
requires both editions in one host process. Golden output recorded once per
frozen Reference release gives the same comparison with a one-way dependency
and a pin.

**(E) Correctness by tolerance — perceptual frame comparison, ±1 scanline,
spectral audio (the first answer given to Francesco's question 1).**
Rejected in favour of D4 after the review's argument, which is correct: a
guest that observes a different value at a different Amiga-time instant takes
a different branch, and once the timeline drifts no tolerance recovers it.
Tolerance would hide the one class of error that matters most while failing
on the class that matters least. Exactness in Amiga time at observation
points is both stricter and more honest, and it leaves Fast free everywhere
the guest cannot look.

**(F) Start Fast from scratch, or from a third-party emulator.** Rejected.
From scratch discards a board-validated machine the research has already
mapped for this decomposition; a third-party core is forbidden by the
third-party code policy (FatFs alone, not a precedent) and would break D4,
which presumes the editions agree on semantics.

**(G) Make the Reference Edition itself faster and multicore.** Rejected by
the record and by Francesco's 2026-09-24 decisions: the Reference's
determinism and benchmark stand.

**(H) Fast as Research (Roadmap §6), not an edition.** Rejected. A machine
that runs a demo end to end on the board is a permanent artifact. One Fast
milestone — GPU Presentation — *is* Research, because its feasibility and
even its documentation sources are unknown.

## Consequences

- **The Reference Edition is untouched in substance.** Its identity, values,
  architecture and Roadmap track stand; v1.4 adds §2.9, Part VI, and notes
  that point at §39.6.
- **The Fast track depends on the Reference track once**: *State of the Art*
  must run and be frozen on the Reference before Fast Foundation can pin to
  it. Roadmap §14's "either may finish first" holds only after that.
- **The DTP track becomes a design document.** It names the workers and
  their observation points. No earlier multi-core design document is an
  input, on Francesco's instruction.
- **The SMP Bring-Up release is opened, and it is a go/no-go.** Its
  acceptance is the three of R0499 §12's seven that a bare substrate can
  measure; two more are host-side and belong to Fast Foundation, and the
  last two are the first-release go/no-go points of the workers that
  produce them. If they show no
  worker can pay for itself on this A72, the Fast track stops with an honest
  number.
- **Every substrate change is a Reference regression risk and is gated as
  one.** The Reference already misses its benchmark 1 by ≈ 5 board points; a
  coherency or MMU change that cost it one more would block the Fast release
  that made it.
- **Two trees of machine code will drift.** A Reference fix does not reach
  Fast automatically (§41.4). Accepted: drift is caught by the oracle, which
  compares output, not source.
- **Board time is the binding resource for both tracks.** Every Fast
  performance and correctness claim needs the board (§41.3, §40.4).

## Register

| id | item | owner / trigger |
|---|---|---|
| **F-R1** | The oracle is defined (§39.3) but not instrumented: the exporter, the board-side hash stream, the broken-build corpus and N do not exist | Fast Foundation; trigger: its first release |
| **F-R2** | GPU Presentation has **no admitted ground truth** — the BCM2711 datasheet does not document V3D — and may need Mesa-derived code, which the third-party policy does not admit. **Two rulings from Francesco are required before it can start** | Francesco; trigger: the Research milestone's opening |
| **F-R3** | `src/fast/` and `src/machine/` will drift | Fast track; trigger: an oracle failure whose cause is a Reference fix Fast never received |
| **F-R4** | The two tracks compete for one owner's board sittings | Francesco; trigger: a sitting that cannot serve both |
| **F-R5** | *State of the Art* has never run on the Reference Edition; until it has, Fast's "correct" has nothing to be compared against | Fast Foundation, on the Reference track; trigger: the demo's first board run |
| **F-R6** | Every change to the shared substrate is a Reference regression risk on Core 0's own boot path | every substrate release; trigger: the Reference's host verify or board benchmark moving |
| **F-R7** | **SMP Bring-Up has a ground-truth gap the two named sources do not close**: the secondary cores' release depends on firmware parking `boot.S:8` itself calls *"undocumented"*; cluster coherency needs `CPUECTLR_EL1.SMPEN`, documented in the **Cortex-A72 TRM**, not the Arm ARM; the interrupt controller needs Arm's **GIC** documentation. **A source-admission ruling from Francesco is required before SMP Bring-Up opens**, mirroring F-R2 | Francesco; trigger: the milestone's opening |
