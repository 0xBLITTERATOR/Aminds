# R0427 (Denise playfield) — Gate 0 research record

**Status:** KICKOFF 2026-09-03 — research in progress. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md` (Family A completeness; Family
B source weighting; A-iv-quater figures by link-following). **Milestone:**
Custom Chipset — Denise is the last component of the order, and this
is the first release of the Denise phase (release cut: see the release
document and the decision below).

**Model in force for this step:** the session model — no project pin
exists (`.claude/settings.json` carries a `permissions` block only).
The Gate Model Policy's escalation is decided below (Dependency
analysis) and applies to Gates 2 and 3.

## Scope researched

Denise's playfield pipeline on the A500's OCS Denise (8362): how the
six bitplane data latches become serial pixel streams (the
parallel-to-serial shift registers and what loads them), the pixel
clock in each resolution, the horizontal display window (DIWSTRT/
DIWSTOP's horizontal halves and their resolution), BPLCON1's playfield
scroll, BPLCON0's display-mode bits as Denise reads them (HIRES, BPU,
HOMOD, DBLPF, COLOR, GAUD, ERSY, LACE's Denise-side effect if any),
BPLCON2's playfield-priority bit, the 32 colour registers and the colour
lookup including extra-half-brite and hold-and-modify, the border, what
is displayed when bitplane DMA is off or the window closes, and which
of these registers take effect mid-line. Also: which effects are
machine-visible (the Gate 2 publication-boundary facts, Exec v1.4
§18.3) — collisions and priority are R0428/R0429's, but Gate 0 must
name the register-level facts now.

## Inherited items positioned for this release

- **F-SP11's partial order (R0412)** — serializer/merge first; priority
  and collisions after; colours with the serializer; DMA-off bar =
  serializer + CC-20's gate-off freeze. The release cut honours it.
- **Sprite stored-not-consumed state** (`spr_armed`, HSTART, ATT,
  SPRxDATA/DATB) — consumed by R0428, not here.
- **The $DFF180 witness** (`test_agnus_skeleton.c:1072`) — retired to
  the permanent-witness convention when COLOR00 becomes live.
- **BPLCON0's stored-not-consumed bits** (HOMOD, DBLPF, COLOR, GAUD,
  LPEN, LACE, ERSY — ADR-0026 D1) — the Denise dowry; each gets a
  disposition here.
- **DIWSTRT/DIWSTOP horizontal halves** stored since R0410 — consumed
  here.
- **BPL1DAT–BPL6DAT** ($110–$11A, CPU-writable landing latches) — the
  serializer's input.
- **I-6 / LACE** — interlace timing is its own release; noted.
- **CC-20's gate-off freeze** (sprites) and ADR-0026's "DMA-off
  vertical bar (the last-fetched line kept displaying)" — the display
  of stale BPLxDAT is this release's.
- **Exec v1.4 §18.3 + Annex Reactivity §A.1** — advisory inputs to Gate
  2's publication-boundary decision; Gate 0 sources the facts they ask
  to VERIFY (mid-line-effective registers; the machine-visible effects).

## Source plan (the two families)

- **Family A:** full-corpus name search for every register and
  mechanism above (BPLCON0/1/2, COLORxx, DIWSTRT/DIWSTOP horizontal,
  BPLxDAT, playfield, dual playfield/DBLPF, HAM/hold-and-modify,
  EHB/extra-half-brite, HIRES, border, serial/shift register, ZD/COLOR
  ON/genlock, GAUD) — `LC_ALL=C /bin/grep -a`, per-node dispositions,
  newline-flattened before any absence claim, every figure reachable
  from a USED node opened as an image and listed.
- **Family B:** register summary (Appendix A/B) over narrative; a
  worked example or listing over a gloss; recorded outliers stay
  recorded (F-13's parity, SRC-1's resolution, I-9).

*(Research follows below in the same session.)*
