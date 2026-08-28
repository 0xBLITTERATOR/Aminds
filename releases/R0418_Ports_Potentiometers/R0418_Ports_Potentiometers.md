# R0418 — Ports/Potentiometers

**Status:** OPEN, at Gate 2 (attempt 2) — **Date opened:**
2026-08-28 — **New ADR:** ADR-0033 rev 2 (Proposed) — **Amends:**
ADR-0028 C-13 (in-place annotation, pending ratification) — the
Paula phase's LAST release.

## Scope

The seven controller-port selects; the pot per-line counter machine
with a profile-keyed discharge window and a crossing-count seam; the
four full-8-bit quadrature counters with Figure 8-2's decode; the
four-bit bidirectional I/O port read as a wired AND at the pin, with
the pull-up button idiom that makes the right and middle mouse
buttons readable. No interrupts, no DMA, no arbiter surface, no CIA
content, no light-pen trigger.

## Gate history

- **Gate 0, rev 1 (2026-08-28):** 48-node record. **Superseded** —
  see its own erratum: the sweep pattern omitted the mechanism's own
  names (`quadrature`, `trackball`, `mouse`, `POTGOR`) and missed
  node017F and node0181; sixteen titled on-topic nodes were
  dispositioned "front matter/untitled" without being read.
- **Gate 1, rev 1 (2026-08-28):** ADR-0033 rev 1, design, no
  `specs/`.
- **Gate 2, attempt 1 (2026-08-29): FAIL.** Two independent fresh
  reviewers — the primary Architecture Review (FAIL, six blockers)
  and the blind second ADR review (UNSOUND) — agreed independently
  on the three substantive model errors: POTGOR composed from the
  driven DAT bit rather than the pin (right and middle mouse buttons
  unreadable, Kickstart 1.3 included); JOYxDAT's low bits taken raw
  from the pins (an idle joystick reading as Left+Right pressed);
  the discharge window pinned at 8 lines as a convention over
  node010D's sourced "7 (NTSC) or 8 (PAL)". Both traced the errors
  to the same Gate 0 cause. Both reports are recorded in `docs/`.
- **Gate 0, rev 2 (2026-08-29):** 56-node swept union, every node
  opened, dispositions re-done from scratch, Family B section added,
  F-PT1…F-PT11.
- **Gate 1, rev 2 (2026-08-29):** ADR-0033 rev 2, design rev 2, and
  `specs/ports_implementation.md` (rev 1's §11.1 gap closed).
- **Gate 2, attempt 2 (2026-08-29): FAIL.** Both fresh reviewers
  again reached the same conclusion independently, this time on a
  SINGLE blocking finding: revision 2's CC-35 left the whole
  quadrature counter unchanged on a delta-2 pin sample, so a held
  forward-left or back-right — two of node0183's eight documented
  joystick directions — read as no direction pressed at all, and
  D1's own justification for having no previous-phase field was
  falsified. Both confirmed that revision 2 had genuinely repaired
  all three of revision 1's model errors and that the Gate 0 record
  was now sound; both said the release should NOT return to Gate 0.
  Majors alongside: D7 claimed a Copper write path that node0060's
  `*` column and `cop_move_allowed` both forbid; the §7.7 witness
  offset was left for Gate 3 to choose (a verbatim repeat of
  R0416's own Gate 2 finding B-9); the Gate 0 record still carried
  revision 1's convention numbers; the binding spec carried an
  unimplementable fragment; `am_chipset_init`'s obligation was
  unstated; Table 8-2 was made an acceptance vector despite the
  manual's own modulo-255 arithmetic; six acceptance surfaces were
  missing. Reports recorded in `docs/`.
- **Gate 1, rev 3 (2026-08-29):** ADR-0033 rev 3, spec rev 2,
  design rev 3, and targeted corrections to the Gate 0 record (the
  convention numbering, node0060's `*` column, SRC-10's third
  source, the pattern closure, the CIA-A fire-button conflict rowed
  for its future owner).
- **Gate 2, attempt 3:** in progress, fresh reviewers.

## §7.7 — the one amendment to a frozen suite

`tests/machine/test_serial_uart.c:513` asserts that $034 decodes
CLASS_NONE, as R0417's evidence that it claimed three registers
rather than a range. $034 is POTGO, which this release claims.
Justification for the amendment: the assertion's *point* — no
mirrors, no range-claiming — is preserved by re-pointing it at an
offset still unclaimed after R0418, with a comment naming R0418 as
the claimant. No historical behaviour regresses; a witness moves
because the map legitimately grew, which is the same shape as
R0416's witness move ($DFF008 → $DFF1F6).

## Instruments at open

Verify count before this release: 27,136 checks / 135 suites.
