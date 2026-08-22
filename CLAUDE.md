# CLAUDE.md — Aminds

Project memory, auto-loaded at the start of every session in this
repository. This file bootstraps and guards; it does not restate the
Manifest. Where this file and the Manifest, Roadmap, or active
milestone state file disagree, they win (Manifest §11.1) — fix this
file, don't work around it.

## What this project is

Aminds is a virtual Amiga platform designed for the ARM64 bare-metal
platform family, with Raspberry Pi 4 as the reference target platform,
created to preserve the original computer experience through accurate
hardware modeling, disciplined engineering and historical software
compatibility (Manifest §2.8).

Current Roadmap scope (§12): historical reconstruction of the Amiga 500
OCS architecture on Raspberry Pi 4 only. ECS, AGA, Amiga 1200/4000, RTG,
PPC and other ARM64 platforms are explicitly out of scope until a future
Roadmap revision opens them.

## Start here, every session

Before any release work on this repository:

1. Read the active milestone's own persistent state file. **Currently:
   `MACHINE_TIMING_MILESTONE_STATE.md`** (Machine Timing milestone,
   Roadmap §9, opened 2026-08-22; `CPU_MILESTONE_STATE.md` is closed
   history kept for precedent). *Update this line when the active
   milestone changes.*
2. That file's own opening section names everything else to read
   (Manifest, Roadmap, ADRs, `CONCURRENT_RELEASE_PROTOCOL.md`) and how
   to resume. Follow it.
3. This repository operates under Francesco's standing COMPREHENSIVE
   AUTONOMY grant: once oriented, resume work without stopping to ask
   for confirmation between releases.

**The one named exception, with no exceptions of its own: actual
Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone. Never attempt it, never simulate having
done it, and stop and hand off cleanly when a release reaches that
step.**

This bootstrap covers CPU Architecture milestone release work. A
one-off question, exploratory Research (Roadmap §6 — no Gates, no
Freeze, may be discarded), or anything clearly outside the release flow
can be answered directly, without invoking the full chain above.

## Non-negotiables

These hold even under a compacted or partial context — they are the
backstop for when the full Manifest isn't in front of you mid-session.

- **Architecture before implementation** (§4.1): specification and
  design precede code, always.
- **No Magic** (§7.2): every behavior traces to a documented reason. No
  hidden compatibility hacks, no unexplained constants.
