# R0441 — Platform Output: the 16-bpp framebuffer (RGB565)

**Status:** **CLOSED — NOT SHIPPED (Francesco's decision 2026-09-08, "non spediamo R0441").** Gates 0-5 complete, ADR-0049 RATIFIED 2026-09-07, target session done 2026-09-08. The board granted 16-bpp cleanly but `+fbeff+audio`=1.13× MISSES the D4 ship gate (`≥ 1.20×`) by 7 points → the shipped sink stays 32-bpp XRGB8888; the branch `release/r0441-display-16bpp` is kept, not merged (as R0439/R0440). The relative display erosion (16-bpp +7.7% ≥ 32-bpp +6.8%) **refutes byte-proportionality** — the cost is per-pixel work on Core 0, not framebuffer byte bandwidth. That NEGATIVE result triangulated the colour-LUT lever → **R0442 (SHIPPED, +1.19×)**, R0441's lasting value. The D4 validity-floor mis-anchoring (my error: an absolute floor vs a same-session relative one) is RESOLVED going forward — ADR-0050 D4 adopted the corrected relative floor, target-validated. The 7-point miss fails at any honest baseline, so the floor technicality is moot. Capture: `tests/target/01-R0441_target.log`. Opened 2026-09-07 as **Lever A** of the
two remaining RTF-3 recovery levers (`research/Platform_Output_Cost/lever_comparison.md`),
Francesco's decision of 2026-09-07 to take the presentation-side lever
first, and the first lever ADR-0047 D5 named for Q-DN-COST. **Milestone:**
Custom Chipset — the Platform Output track. **Design owner:** the
Platform Output ADRs (ADR-0044); ADR-0049 amends ADR-0044 D4 (depth) and
D5 (mapping), nothing the model sees. **Model policy:** Opus for Gate 2
(and Gate 3 if it goes ahead) — an amendment to a ratified display ADR
with a bring-up VERIFY (rule-13, as R0436/R0440); Gates 0, 1, 4 on the
session's model (Fable 5.1, a rule-13 deviation for Gates 0/1, recorded
under rule 14). **Ground truth:** the firmware mailbox property interface
(Set depth 0x48005, Set pixel order 0x48006) and arithmetic; the measured
bandwidth-bound display cost. Gate 0 record: `docs/research_gate0.md`.

## Objective

Halve the framebuffer store bandwidth the display cost is bound by, at
zero fidelity cost. The Pi 4 sink converts each 12-bit Display-
Representation colour to **RGB565** (2 bytes/pixel) instead of XRGB8888
(4 bytes): 912×313×4 = 1,141,824 → 912×313×2 = 570,912 bytes/frame,
exactly halved. RGB565 is lossless for OCS 4:4:4 (the 4→5/4→6 expansions
are injective). No machine behaviour changes — only the Pi 4
framebuffer's own pixel format and the one expansion function.

## Scope

IN (*as ADR-0049 stands after Gate 2 — this paragraph outranks the ADR
under §11.1 and is swept accordingly*): the `expand_12_to_rgb565`
mapping (4→5/4→6 bit replication, D1) replacing `expand_12_to_xrgb8888`
in the draw path; the depth-16 mailbox request with the granted
depth/pitch/byte-order re-verified on the board (D2), including the
fall-back-to-32bpp path if the firmware refuses 16; the updated
`am_fb_rpi4.h` format contract and a host test of the mapping (D3, the
boundary and the host mock unchanged); the R-PO stage printing the
pre-declared acceptance (`+fb16+audio ≥ 120`) and its failure branch
(D4) and the final rule reading (D5); the ADR-0044 D4/D5 annotations.

## Exclusions

Anything the model owns (`src/machine/`, `include/aminds/` — untouched
by construction); the display sink boundary and the host mock (they test
the 12-bit line, not the format); double-buffering, swap, the governor
(ADR-0044 D3's deferrals — the pacing release's); interlace; the audio
path; the DMA path (R0440, not shipped); **Lever B / Q-DN-COST** (the
model-side den_tick cost — closed to code until its representative-guest
re-measure exists, D6); the §4.5.1 fallbacks (recorded, not opened, D7).

## Constraints

§7.3 (Historical Fidelity first: RGB565 is lossless for OCS, zero model
exposure); §6.4 (the mailbox tags and pixel order from the stored
source; every VERIFY named); §7.2 (the expansion arithmetic stated);
§6.5; ADR-0008 (board code confined; the boundary unchanged); ADR-0044
D3 (single-buffering, deferrals unchanged); ADR-0016 C10 (no heap).

## Expected behaviour

On the board: the granted depth reads back 16 (else fall back to 32-bpp,
recorded, measurement void); the eight bands appear in the expected
colours — a red band showing blue is the R/B swap D2 item 3 re-verifies;
the R-PO stage prints five runs and the acceptance/rule text. *Projection
(a RANGE, the target session the arbiter):* +fb16+audio ≈ 1.19-1.20× —
about half the gap to 1.25×, recovered at zero fidelity cost.

## Completion criteria

Gate 0 (done); Gate 1 (ADR-0049 + spec); Gate 2 (blind Opus,
ratification — Francesco's); Gate 3 (the mapping, the depth request and
fallback, the host test, the stages); Gate 4 (verify; bounds; hand-off);
**the target session (Francesco's, one boot): the bands + the R-PO five
runs**; Gate 5 (D4's acceptance then D5's rule, applied to the capture).
In parallel from Gate 3 (D6): the representative busy guest and its
golden, Lever B's pre-code prerequisite.

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-07, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-07, complete):** `docs/adr/0049-display-16bpp-rgb565.md`
  (PROPOSED); the implementation spec follows at ratification.
- **Gate 2 (2026-09-07, complete):** blind Opus — PASS WITH CONDITIONS (0 blocking, 3 conditions, 5 minor, all applied): C-1 both expansions/store widths kept and selected on granted depth; C-2 Gate 3 must capture the granted depth word, not echo the request; C-3 the acceptance basis re-anchored (16-bpp halves the display store cost; +fb32 display 117, +fb32+audio 116; threshold ≥120 unchanged). `docs/gate2_review_attempt1.md`. Awaiting ratification — Francesco's.
- **Gate 2 — ratified 2026-09-07** ("ratifico"); implementation spec `specs/display_16bpp.md` written.
- **Gate 3 (2026-09-07, in progress):** Opus, branch `release/r0441-display-16bpp`; `specs/display_16bpp.md` (the mapping, the depth request + granted-depth read-back + fallback, the host test, the stages); the representative busy guest (D6) in parallel, its own record.
- **Gate 4:** verify; bounds; hand-off.
- **Target session:** Francesco.
- **Gate 5:** D4's acceptance, then D5's rule.
