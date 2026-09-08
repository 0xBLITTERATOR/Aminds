# R0442 — Platform Output: the colour LUT (table-driven 12-bit→XRGB8888)

**Status:** **ADR-0050 RATIFIED 2026-09-08 ("Ratifico"); Gates 3-4 COMPLETE
on `release/r0442-display-colour-lut` (pushed) — HANDED OFF for the target
session.** verify green (test_colour_lut #108; host oracle enrolled, clean
under -Werror); cross build green; kernel8.img 516,872 bytes sha256
5d355a1d…; diff = am_fb_rpi4.c + main.c + CMakeLists.txt + release folder;
sizeof(am_machine_t) unchanged. Hand-off: `docs/gate4_handoff.md` (on the
branch). Gate 5 reads D4 validity (relative floor + throttled=0x0), the +lut
vs +fbeff finding, D3's ship rule, then D5's RTF-3 rule. The D4 ship bar is
the engineering default (ships iff coherent and not a regression — Francesco
set no sharper number). Opened 2026-09-08 as the colour-LUT lever triangulated by
the R0441 target finding (three prior attempts each excluded the store side;
the residual is per-pixel work on Core 0). **Milestone:** Custom Chipset —
the Platform Output track. **Design owner:** the Platform Output ADRs
(ADR-0044); ADR-0050 amends ADR-0044 D5 in mechanism only (mapping unchanged,
output byte-identical). **Model policy:** Opus for Gate 2 (amendment to a
ratified display ADR on the critical performance path — rule-13, as R0441);
Gates 0/1 on the session model (Opus 4.8), Gate 4 per the ordinary policy.
**Ground truth:** arithmetic and the A72's own cost, plus the R0441 target
finding (`research/Platform_Output_Cost/findings.md`). Gate 0 record:
`docs/research_gate0.md`.

## Objective

Reduce the per-pixel display cost — the term R0439/R0440/R0441 triangulated —
by replacing `expand_12_to_xrgb8888`'s ~10-op inline conversion, run per
pixel, with a single L1-cached indexed load into a precomputed 4096-entry
table. **Output is byte-identical** to what main ships (the table is derived
from the same mapping function at init), so there is zero fidelity exposure;
this is a pure performance change, tested on the board.

## Scope

IN (as ADR-0050 stands after Gate 2): the `static uint32_t g_xrgb_lut[4096]`
(16 KB BSS, no heap), filled once in `am_fb_rpi4_init` from
`expand_12_to_xrgb8888` (kept as generator + host oracle); the one-line draw
change in `fb_on_line` to `g_xrgb_lut[line->colour[x] & 0x0FFFu]`; an
exhaustive host test (`#include`s the driver, asserts equivalence over all
4096 c, wired into `verify` as its own CMake executable); the R-PO stage
matrix `none`/`+fbeff`/`+lut`/`+lut+audio`; the ADR-0044 D5 draw-path
annotation.

## Exclusions

The model (`src/machine/`, `include/aminds/` — untouched by construction);
the display sink boundary and the host mock (they test the 12-bit line);
the mapping arithmetic (unchanged — the table derives from it); dirty-line
skipping (ADR-0050 D6 — recorded, not opened); the 16-bpp path (R0441, on
its branch, not merged); double-buffering / swap / governor (ADR-0044 D3
deferrals); the audio path.

## Constraints

§7.3 (fidelity first — byte-identical, nothing to trade); §7.2 (the mapping
is stated arithmetic, the table derived from it — no magic blob); §6.5
(one-line draw change, `expand_12_to_xrgb8888` kept — no incidental
refactor); §6.4 (every citation carried; the host-test mechanism stated
truthfully after Gate 2 corrected it); ADR-0016 C10 (no heap — static BSS);
ADR-0008 (board code confined; the boundary unchanged).

## Expected behaviour

On the board: the eight bands appear **identical** to main (a coherency
check, not a colour re-verify — the output is byte-identical). The R-PO stage
prints `none`/`+fbeff`/`+lut`/`+lut+audio`. *Projection (a range, the target
session the arbiter; stated honestly as a hypothesis, not a fact):* `+lut`
recovers some fraction of the display erosion, plausibly up to about half; a
full recovery is not expected (the loop, source load and store the LUT does
not touch remain). The negative result (`+lut` ≈ `+fbeff`) is itself
informative — it refutes the conversion-arithmetic hypothesis and opens
dirty-line skipping (D6).

## Completion criteria

Gate 0 (done); Gate 1 (ADR-0050 + spec at ratification); Gate 2 (two blind
Opus — attempt 1 FAIL/all applied, attempt 2 PASS WITH CONDITIONS/all applied
— ratification is Francesco's); Gate 3 (the table + init fill, the one-line
draw change, the host test wired into `verify` with the demonstrated
`-Werror` hosted compile+run, the R-PO stage); Gate 4 (verify; bounds;
hand-off); **the target session (Francesco's, one boot): the bands + the R-PO
four runs**; Gate 5 (D3's ship rule then D5's RTF-3 rule, applied to the
capture, with D4's relative+throttle validity gate).

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-08, complete):** `docs/research_gate0.md` (F-LUT-1…4).
- **Gate 1 (2026-09-08, complete):** `docs/adr/0050-display-colour-lut.md`
  (PROPOSED); the implementation spec follows at ratification.
- **Gate 2 (2026-09-08, complete):** blind Opus ×2 — attempt 1 FAIL (1B/2C/5m,
  all applied), attempt 2 PASS WITH CONDITIONS (0B/2C, all applied).
  `docs/gate2_review_attempt1.md`. Awaiting ratification — Francesco's.
- **Gate 3:** the table, the draw change, the host test (with the demonstrated
  hosted `-Werror` compile+run), the R-PO stage.
- **Gate 4:** verify; bounds; hand-off.
- **Target session:** Francesco.
- **Gate 5:** D3's ship rule, then D5's RTF-3 rule.
