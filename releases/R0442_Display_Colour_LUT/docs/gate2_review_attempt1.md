# R0442 (colour LUT) — Gate 2 Architecture Review, attempt 1 (blind, Opus)

**Verdict: FAIL** — 1 BLOCKING, 2 CONDITIONS, 5 MINOR. The LUT mechanism is
sound and genuinely byte-identical (the reviewer independently confirmed the
whole `uint16` domain is safe, not just ≤ 0x0FFF, and no-heap-clean); the
blocker is in the correctness-verification *design description*, not the
mechanism. All findings applied 2026-09-08 (see below); no design change to
the LUT itself. Full review verbatim archived at Gate 5 in
`docs/adr_history.md`.

## Findings and disposition

- **B1 (BLOCKING) — the host-oracle run mechanism as written cannot execute.**
  D2/D7 claimed the exhaustive `g_xrgb_lut[c] == expand_12_to_xrgb8888(c)`
  test runs "in `verify` via `tools/check_rpi4_driver_syntax.sh`,
  R0440/R0441's precedent." That script is `-fsyntax-only` over a fixed file
  list — it produces no image and executes nothing, so it cannot run an
  assertion; and R0440/R0441's host tests (`test_dma_arith.c`,
  `test_rgb565.c`) were **standalone** (`#include "am_fb_rpi4.c"`, run by
  hand), NOT enrolled in `verify`. The byte-identity guarantee therefore had
  no stated, working enforcement. **APPLIED:** D2/D7 rewritten to the truthful
  mechanism — a standalone host test that `#include`s the driver and asserts
  over all 4096 c (the real `test_rgb565.c` precedent), AND genuinely wired
  into `verify` as its own CMake host executable + `add_test` (the way
  `test_display_sink` is, `CMakeLists.txt:1074`/`:2988`), never the syntax
  script.
- **C1 — the validity criterion dropped the throttle gate.** Removing R0441's
  mis-anchored absolute floor was right, but D4 replaced it with
  session-flatness ALONE, which would admit a uniformly clock-capped session
  (flat-but-low, e.g. `force_turbo` not in effect). Every valid R-PO block
  gated on `throttled=0x0` throughout. **APPLIED:** D4 restores "`throttled=0x0`
  (primary-source, `am_fb_rpi4_query_health`) throughout the block" as an
  explicit validity condition alongside session-flatness.
- **C2 — "the store side is not the bottleneck" overstated a self-contradicting
  source.** `findings.md` holds two conclusions in tension: the efficient-fill
  sub-finding said "bandwidth-bound," the 16-bpp sub-finding said "NOT
  bandwidth, per-pixel work." The ADR adopted the second without stating it
  supersedes the first. **APPLIED:** Gate 0 and the ADR Context now state the
  reconciliation explicitly (the 16-bpp result — halved store bytes AND halved
  flush lines, no help — refutes the efficient-fill's provisional
  bandwidth reading), and a note added to `findings.md`.
- **M1 — F-LUT-3 residency over-confident.** APPLIED: softened to "only the
  distinct colours on a line are touched, not 16 KB"; the eviction risk is
  already covered by D3's not-a-regression gate and its named failure branch.
- **M2 — cost budget omits the `dc cvac` flush.** APPLIED: named in Gate 0's
  budget (untouched by the LUT; 16-bpp's halved flush lines argue it is not
  dominant).
- **M3 — F-LUT-4 scope claim contradicts D7.** APPLIED: F-LUT-4 reconciled to
  D7 (also `tools/`, `docs/adr/0044`, the state file).
- **M4 — the ADR-0044 D5 annotation must name the 32-bpp XRGB8888 path.**
  APPLIED: the annotation states it makes the **32-bpp XRGB8888** draw path
  table-driven, so it does not compound D5's post-0049 staleness.
- **M5 — D3's "within ±1 band" can ship a 1-point regression.** APPLIED: noted
  as the noise floor, accepted.

## Confirmed clean (reviewer, explicitly)

Byte-identity and table domain (sound, robust over the whole `uint16` domain;
mask correct and sufficient); no-heap / ADR-0016 C10 (BSS `uint32_t[4096]`,
no malloc, `check_no_dynamic_allocation.sh` passes, `am_machine_t` unchanged);
scope / amendment discipline (only `src/hal/rpi4/`, `tools/`, `docs/adr/0044`,
the release folder, the state file; `expand_12_to_xrgb8888` kept as
generator/oracle — no §6.5 refactor); §7.3 (byte-identical → fidelity
untouched, a pure performance change); citations (all accurate but B1's).
