# R0449 session — boot 2 (`kernel8-r0449-main-rpo.img`, merged `main`), 2026-09-11

**Image:** `~/aminds-target-images/kernel8-r0449-main-rpo.img`, 530,640 B,
sha256 `d2f08964121510c6ae313e430d7145a24de468f417ffcd0815c3be4f0001be7f`.
This is main `fb2f4d26`'s default image, which contains the R0450, R0452 and
R0453 merges (checked with `git merge-base --is-ancestor`) and precedes
R0451. *[Recorded 2026-09-11, R0456 Gate 2 attempt 1 C-3.]*
**Capture:** `../tests/target/02-R0449_boot2_main_rpo_target.log` (raw UART
as pasted by Francesco). This image carries no R0449 code: it is `main`
with R0450, R0452 and R0453 merged. It serves as the A72 reading those
releases owed.

| reading | printed | pre-declared rule | result |
|---|---:|---|---|
| validity: `none` ×4 | 137 137 137 137, `throttled=0x0` throughout (34.5 → 39.9 °C) | flat within ±1 and not throttled | **valid** |
| **R0452's A72 reading** (the LTO layout effect measured on the host) | `none` = **137** | ≥ 134 | **PASS** |
| R-PO: `+lut+audio` | 128 | ≥ 125 keeps RTF-3 closed | **PASS** |
| `+fb+audio` against its own `none` | 129 against 137 | informational (the Platform Output cost) | — |
| governor: capacity, overhead, paced | 127, 0.02×, 100 | ≥ 115; ≤ 0.03×; ≈ 100 | **PASS** |
| flip readback | `resp=0x80000000 yoff=0` | accepted | PASS |
| elastic: `ring_dropped`, `underruns`, `rs_step` | 276, 0, 65512/65536 | R0447's own boots read 293 and 395 at start-up (the level every boot shows) | as before |
| elastic: `final_fill` | **424** (R0447's boots read 1,864 and 1,833) | "near 2048" | **explained below: a measurement-method change since R0453, not a regression** |

**Why `final_fill` reads 424.**
- `main.c` reads the ring fill live, after the stage has printed about 310
  characters: the `[pacing run]` line, the busy+output line, the overhead
  line and the elastic line's prefix. At 115,200 baud that takes about
  27 ms.
- Since R0453 the audio drain runs inside every UART TX wait. So for those
  27 ms the ring keeps draining at 55,441 pairs/s, about 1,500 pairs, with
  nothing producing.
- 1,934 − 1,510 ≈ 424: the reading is consistent with R0447's ≈ 1,850
  fill at the run's end.

This is R0453's intended effect showing through an instrument that samples
after printing: the same kind of method bias R0447 recorded for its own
drain-rate print.
- **The instrument fix** is to sample the fill at the run's end, before
  any print.
- **Owner:** R0454, which redefines the audio counters (ADR-0056 D6).
- **Trigger:** R0454's Gate 3, or any earlier release that reads
  `final_fill`.
