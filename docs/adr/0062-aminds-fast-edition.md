# ADR-0062 — Aminds Fast: a second edition, a separate tree, a shared HAL, and the Reference Edition as its oracle

- **Status:** **PROPOSED 2026-09-29**, on Francesco's instruction of the same day. Awaiting his ratification (Manifest §6.3) together with Manifest v1.4 and Roadmap v1.6, which this ADR underpins. Blind Gate 2 review to precede it.
- **Model in force:** Fable 5.1, recorded per Gate Model Policy rule 14.
- **Amends:** nothing in the Reference Edition. Introduces Manifest §2.9 and Part VI (§§38–41).

## Context

On 2026-09-29 Francesco instructed the introduction of a second edition of
Aminds, **Aminds Fast**, in his words: it *"abbandona in maniera assoluta il
determinismo"*, it *"punta esclusivamente alle performance"*, and it must
answer *"quanto può essere veloce una emulazione A500 su RPI4 sfruttando al
massimo tutte le risorse hardware (4 CPU, GPU etc.)"*. The target remains
ARM64 through a HAL that implements the hardware interface. The Roadmap must
carry every milestone to *"State of the Art — Spaceballs gira in maniera
fluida e corretta su Aminds Fast"*.

Three facts of the record shape the decision:

1. **The Deterministic Temporal Parallelism track (R0485–R0494, R0499)
   closed five days earlier with Gate B**: the Reference machine's temporal
   structure does not admit multicore execution *under determinism*. Every
   candidate was either historically constrained (Class A), exact only under
   invariants nobody could measure without a released core, or economically
   unjustified. R0494 §5's last sentence handed the question back: *"Whether
   V0.2 opens the SMP Bring-Up release … is Francesco's."*
2. **That track produced a complete map of the machine** — participants,
   observers, slack, classification — which is precisely the design input a
   multicore decomposition needs once the exactness constraint is lifted.
3. **The Reference Edition is a working, board-validated, deterministic
   machine.** Anything that risks its determinism or its fidelity is
   forbidden by Manifest §4.4, §7.6 and Part IV.

The architectural question is therefore not *whether* to build Fast but
*where it lives, what it shares, and what it is measured against*.

## Decision

**D1 — Fast is an edition, not a mode.** Aminds has two editions (Manifest
§2.9): the Reference Edition (everything defined before v1.4) and the
Performance Edition. Fast is a distinct machine with its own priority order
(§39.2), not a configuration of the Reference.

**D2 — A separate tree that begins as a copy.** Fast's machine model lives
in `src/fast/`, created by copying `src/machine/` and diverging from there.
It is **never** a compile-time variant, flag or conditional path inside
`src/machine/`. The Reference tree does not know Fast exists.

**D3 — A shared, extended HAL.** `src/hal/` serves both editions. Fast's
needs — multi-core bring-up, inter-core signalling, GPU access — are built
into the shared HAL as ordinary HAL releases, verified there, and simply not
called by the Reference Edition. The HAL boundary discipline (§13.4, §14.4)
binds both.

**D4 — The Reference Edition is Fast's specification and oracle.** Fast does
not consult the Authorized Technical Ground Truth; it matches the Reference
Edition. Correctness is observable equivalence — frames and audio — at a
granularity and tolerance the Fast Foundation milestone defines, enforced by
a host harness that runs both editions on identical inputs (§40.4). Where
they disagree the Reference is right by definition, unless the disagreement
proves the Reference wrong against ground truth, in which case the Reference
is fixed first.

**D5 — One process, one identifier sequence, one repository.** Fast releases
use the same Gates, freeze and R-numbers, and state their edition in their
first line. Fast's milestones are a second Roadmap track that neither gates
nor is gated by the first.

**D6 — Independence.** The Reference Edition never depends on Fast. Fast may
be paused or deleted without a change to the Reference's tree, tests or
documents.

**D7 — Measurement discipline is constitutional for Fast (§41.3).** Every
performance figure names environment and class; host profiler points and
board capacity points are never converted into one another. This is the DTP
brief's §19 rule, promoted from a research-track convention to a Manifest
requirement because Fast will live and die by such figures.

