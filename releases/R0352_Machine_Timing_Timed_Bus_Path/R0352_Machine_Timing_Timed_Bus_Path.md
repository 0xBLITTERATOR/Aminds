# Release R0352
## Machine Timing — The Timed Bus Path (design phase)

**Release ID:** R0352
**Status:** FROZEN (2026-08-23 — Host-Side validation confirmed on
Debian ARM64; ADR-0015 Accepted subject to Francesco's ratification).
Gate 1: specs/ complete (union item 12). Gate 2: two independent Fable
passes, PASS WITH CONDITIONS, 13-item union applied. Gate 3: **Opus via
`gate-new-mechanism-implementation`** per both reviews' recorded
decision — executed as recorded, first-run green (23,659 [PASS] on its
own clean build). Gate 4: independently re-run by the orchestrating
session in a clean out-of-tree build — **23,659 [PASS], 0 [FAIL], 117
banners, 0 warnings, rc 0** — plus a main-session spot review of
`am_bus_cpu_cycle`, `am_bus_instruction_boundary` and the split
`read32` path against the spec (rule-14 note: Gate 4's Sonnet default
was not available in-session — session on Fable by Francesco's CLI
choice; gap recorded in the state file). Gate 5: this freeze.
Bare-Metal Target Validation: not applicable (docs-and-host release;
`target/NOT_APPLICABLE.md`).
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9)
**Manifest Version:** 1.3 · **Roadmap Version:** 1.3
**Date opened:** 2026-08-23
**Configured model (No Magic, Sec 7.2):** repository pin `fable`
(fallback `opus`); session on `claude-fable-5[1m]` set by Francesco at
the CLI; `effortLevel: "xhigh"` per `~/.claude/settings.json` (the
xhigh/"Max" naming discrepancy flagged at R0326 remains open).

---

# 1. Purpose

Decide and record the timed bus path — the mechanisms ADR-0013
deliberately deferred: Memory's bus attachment, the grant loop, the
executing machine step (clauses (ii)–(iii)), the boundary charge, and
obligations (a)–(i). This is the milestone's remaining architectural
component; the instruction-timing data rollout it depends on completed
at R0351 (1,164/1,164 rows publishing).

# 2. Deliverables of this phase

- `docs/gate0_bus_path_design_record.md` — the evidence base: the
  obligation inventory, three code-level findings (the wiring-pointer /
  cross-instance-memcmp collision; the `const` usage measurement; the
  absence of a STOP state), and the primary-source transcriptions (the
  32-bit word order settled by the UM's own text; H-6's Appendix B
  limits; H-3's parity from Figure 6-9's structure).
- `docs/adr/0015-timed-bus-path.md` — Proposed: 13 decisions, including
  the two-Release implementation split (R0352 bus path + clause (iii) +
  reset; R0353 poll + clause (ii) + STOP), three new registered items
  (X-C6, X-C7, X-P15), and the refined determinism contract.
- Gate 2: two independent Architecture Review passes
  (`gate-architecture-review` on Fable per the design-phase override;
  the second pass run blind per this project's established Gate 2
  practice), saved verbatim in this folder's `docs/`, with the merged
  condition set presented to Francesco for approval.

# 3. Scope as implemented

New: `am_bus.h/.c`, `test_machine_timed_bus.c` (124 checks),
`tests/check_bus_discipline.sh`. Modified: `am_memory.h/.c` (bus
attachment, timed six, storage sextet), `am_machine.h/.c` (bus member,
wiring, reset to cck 20, step clause (iii)), `am_chipset.h/.c`
(`am_chipset_tick` no-op hook), the two frozen suites' disclosed
revisions, CMakeLists.txt. **Zero diff on `am_cpu.h` AND `am_cpu.c`** —
the CPU is wired without one line of CPU change, which is the whole
point of ADR-0013's C3 direction. Notable Gate 3 findings, recorded in
`docs/README.md`: the X-C6 worked-example substitution (H-8's
`MOVE.L (xxx).L,(xxx).L` illustration has no dispatch row — corrected
in ADR/record/state file); and the **once-per-scanline spontaneous
parity re-phase** — PAL's odd 227-CCK line length makes the even-slot
grid re-phase at every line boundary, so an uncontended straight-line
program pays one wait CCK per line: historically-shaped behaviour
emerging from the model, inside H-2/H-3's declared event-accuracy
class, relevant to the Visual68000 track.

# 4. Resumption point

If this phase is interrupted: read the Gate 0 record, then ADR-0015,
then the Gate 2 reviews in `docs/` (if present); the milestone state
file's "Next Atomic Action" names the exact next step.
