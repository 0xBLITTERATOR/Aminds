# R0456 — Gate 4 target, boot 2: `kernel8-r0456-rpo.img` (2026-09-11)

**Performed by Francesco** on the physical Raspberry Pi 4.
- **The image:** `kernel8-r0456-rpo.img`, 530,252 B, sha256 `84957e5a…`.
- **The raw UART capture:** `../tests/target/02-R0456_boot2_rpo_target.log`,
  as pasted, up to the R0422 banner.

## Verdict: PASS — the binding bar is met; R0456 ships the per-field clean and the clear

**The readings against ADR-0052 A1.3, pre-declared before the capture:**

| A1.3 item | reading | verdict |
|---|---|---|
| **Validity:** `none` flat within ±1 | 137, 137, 137, 137 | VALID |
| **Validity:** `throttled` = 0x0 throughout | 0x0 at every health line; 34.0 → 41.3 °C | VALID |
| **Validity:** identical workload (`steps=26885971 cck=134784170` on every `[run]`/`[pacing run]` line) | all 16 lines identical | VALID |
| **The binding bar** (Francesco, 2026-09-11): capacity ≥ 115 | **capacity = 125** | **PASS** |
| **Overhead** (reported, not binding) | busy+output 129 − capacity 125 = **0.04×** | reported |
| **The clean's own share**, in-session: (busy+output − capacity) − 0.02× | 0.04 − 0.02 = **0.02×**. Attributable: this image's `none` is 137 (±1 of 137) and its busy+output is 129 (±1 of 129) | reported |
| **Audio, the R-PO paced run:** `fifo_empty_drains` = 0 and `max_drain_gap_us` < 144, from 1 s in | 0 and **84 µs** | PASS |
| **The informational comparison** with R0449 boot 2, valid because `none` ≥ 136 | capacity 127 → 125; `+lut+audio` 128 → 128; `none` 137 → 137 | the clean costs 0.02× of capacity; the other stages are unchanged |

**What A1.3's "if the bar passes" branch means here.**
- R0456 ships A1.1 (the per-field clean before the flip) and A1.2 (the
  clear at a stage's start).
- RTF-3 stays closed: `+lut+audio` is 128, above 125.
- Capacity is 125, a margin of 1.25× over real time, against the 1.15× floor.

## The other figures

- **The paced run holds real time:** `paced(throttle ON)=100`.
- **The flip readback** is `resp=0x80000000 yoff=0`.
- **The elastic line** reads `ring_dropped=261`, `final_fill=247`,
  `underruns=0`, `rs_step=65512/65536`. `ring_dropped` is at the start-up
  level every boot shows: R0449 boot 2 read 276, and R0447's boots read
  293 and 395. `final_fill` is read after the stage's UART prints, which
  is the register's known method bias. R0454 owns it; ADR-0056 D8 samples
  at the run's end, before any print.
- **The scale** reads as in boot 1: `fifo_empty_drains=0`,
  `max_drain_gap_us=39`, `underruns=0`.
- **R0375:** 3.43× real Amiga speed.

## R0456's target validation is complete

- **Boot 1** (`gate4_target_boot1.md`): on screen, all OK. G4T-F1 and
  G4T-F2 are discharged.
- **Boot 2** (this document): the binding bar is met, with a valid reading.

**Owed as evidence:** the boot 1 photograph file.