## Alternatives Considered

**(A) A compile-time variant inside `src/machine/`.** Rejected. It would put
non-deterministic paths into the deterministic machine's source — the exact
hidden coupling Part IV forbids — and every Reference release would have to
prove it left the Fast paths untouched. §7.6 forbids experimental paths in
the validated platform.

**(B) A separate repository.** Rejected. The oracle (D4) needs both editions
buildable from one tree on the host to compare them on identical inputs; the
shared HAL (D3) would otherwise be duplicated or vendored; and the identifier
sequence, the register and the release process would split. Independence
(D6) is achieved by a separate *tree*, which gives everything a separate
repository would except the friction.

**(C) Start Fast from scratch, or from a third-party emulator.** Rejected.
From scratch discards a board-validated, correct machine model that the DTP
track has already mapped for exactly this decomposition; the copy (D2) is
the cheapest correct start. A third-party core is forbidden by the project's
third-party code policy — FatFs is the one admission and not a precedent —
and would break D4, since the oracle presumes the two editions agree on
semantics and differ only in execution.

**(D) Make the Reference Edition itself faster and multicore.** Rejected by
the record: the DTP track spent nine releases establishing that this cannot
be done under determinism, and Francesco has kept the Reference's
determinism and benchmark unchanged (2026-09-24). Fast exists so the
Reference does not have to change.

**(E) Fast as a Research activity (Roadmap §6), not an edition.** Rejected.
Research has no Gates, no Freeze and may be discarded; a machine that runs a
demo end to end on the board is a permanent engineering artifact with users.
One of Fast's milestones — GPU Presentation — *is* Research, because its
feasibility is genuinely unknown; the edition as a whole is not.

## Consequences

- **The Reference Edition is untouched.** Its identity (§2.8), values,
  architecture and Roadmap track stand as written; v1.4 adds carve-out notes
  that *point at* Part VI and change no sentence of Parts I–V in substance.
- **The DTP track becomes a design document.** R0492's graph, R0493's
  classification and R0494's proofs name the workers, their observers and
  their reconciliation points; Fast's milestones follow them directly.
- **The SMP Bring-Up release the DTP track could not justify is now
  justified** — by Fast, whose whole purpose needs it — and its first
  deliverable is the two measurements R0494 §5 named.
- **Correctness becomes cheaper to test and harder to define.** Cheaper: the
  oracle is a host harness against a machine that already exists. Harder:
  "the same frame" between two machines that are not cycle-aligned has no
  obvious meaning for mid-frame register effects, and defining it is the
  Fast Foundation milestone's first job — and the place where Fast is most
  likely to discover that "absolutely no determinism" still needs a frame
  boundary it can agree on.
- **Two trees of machine code will drift.** A Reference fix does not reach
  Fast automatically (§41.4). This is accepted: Fast's correctness is
  measured against the Reference's *output*, not its source, so drift is
  caught by the oracle, not by inspection.
- **Board time is the binding resource for Fast as much as for the
  Reference.** Every Fast performance claim needs the board (§41.3); the
  Roadmap places the board-dependent acceptance at the end, and the host
  oracle carries everything before it.

## Register

| id | item | owner / trigger |
|---|---|---|
| **F-R1** | The oracle's granularity and tolerance are undefined until Fast Foundation defines them; until then "correct" for Fast is a word, not a test | Fast Foundation; trigger: the milestone's first release |
| **F-R2** | GPU Presentation may be infeasible on bare-metal Pi 4 (V3D is undocumented at the level this project requires) | Research, §6; trigger: the research's own end |
| **F-R3** | `src/fast/` and `src/machine/` will drift; a Reference defect fixed after the copy is not automatically fixed in Fast | Fast track; trigger: any oracle failure whose cause is a Reference fix Fast never received |
| **F-R4** | The Reference Edition's track and the Fast track compete for one owner's board sittings | Francesco; trigger: a sitting that cannot serve both |
