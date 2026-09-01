# R0418 — Ports/Potentiometers

**Status:** **FROZEN — Gate 5, 2026-08-29, on Francesco's approval.**
Per §11.2 this release's artifacts are never edited again. Gate 2 was
closed by his ratification of ADR-0033 rev 4 and the ADR-0028 C-13
amendment; the same approval confirmed the START carry-forward
amendment to spec §3 and ADR D2 that the post-ratification
implementation check forced.

**What this release cost, recorded at the freeze because it is the
most expensive release of the milestone so far:** four Gate 2
attempts, three of them failed, each finding a defect that would
have shipped visibly broken behaviour — and then, after ratification,
two MORE blocking defects in code already written. Every one of the
first three repairs introduced a new defect the next review caught.
The pattern that finally broke it was not more review: it was
writing acceptance tests that assert what they claim (three of this
release's suites were vacuous when first written) and mutation-testing
them against the actual bug. — **Date opened:**
2026-08-28 — **New ADR:** ADR-0033 rev 4 (Proposed) — **Amends:**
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
- **Gate 2, attempt 3 (2026-08-29): FAIL / SOUND WITH CONDITIONS.**
  The two reviewers diverged on severity for the first time, and
  agreed on everything that mattered: the quadrature model is
  correct (the blind reviewer verified all 16 transitions and all
  eight of node0183's directions, pressed and released), the Gate 0
  record's substance is sound, and the release should NOT return to
  Gate 0. The blocking finding was that the video-standard read sat
  in the POTGO write handler, where `am_chipset_custom_write` has no
  `timing` in scope and can be given none. Alongside: the C-13
  clause existed in two disagreeing copies and was
  self-contradictory over JOYTEST; the Gate 0 record still named a
  live convention number for a retired convention and had
  dispositioned 2 of the 20 nodes its own closure sweep returned;
  two acceptance suites were wrong (one vacuous, one asserting a
  difference correct code does not produce); five residuals lacked
  owners or triggers; and **Figure 8-3 — the gate-level schematic of
  the quadrature decode — had never been opened at any of three
  Gate 0 passes**, because no text sweep can reach a figure node.
  Reports recorded in `docs/`.
- **Gate 1, rev 4 (2026-08-29):** ADR-0033 rev 4, spec rev 3, design
  rev 4, Gate 0 record rev 3, and the C-13 clause reduced to one
  wording applied in both ADRs. Protocol rule **A-iv-quater**
  installed in `docs/guides/GATE0_RESEARCH_PROTOCOL.md` — follow the
  links out of USED nodes and open every figure, because text-pattern
  completeness cannot reach an image.
- **Gate 2 (2026-08-29): CLOSED by Francesco's ratification.** He
  ratified ADR-0033 rev 4, the ADR-0028 C-13 amendment, and R0418 as a
  whole. Attempt 4's two reviewers had terminated on an account limit
  without running, so **rev 4 reached Gate 3 unreviewed** — recorded
  because it is the one thing the ratification does not supply, and
  because all three prior repairs had introduced a defect the next
  review caught. An implementation-check review runs alongside Gate 3
  and cannot block a ratified release.
- **Gate 3 (2026-08-29):** implemented in `am_chipset.c`/`.h` — nine
  fields, seven decode rows, three seams, one per-line stage, the
  §7.7 witness re-pointed to $1F8. `tests/machine/test_ports.c`
  written: fifteen suites, and the two defects that failed attempts 1
  and 2 are asserted BY NAME (the pull-up button read, and both
  same-pair diagonals pressed and released).
- **Gate 4 (2026-08-29):** full `verify` green — **27,268 checks**.

  **The suite caught a real off-by-one in the implementation**, which
  is what it is for. START was consuming a line boundary *before* the
  discharge window, so full scale landed 263 boundaries after the
  write instead of 262 — and the 262 − 7 = 255 identity that the whole
  profile-keyed-window decision rests on would have stopped being true
  of the model. Fixed: the boundary that applies START *is* the
  window's first line, which is what node010D's "the first 7 (NTSC) or
  8 (PAL) horizontal display lines" means, counted from the start of
  the conversion. A second test defect was mine too — a fixed 227-CCK
  step drifts on NTSC, where 131 lines are 228.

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

## Figure 8-3, read at last

Decoded and read for revision 4 (node02E5, linked from node0183):
per axis, an **inverter** and an **XOR gate** wired from the pin pair
into the two low cells of the counter, under "MOUSE 0 Y counter /
MOUSE 0 X counter, JOY0DAT DFF00A read only", with "JOY1DAT DFF00C is
wired similarly". It is independent structural confirmation of
D1 = NOT VQ, D0 = V XOR VQ and of D3's central claim that the low two
bits are combinational from the pins rather than a stored sample.
Three Gate 0 passes missed it; it vindicated the model rather than
contradicting it, which is luck, not method — hence A-iv-quater.

## Instruments at open

Verify count before this release: 27,136 checks / 135 suites.
