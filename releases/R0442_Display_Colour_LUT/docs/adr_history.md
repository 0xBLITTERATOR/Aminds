# R0442 — ADR-0050 history: the colour LUT, proposed, reviewed, ratified, shipped

**2026-09-07/08.** ADR-0050 made the Pi 4 draw path table-driven — a precomputed
4096-entry `g_xrgb_lut` replacing `expand_12_to_xrgb8888`'s inline per-pixel
conversion, byte-identical output — the lever the R0441 finding triangulated
(the display cost is per-pixel work, not byte bandwidth). It amends ADR-0044 D5
in the *mechanism* only. Two blind Opus Gate 2 reviews:

- **Attempt 1 — FAIL** (1 BLOCKING, 2 conditions, 5 minor; all applied, no
  design change). B1: the ADR claimed the exhaustive host oracle ran "in
  `verify` via `tools/check_rpi4_driver_syntax.sh`" — a syntax-only script that
  executes nothing — and mischaracterised the R0440/R0441 precedent (whose host
  tests were standalone, unwired). The byte-identity guarantee therefore had no
  working enforcement as written. Fixed: the host test `#include`s the driver
  and is enrolled in `verify` as its own CMake executable, the truthful
  mechanism. C1 restored the `throttled=0x0` validity gate dropped alongside the
  mis-anchored floor; C2 reconciled the bandwidth-vs-per-pixel contradiction in
  `findings.md`.
- **Attempt 2 — PASS WITH CONDITIONS** (0 blocking). B1 confirmed genuinely
  fixed; C1/C2/M1–M5 resolved; two conditions (cite `test_rgb565.c` as
  git-history/unmerged; flag the host test as novel to `verify` so Gate 3 proves
  the `-Werror` compile+run) — both applied. The reviewer independently
  confirmed the byte-identity is robust over the whole `uint16` domain and the
  change is no-heap-clean.

Full reviews: `docs/gate2_review_attempt1.md`.

**Ratified** by Francesco 2026-09-08 ("Ratifico"); the D4 ship bar left at the
engineering default (ships iff coherent and not a regression — no sharper number
set). Gate 3 wired the table + init fill + the one-line draw change + the host
oracle (65536/65536 over the whole `uint16` domain), demonstrated clean under
`-Werror`. Gate 4 green; kernel not byte-identical (the sink changed).

**Shipped** — target Boot 1 (2026-09-08): validity PASS (none flat 123,
throttled=0x0 throughout); `+lut` = 1.19× vs `+fbeff` = 1.15× → the LUT recovers
~half the display erosion (bands coherent) → D3 ships; merged to main. RTF-3
(D5): `+lut+audio` = 1.18× < 1.25× (the then-criterion) → RTF-3 stayed open and
dirty-line skipping was named next; both re-read later against the corrected
1.15× criterion. Capture: `tests/target/01-R0442_target.log`.
