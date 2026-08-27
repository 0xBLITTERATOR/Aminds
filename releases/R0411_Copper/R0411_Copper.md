# R0411 — The Copper

**Status:** FROZEN — **Date:** 2026-08-28 — **New ADR:**
ADR-0027 (the Copper: the second DMA participant).

The first guest-programmable agent: lists in chip RAM, MOVEs through
the ratified register classes, WAIT/SKIP against R0409's beam,
fetches through R0410's threaded storage view — and, as of rev 2,
honestly the arbiter's SECOND real competitor on the even class
(rev 1's "no bus change" headline was the artifact of a reversed
parity, retracted at Gate 2). Single release; Gate 3 on Opus per
rule 13, restated against the enlarged scope.

## Gate history

- **Gate 0 (2026-08-29):** research record F-CP1…F-CP9, sweep shown
  first; TWO source conflicts found at Gate 0 (SRC-2's
  irreconcilable destination ranges; the COPEN/COPER label
  misprint) — the discipline catching them before design, for the
  first time in the milestone.
- **Gate 1 (2026-08-29):** ADR-0027 + design; the five questions
  decided; COPINS read before deciding (a dummy address — not
  claimed).
- **Gate 2, first attempt (2026-08-29): FAIL — five blockers, two
  grave.** The comparison mask zeroed VP7, which four primary
  passages make UNMASKABLE (no VE7 exists; the manual's own sample
  list fired at line 22 instead of 150 — verified by the reviewer's
  execution); the Copper's parity was REVERSED (rev 1 kept half of
  node0048's outlier sentence — the Copper belongs on the EVEN
  class, per F-13's whole resolution, node012B's joint lockout, and
  Figure 6-9's own box label already transcribed in our code);
  CC-18's halt rested on a truncated quote (the sources gate the
  WRITE — inverted to suppress-and-continue); the manual's own
  startup strobes COPJMP1 with a READ (the strobe class now fires
  on any access — a declared memory-decode change); the MOVE's
  offset→select decode had no home (now chipset-owned, one
  spelling, memory delegating). **The reviewer recommended the
  return to Gate 1 with the parity settled first — taken**: rev 2
  is that rework, and the release grows honestly (the Copper is
  the arbiter's SECOND real competitor; `steal_wait` widens by
  declared §24.2 redefinition; "changes nothing" is retracted).
  Report archived.
- **Gate 2, re-attempt (2026-08-28): PASS WITH CONDITIONS.** Both
  grave blockers verified fixed by independent execution (the
  corrected mask against every manual listing — line 150, line 255,
  node005B's loops, the stop idiom against the $FFE2 ceiling; the
  even parity against the code's own data — every even CCK is
  grid-FREE). Twelve conditions, all text — the weightiest (NF-1):
  rev 2's four CORRECT decisions jointly RETIRE R0410's
  bounded-denial guarantee (a zero-PC runaway of suppressed MOVEs
  starves the CPU forever, faithfully — re-armed each frame by the
  VB reload since cop1lc is also 0) and the ADR claimed the
  opposite; now stated honestly with its §24.3 row, the am_bus.c
  comment/assertion amendments declared, and group 9 asserting the
  truth. Plus: the contradiction line deleted; Alternative (D)
  ADOPTED on the record; the complete two-direction decode
  interface; the read-strobe's const-path mechanism declared on the
  CIA precedent; the suppressed MOVE's 4 CCK sourced; the node005B
  skip vector written from the encoding (VP≥254, the manual's
  comment loose); the twice-printed "odd cycles" sentence and
  node002B's own "S" column recorded; the hires lockout vector; the
  R0410 regression check SHOWN. All applied. ADR-0027: **Accepted
  subject to ratification**.
- **Gate 3 (2026-08-28, Opus via `gate-new-mechanism-implementation`,
  rule 13):** implemented per spec S-1..S-6, no deviations. The
  §24.3 unbounded-denial hazard DEMONSTRATED on day one:
  `test_agnus_skeleton.c`'s existing DMACON writes enable COPEN over
  zeroed chip RAM and hung the suite exactly as the ADR predicted
  (measured: zero free even slots in 2000 CCK) — repaired with the
  manual's own stop idiom (`park_the_copper`, WAIT $FFFF,$FFFE; the
  suite's 111 checks unchanged). `test_copper.c`: nine groups, 126
  checks, the manual's own listing vectors detecting the rev-1 mask
  defect by construction. Three test-authoring bugs found and fixed
  by the implementer, recorded in its report (two wake-instant
  vectors first written against the following MOVE's landing; one
  vacuous wrap assertion); one CMake echo-quoting bug. Process
  disclosure, recorded honestly: the acceptance tests were DEFINED
  before implementation (design §6, binding via spec S-5 at Gate 2)
  but the test FILE was written after the code; every expectation is
  derived from the manual's printed listings, never from the
  implementation, and each group-4 vector names what the withdrawn
  rev-1 formula produced instead.
- **Gate 4 (2026-08-28, independent confirmation by the orchestrating
  session):** `verify` re-run: **26,425 PASS / 0 FAIL** (26,299 +
  126; a per-suite comparison shows exactly one changed line — the
  new suite). `check_bus_discipline.sh` all three checks PASS (the
  Copper fetch path uses `am_memory_storage_read16` only).
  Inspected by diff: the `am_bus.c` bounded-denial comment REPLACED
  (the retired claim survives nowhere as a statement about the
  loop); `test_bitplane_dma.c` numerically untouched (text of two
  assertions and one comment amended to scope the old claim to the
  fetch engine, which is what they ever tested). Three implementer
  decisions ADJUDICATED AND ACCEPTED: (1) the `park_the_copper`
  repair — the manual's own idiom, minimal, count-preserving; the
  ADR's §24.3 row upgraded to "demonstrated"; (2) the decode lookup
  carries FIVE classes (NONE/READ/WRITE/BEAM/STROBE), the
  SET/CLR-vs-direct split staying inside `am_chipset_custom_write`
  where its only consumer lives — within spec S-2's binding
  enumeration, recorded against ADR D4a's looser six-attribute
  parenthetical; (3) CC-7's scoped exception for the strobe class —
  sourced (F-CP12 any-access) and carried by the convention's own
  rationale, now recorded in the ADR and the live register. Findings
  pinned: the wake-up claims the SATISFYING colour clock itself
  (at-or-after = at, because the composite changes only at even
  hpos — asserted in group 4); `cop_pc` reuses `AM_CHIPSET_BPL_PT_MASK`
  (the chip space's own 18:1 field, per the ADR's "BPLxPT's exact
  shape" — renaming would be refactoring §6.5 forbids).
- **Gate 5 (2026-08-28): FROZEN.** Two-commit pattern; ADR-0027
  awaits Francesco's ratification.