- **No Fabricated Knowledge** (§6.4): uncertain hardware behavior is
  investigated against the Authorized Technical Ground Truth (§4.3.1 —
  Amiga Hardware Reference Manual, ROM Kernel Reference Manuals,
  MC68000 Programmer's Reference Manual), never guessed.
- **Smallest Correct Change** (§6.5): no incidental refactoring inside
  a feature release.
- **Priority order when solutions conflict** (§7.3): Historical
  Fidelity → Architectural Correctness → Maintainability →
  Reproducibility → Performance → Development Convenience.
- **Authority order while a release is open** (§11.1): Manifest →
  Active Release Document → Approved Specifications → Acceptance Tests
  → Existing Implementation. Code never overrides an approved spec.
- **Architectural Authority** (§6.3): core architecture, repository
  structure, development philosophy, and HAL boundaries are never
  modified unilaterally. Propose, explain impact and alternatives, wait
  for approval.
- **Final authority** over architecture, Manifest content, and release
  approval rests with Francesco, always (Preface, *Human and AI
  Collaboration*).

## Where things live

- `Aminds_Development_Manifest_v1.3.md` — normative. The constitution.
- `Aminds_Strategic_Roadmap_v1.3.md` — non-normative. Milestone order
  and current scope.
- `CPU_MILESTONE_STATE.md` — resumption point for the active milestone.
  Large; read it, don't skim it.
- `CONCURRENT_RELEASE_PROTOCOL.md` — concurrent release batching
  (dependency gating, serialized integration, rollback) and the Gate
  Model Policy (which model runs which Gate — see below).
- `ADR-*` — architectural decision records, one per significant
  architectural choice.
- `RXXXX_ShortName/` — one folder per release: Release Document,
  `specs/`, `tests/` (`host/`, `target/`), `docs/` (validation evidence
  summaries). Release identifiers are sequential and permanent
  (§10.1) — never reused, even for an abandoned release.
- `.claude/agents/` — three subagents for Gate *escalation only*, never
  for the common case:
  - `gate-architecture-review` (Opus) — Gate 2, when Gate 0 already
    flagged genuinely new architecture or CPU state.
  - `gate-new-mechanism-implementation` (Opus) — Gate 3, same trigger,
    after Gate 2 passes.
  - `gate-deep-investigation` (Fable) — one specific Gate 3/4 finding
    that needs primary-source investigation, not a whole Gate.

  Invoke these explicitly by name. They are not auto-triggered by
  description-matching (Gate Model Policy, rule 14).

## Model policy in one line

Default Sonnet for every Gate of every release. Escalate only when
Gate 0's own dependency analysis finds genuinely new architecture or
CPU state — decided once, not re-decided per Gate. Full policy and
reasoning: `CONCURRENT_RELEASE_PROTOCOL.md`, section "Gate Model
Policy."

## Machine Timing milestone — design-phase model override

Francesco has determined that the Machine Timing milestone (Roadmap
§9 — reconstructing deterministic historical timing and interleaving
it with the CPU model, DMA, and bus arbitration) is the most
architecturally complex and highest-risk phase of the project to
date. This overrides the Gate Model Policy's Sonnet/Opus default
(`CONCURRENT_RELEASE_PROTOCOL.md`, rules 11-13) for that milestone's
own **design phase only** — research, architecture design, technical
specification drafting, and this phase's own approval review (i.e.
everything up to and including Gate 2's Architecture Review verdict):

- **Primary model: Fable, effort Max**, for every step of research,
  design, technical specification, and approval review during the
  Machine Timing milestone's design phase. This user's own
  `~/.claude/settings.json` already forces `effortLevel: max`
  globally — confirm Max effort is actually in effect for the work at
  hand rather than assuming it silently, per the No Magic Principle
  (Manifest §7.2).
- **Fallback: Opus, effort Max**, used only once Fable is confirmed
  unavailable for the work at hand (rate-limited or otherwise
  inaccessible) — never substituted pre-emptively. Record the
  fallback and its reason explicitly in whatever artifact the
  design-phase step produces (Gate 0 notes, the Gate 1 Technical
  Specification, or the Gate 2 Architecture Review) — no silent model
  switch, mirroring the Gate Model Policy's own rule 14.
- **Mechanism:** for design-phase work the orchestrating session runs
  directly (Gates 0-1, per rule 15's protocol-level mechanism), run
  `/model fable` before starting, falling back to `/model opus` only
  under the condition above, and switch back to the session's normal
  default once the design-phase step is done. For Gate 2's Architecture
  Review, invoke the `gate-architecture-review` subagent with an
  explicit `model: fable` override (falling back to `model: opus`
  under the same condition) — see that file's own "Machine Timing
  milestone override" section for the exact wording. The
  `gate-deep-investigation` subagent carries the same override for its
  own use during this milestone's design phase; see that file.
- **Scope boundary:** this override applies only to the phase named
  above, and only to Gates 0-2. `gate-new-mechanism-implementation`
  (Gate 3) is deliberately NOT included: unlike research, design, and
  specification, implementing an already-approved design is the same
  mechanical shape whether or not the design phase that preceded it
  ran on Fable, and the Gate Model Policy already trusts Opus with
  Gate 3 for every other escalated release. Whether a Machine Timing
  release's own Gate 3 also needs Fable/Opus is a decision for that
  release's own Gate 2 Architecture Review to make explicitly and
  record — the same per-release, evidence-based discipline rule 10
  and rule 14 already require — not a blanket decision made here in
  advance for the whole milestone. Gate 4 acceptance testing and Gate
  5 freeze for Machine Timing releases follow the Gate Model Policy's
  ordinary rules (Sonnet by default, Opus escalation per rule 13)
  unless Francesco extends this override explicitly. None of this
  changes anything about the CPU Architecture milestone's own model
  policy above.

## Build & validation

Do not assume a build/test invocation. CMake is in use
(`CMakeLists.txt` at the repo root), and exact targets/commands have
evolved across releases. Check `CMakeLists.txt` and the most recent
frozen release's own test-running notes in `CPU_MILESTONE_STATE.md`
before running anything — prefer whatever a recent release already
used successfully over guessing a new invocation.
