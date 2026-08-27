# R0411 — The Copper

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-29 — **New ADR:**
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
- **Gate 2, re-attempt:** in progress.
