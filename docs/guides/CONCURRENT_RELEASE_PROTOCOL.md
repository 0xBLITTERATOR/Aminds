# Aminds — Concurrent Release Execution (CPU Architecture milestone)

Read, in this order: the Aminds Development Manifest v1.3, the Strategic
Roadmap v1.3, the ADRs, and CPU_MILESTONE_STATE.md. Then resume work under
the standing COMPREHENSIVE AUTONOMY grant, with the following addition to
the CPU Architecture Release Optimization Protocol already in force.

## Concurrent Release Extension

You may plan and implement MULTIPLE releases concurrently, under these
non-negotiable rules:

1. **The release system is unchanged.** Every release individually passes
   Gates 0–5, keeps its own RXXXX_ShortName folder, its own specs, tests,
   validation evidence and freeze commit, and satisfies the unchanged
   Definition of Done. Nothing in this protocol alters governance,
   validation, ADR, or documentation requirements.

2. **Single-milestone boundary.** All concurrently open releases must
   belong to the currently active Roadmap milestone (CPU Architecture).
   Never open a release from a later milestone, and never let future
   roadmap items influence current scope.

3. **Dependency gate at planning time.** Before opening a concurrent
   batch, derive from the actual repository state a dependency analysis:
   two releases may run concurrently ONLY if

   - neither builds on the other's unfrozen artifacts ("Freeze Before
     Progress" applies between them — their common foundation must be
     already-frozen releases only);
   - neither introduces genuinely new architecture or new CPU state the
     other would need (new mechanisms stay singleton releases, per the
     existing protocol);
   - their touched regions do not overlap. This is verified, not
     eyeballed: at Gate 0, each release in the batch DECLARES the exact
     regions it will touch — handler blocks and opcode rows in
     `am_cpu.c`, opcode constants, test files, `CMakeLists.txt` lines —
     and the batch opens only if the declared sets are pairwise disjoint
     (append-only additions to a shared file count as disjoint only if
     they target separately declared, non-adjacent insertion points).

   The declared regions and the pairwise check are recorded in each
   release's Gate 0 notes as evidence, not as narrative.

4. **Sequential IDs, serialized integration, fail-stop queue.** Assign
   RXXXX identifiers in sequential order at batch opening. Implement
   concurrently (separate worktrees or subagents), but INTEGRATE AND
   FREEZE STRICTLY SERIALLY in ID order: merge one release, run the FULL
   test suite, complete its Gate 4–5, freeze, then integrate the next.
   Cross-file opcode-collision checks and canary-opcode corrections are
   re-verified at each integration, not only at implementation time.
   **A full-suite failure after a merge halts the ENTIRE integration
   queue**: no later release may be integrated on top of unfrozen code
   ("Freeze Before Progress" applies at integration exactly as it does
   between releases). Either fix the failing release within its own
   scope and freeze it, or revert its merge and return the integration
   branch to the most recent frozen release (Roadmap Sec. 10, Rollback)
   before the queue may advance. If the fix expands the release's
   declared regions, re-run the pairwise disjointness check of rule 3
   against every not-yet-integrated batch member before the queue
   advances; any member that now overlaps is re-implemented on the
   updated base or abandoned per rule 5.

5. **Identifier retirement.** Release identifiers are permanent and
   never reused (Manifest §10.1). If a batch member is abandoned at any
   point after its ID is assigned, that ID is RETIRED: it keeps its
   identity, is recorded in CPU_MILESTONE_STATE.md with a one-paragraph
   note stating what it was and why it was abandoned, and is never
   reassigned to a different objective. Later releases keep their
   already-assigned IDs; gaps in the frozen sequence are acceptable and
   self-documenting.

6. **Token-efficiency sizing.** Size each release per the existing
   optimization protocol: batch aggressively where every pattern is
   already proven (established MASK/MATCH shapes, reused CCR formulas,
   reused fallible-operation counts), keep small isolated releases for
   anything genuinely new. Prefer fewer, better-scoped concurrent
   releases over many tiny ones: shared context (this state file, the
   Manifest, the relevant reference handlers) is loaded once per batch,
   not once per release. A typical batch is 2–4 releases. Be explicit
   about what this buys: with integration serialized, the gain is in
   shared context loading and concurrent implementation — freeze
   throughput itself remains sequential by design.

7. **State file discipline.** Update CPU_MILESTONE_STATE.md once per
   freeze, in ID order, exactly as today. The "Next Atomic Action"
   section may now describe a batch — its members, their declared
   regions, and the dependency analysis — instead of a single release.

8. **Batch rollback record.** If an entire batch is reverted, the state
   file records the batch, the reason, and the frozen release the
   repository returned to. Reverted work may be re-proposed later only
   as NEW releases with NEW identifiers; the retired IDs stand per
   rule 5.

9. **Unchanged stop conditions.** Do not stop between releases or
   batches. Stop only at 100% milestone completion, at an actual
   bare-metal Raspberry Pi 4 validation step, or on a genuinely
   insurmountable blocker. Bare-metal target validation remains
   Francesco's alone.

This extension is scoped ONLY to the CPU Architecture milestone and
expires with it, together with the protocol it extends. Extending it to
future milestones requires Francesco's explicit approval, evaluated once
this milestone completes.

## Gate Model Policy

Extends the Concurrent Release Extension above with a policy for model
selection across Gates 0–5. This policy does not change what each Gate
requires (Manifest Part V); it only decides which model executes it.

