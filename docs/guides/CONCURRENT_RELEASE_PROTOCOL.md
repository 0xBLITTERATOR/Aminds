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

Begin now: derive the next batch from the repository state, record the
dependency analysis, and proceed.
