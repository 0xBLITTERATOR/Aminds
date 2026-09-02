# Gate 2 — Architecture Review (attempt 1) — R0425 / ADR-0035

**Reviewer:** Opus 4.8 (`gate-architecture-review`), blind/independent.
**Date:** 2026-09-02. **Verdict: FAIL with bounded remediation** — the
architectural thesis endorsed and to be preserved intact; the ADR and
Gate 0 record defective on completeness. Machine Timing Fable pin
closed; ordinary Opus default.

## Endorsed (preserve through remediation)

The two-word prefetch queue; the level-1 tail-placement model with
cycle-exact deferred to Visual68000; reset fill; control-flow flush/
refill; instrument preservation. §6.4 (No Fabricated Knowledge) passes
cleanly — the "n includes instruction fetch" quote is verbatim
(`um_section8.txt:1`, `um.txt:45`); the pipe mechanism is confirmed
absent for the plain 68000 (prefetch appears only in 68010 contexts);
the Toshiba patent is correctly rejected, not cited; the IRC/IR/IRD
claim is honestly weighted secondary-confirming. Priority order (§7.3)
respected; layer boundaries clean (§14.3/§15.6 — verified `am_bus.c`
classifies denials by hpos parity + Agnus/Copper claims only, no
prefetch leak).

## Blockers (fixed 2026-09-02, this remediation)

- **B1 — incomplete blast-radius sweep.** Gate 0 called the family
  "complete" but a full-repo sweep finds it is not: add X-P1,
  X-P2–X-P6, X-P13 (21 forms), X-P15 to the named X-P8/9/10/11/16 +
  X-C1. → *Fixed:* full sweep + per-member disposition in the Gate 0
  record; ADR Amends header and Decision 5 and the Release Doc table
  all list the complete family; "complete" retracted.
- **B2 — Decision 4 omitted the SR-change refill trigger** that
  `am_cpu.c:1242` documents (MOVE to SR refills; X-P13). → *Fixed:*
  Decision 4 adds MOVE-to-SR ×12 and ANDI/ORI/EORI-to-SR ×3; notes
  MOVE-to-CCR does not refill; flags the CCR-form cause as a Gate 3
  item.
- **B3 — X-P16 overclaim.** The interrupt cell reaches (4/3), not the
  printed (5/3); the IACK read stays X-C7/ADR-0012/H-6. → *Fixed:*
  Amends header + Decisions 4 and 5 mark X-P16 PARTIAL; "toward EXACT"
  scrubbed for cells that will not reach EXACT this release.

## Major (resolved in the ADR/spec)

- **M1 — prefetch-fault composition (X-P6 / address-error mid-prefetch).**
  → *Fixed:* new Decision 8 — faulting prefetch composes through the
  ADR-0010 entry, attributed to the refilling instruction; X-P6 stays
  PARTIAL (X-C2 pre-fault convention holds); H-8 residual if the path
  cannot carry it.
- **M2 — DBcc counter-expired is a quirk, not a generic flush.** →
  *Fixed:* Decision 4 states the 3rd read is instruction-specific for
  Gate 3.
- **M3 — complete the discharge mapping; RTR dual status.** → *Fixed:*
  Decision 5 maps every member (EXACT / instruction-specific /
  PARTIAL / Gate-3 item) and handles RTR as both X-C5 + X-P13.

## Minor (Gate 1 spec conditions, applied)

- **m1** Decision 7 now names long-instruction tail-placement lateness.
- **m2** Decision 9 states TAS/RMW orthogonal (DS-2 scope) + STOP
  resumption.
- **m3** Decision 1 tightened: 2-word queue = IR+IRC; IRD = decode reg.
- **m4** Decision 3 notes it discharges X-P15 and its ADR-0013 C(i) /
  ADR-0015 reset-cost relation.

## Disposition

All conditions applied to `docs/adr/0035-cpu-prefetch-queue.md`,
`docs/research_gate0.md`, and the Release Document. A Gate 2 re-attempt
follows on the corrected artifacts before Francesco's ratification.
