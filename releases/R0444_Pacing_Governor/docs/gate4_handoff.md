# R0444 (Real-Time Governor) — Gate 4 complete; target-session hand-off

**Branch:** `release/r0444-pacing-governor` (Gate 3/4 committed; pushed).
**Status:** implemented, cross builds + host verify green; **awaiting
Francesco's target boot** (the D4 VERIFY items and the D5 go/no-go — §34.5).

## What was built (ADR-0052, spec `specs/pacing_governor.md`)

- `am_fb_rpi4`: **double buffer** (2× virtual height; single-buffer fallback if
  the firmware refuses, recorded); **`am_fb_rpi4_flip`** via
  `TAG_SET_VIRT_OFFSET 0x48009` — a **zero-copy** present (the GPU moves its
  scan-out base; the ARM copies nothing); `fb_on_line` draws the back-buffer
  half; flush cleans that half only.
- `am_audio_rpi4`: an **elastic controller** over the ADR-0046 ring (a slow
  per-field fill-level tracking, not a per-sample resample) + a measurement-mode
  drop-on-overrun. The ratified tap/mix and underrun-hold are untouched.
- `main.c`: the **governor** — `own-the-scan-out`, pacing to the generic timer
  (`CNTPCT_EL0`/`CNTFRQ_EL0`, read at runtime) at the PAL colour-clock rate; the
  `+pacing` R-PO stage measuring **capacity** (the governor's compute + flip +
  resampler cost, with all real-time waits excluded — D5/N1) and the derived
  **overhead**; and the **paced field-rate check** (throttle ON → ~1.0×).

## Gate 4 evidence (host)

- Cross build **both** configs green (no new warnings); shipped `kernel8.img`
  **521,320 bytes, sha256 `8a8b4c2c…`**.
- Host `verify` green (129 suites); the freestanding `main.c` size assertion is
  the automated proof the model is untouched — `sizeof(am_machine_t)=1,319,336`
  held. No heap (the 2× buffer is a mailbox allocation; governor state
  file-static). `git diff` names only `src/hal/rpi4/`.

## What Francesco does (one boot, the branch's shipped image)

Flash `~/aminds-target-images/kernel8-pacing.img` (= the branch's kernel8.img)
as `kernel8.img`; reference config (force_turbo=1, heatsink). Capture:

1. **The bands** (photo) — still eight clean stripes; now DOUBLE-BUFFERED, so
   they should be tear-FREE compared to the single-buffer image (D4a/b).
2. **The `[R-PO] +pacing` block** (the full UART):
   - `busy+output` (re-measured in-session), `+pacing` **capacity**, the derived
     **governor overhead**, and the pre-declared go/no-go line;
   - the **`paced (throttle ON)`** ratio — must read **~1.0×** (proves pacing
     holds real Amiga time, D4c);
   - the elastic + flip diagnostics (drops/dups, single-buffer-fallback note if
     the 2× grant was refused), temp/throttle.

## Gate 5 reads (D5) — the pre-declared go/no-go

- **Ship + RTF-3 CLOSES** iff `+pacing` **capacity ≥ 1.15×** (⇔ governor
  overhead **≤ 0.03×**) AND `paced` ≈ 1.0× AND bands coherent. On success,
  **Historical Boot opens** as the next milestone.
- **Not shipped** iff capacity < 1.15× or overhead > 0.03× → **governor
  optimization before any other lever** (the reserved levers stay closed).
- The slack is effectively zero (baseline busy+output 1.18×, budget 0.03× →
  1.15×), so the reading is tight; the worst-case per-field budget is a recorded
  residual (real software / Historical Boot), not measured by the uniform busy
  guest.
