# R0454 — Gate 3 addendum: ADR-0056 Amendment A2 (2026-09-11)

**Model:** Opus 5, main session. **Authority:** ADR-0056 Amendment A2,
revision 4, RATIFIED by Francesco 2026-09-11 ("ratifico"), with R-a.
**Branch:** `release/r0454-audio-dma-delivery`.

## On this branch

- **A2.2(3):**
  - `am_audio_rpi4.c/.h`: `rs_step_min5`/`max5` and their field count
    `rs_fields` are counted in `am_audio_rpi4_elastic_field` from 250
    fields after the prime. That is Amiga time, and no timer read is added.
    They are reset at init, in `am_audio_rpi4_reset_counters` and at the
    prime (`window_open`), and copied into the D8 snapshot.
  - `main.c`: `print_d8_line` prints them, `none` when empty.
- **A2.2(2):** no code. `ring_short` is unchanged and reported only.
- **A2.3's two host cases** (`test_pwm_dma_chain.c`, T12):
  - **(1a)** From the premise's boundary (six fresh ahead, the current
    segment within 2 pairs of its end, the ring at 255 < S), a stall of
    5 × S − 8 pairs gives holds 0, late links 0, `min_fresh` 1: clean.
  - **(1b)** 5 × S + 8 pairs gives a late link, 1, and `min_fresh` 0.
  - **(2)** A stall past the whole queue (chain + ring + 300 pairs) gives a
    hold, 1.

  The unit reads 1,213 checks, 0 failures. These match Gate 2 attempt 2's
  reproduction exactly.
- **The cross build (default)** is clean: only the four known
  `freestanding.c:113` warnings.

## In the Kickstart integration (the merged tree for the images; R0449's stage)

This replaces `gate3_notes.md`'s integration note for the Kickstart status
block (A1 form: `run_end()` and the D8 lines at every status).
- **`guest.c`, `guest_run_kickstart`'s status block:** call `run_end()`
  **only at the t = 60 s status** (`next_status == 12 × KS_STATUS_CCK`),
  before that line's prints. This is the declared run end, and the window
  is [prime, 60 s].
- **`main.c`, `ks_on_status`:** after the health fields, print
  `print_d8_line("[R0454 KS]")` **once**, the first time a valid snapshot
  exists, which is right after t = 60 s. That call also prints the
  delivery line.
- **Removed:** the per-status D8 and delivery lines.
- **Kept, and within A2.2(1)'s budget:** the in-run prints, which are
  R0449's status line (about 190 characters, 16.5 ms) and its LED lines.
- **Unchanged:** `am_audio_rpi4_init(&g_audio, g_dma_mask)` in the
  Kickstart stage, and the two `main.c` textual resolutions and the check
  script's two clauses (`gate3_notes.md`).

The merged tree's diff for these edits is committed under `docs/` with the
images' record (A2.3, the attempt-1 review's m-7).