10. **One model decision per release, made at Gate 0.** Model selection
    is not re-decided at each Gate. It is made once, as part of Gate 0's
    existing scope and dependency analysis, and recorded in that
    release's Gate 0 notes alongside the dependency analysis rule 3
    already requires. The decision holds for every Gate of that release
    unless a Gate 4 finding triggers the single exception in rule 13.

11. **Default: Sonnet, for every Gate, for every release.** Sonnet is
    the default model for Gates 0 through 5 of any release that reuses
    an established pattern — proven MASK/MATCH shapes, reused CCR
    formulas, reused fallible-operation counts, a direct reference
    handler to derive the specification from. This is the common case:
    per this project's own history, the large majority of releases are
    exactly this, and no model switch occurs across any of their Gates.

12. **Batches are always Sonnet, by construction.** Every member of a
    concurrent batch (rule 3 above) is, by that rule's own definition,
    a release that introduces no genuinely new architecture or CPU
    state. No batch member is therefore ever eligible for escalation
    under rule 13. This is not a separate restriction; it follows
    directly from rule 3, and is stated here only to remove any
    ambiguity between the two policies.

13. **Escalation: decided once at Gate 0, applied across Gates 2–4.**
    A release escalates away from the Sonnet default ONLY when Gate 0's
    own dependency analysis concludes the release introduces genuinely
    new architecture or new CPU state (the same finding that, per rule
    3, already forces it to be a singleton release, never a batch
    member). When that finding is made:
    - Gate 2 (Architecture Review) and Gate 3 (Acceptance Tests +
      Implementation) run on **Opus**.
    - If Gate 3 or Gate 4 then surfaces a finding that is not merely a
      new pattern but a genuinely subtle question of machine behavior —
      the kind of finding the Manifest's Authorized Technical Ground
      Truth (§4.3.1) would require investigating against primary
      documentation rather than resolving by pattern-matching — the
      release may escalate further to **Fable** for that finding only,
      with the reason recorded in the release's own documentation
      (Gate 4 validation notes, or an ADR if the finding rises to that
      level).
    - Gates 0, 1, and 5 stay on Sonnet even in an escalated release:
      planning, specification transcription, and freeze are the same
      mechanical shape regardless of how hard Gate 2/3/4 turn out to
      be.

14. **No silent escalation.** A model switch away from the Sonnet
    default is never inferred from a Gate's own content mid-Gate. It is
    either the Gate 0 decision (rule 13) or an explicit, documented
    Gate 4 finding (rule 13's second bullet). This mirrors the
    Manifest's No Magic Principle (§7.2): the model in use for a Gate
    must be as traceable to a documented reason as any other
    engineering decision.

15. **Mechanism.** Two implementations are available and may be used
    together:
    - **Protocol-level (default):** the acting Claude Code session runs
      `/model sonnet` (or the already-active default) at Gate 0 and,
      only for an escalated release, `/model opus` before Gate 2 and
      back to `/model sonnet` before Gate 5. This is the ONLY mechanism
      for the non-escalated common case — no model switch at all occurs
      across Gates 0–5 for a Sonnet-default release, so its cache stays
      warm end-to-end.
    - **Subagent-level (escalated releases only):** the subagent
      definitions `gate-architecture-review` (Opus), `gate-new-
      mechanism-implementation` (Opus), and `gate-deep-investigation`
      (Fable) may be invoked explicitly by name at Gate 2, Gate 3, or
      on a specific Gate 3/4 finding, instead of switching the main
      session's own model. This keeps the orchestrating session's cache
      and model untouched, at the cost of the subagent's own cold
      5-minute-TTL cache for that Gate. Prefer this when the main
      session is mid-batch on other concurrent releases and a model
      switch there would be more expensive than a subagent's cold
      start.

    Neither mechanism is invoked automatically by a hook or by
    description-matching. Rule 14 requires the escalation to be a
    documented decision, and Claude Code has no mechanism to switch a
    session's own model from a hook; a subagent's `description` field
    is therefore an invitation to delegate deliberately, not a trigger
    to rely on.

Begin now: derive the next batch from the repository state, record the
dependency analysis and the Gate Model Policy decision, and proceed.

---

## Gate ordering for new-architecture ADRs

**Rule (origin: R0398, carried here at R0400).** For a release whose
ADR introduces genuinely new architecture, **the independent Gate 2
review pass precedes the freeze.** Not "before ratification" — before
Gate 5.

**Why this needed stating.** R0394 froze with only a self-review, and
R0395 built on it, before any independent architecture review existed.
ADR-0015, 0016, 0017 and 0018 each had two independent passes *before*
ratification; ADR-0020 had none until after freeze. The review that
eventually ran said so itself and made it a finding.

The cost is not hypothetical. Freezing ahead of the pass **narrows what
the pass can recommend** — a reviewer looking at frozen code with a
dependent already shipped is choosing among repairs, not among designs.
It also meant that release's one design-changing finding was raised and
resolved by the same session that had proposed the design, which is the
single thing a second pass exists to prevent.

**What this does not change.** Gate 2 escalation criteria are unchanged
(see the Gate Model Policy above): a proven-pattern release still needs
no independent pass at all. This rule governs only releases that Gate 0
has flagged as introducing new architecture or new CPU state — the same
trigger that already decides model escalation.

**If the pass cannot be obtained** — no reviewer available, or the
session cannot arrange one — the release does not silently proceed to
freeze. It either waits, or freezes with the gap recorded as a rule-14
deviation **in the ADR itself**, naming what was not done. R0394 did
record its missing pass; what it did not record was that freezing ahead
of the pass was itself the deviation. Both go in.
