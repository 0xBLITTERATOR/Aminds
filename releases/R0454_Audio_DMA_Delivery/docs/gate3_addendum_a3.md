# R0454 — Gate 3 addendum: ADR-0056 Amendment A3 (RATIFIED 2026-09-12)

**Model, as configured (rule 14).** Opus 5, the orchestrating session, as
the base ADR's status states for R0454's Gate 3 (rule 13).

**What A3 changes, and what it does not.** A3 amends one acceptance clause
and its instruments. **No delivery code changed**: the chain, the holds, the
watchdog, the prefill and the controller's law are byte-identical.

**Francesco's decisions of 2026-09-12, carried into the code:**
1. A3 revision 4 ratified.
2. `q_dl_dmax5` is **not binding** at this reading. It prints; no zone
   fails the release.
3. The re-read waits for the layout result, so **no A3 image is staged
   here**. The builds below are verification builds only.

## 1. What was implemented

**A new pure translation unit, `src/hal/rpi4/am_audio_rs_window.c/.h`.**
- It holds A2's `rs_step_min`/`max` and `min5`/`max5`, **moved unchanged**,
  and A3's new statistics:
  - `rs_step_end`, the step of the last field before the run's end — the
    one binding statistic A3 adds;
  - `rs_step_mean5`, reported (A3.4 alternative (f));
  - the leads: `lead_min5_us`, `lead_end_us`, and `lead_at_step_min5_us`,
    the companion of the from-5 s minimum;
  - `q_dl` = fill − lead × 55,441.5/10⁶, in integer arithmetic
    (`lead_us × 110,883 / 2,000,000`, 64-bit), with `q_dl_min5`,
    `q_dl_max5` and `q_dl_dmax5`.
- **Why a separate unit (A3.5, the review's C-4(b)).** It is pure
  arithmetic: no MMIO, no timer read, no print. That is what lets the host
  compile it. A2's from-5 s pair lived inside the MMIO translation unit and
  was never host-checked (`gate3_addendum_a2.md`).
- §6.5: it is R0454's own unfrozen code, and it is the smaller of the two
  ways to get these statistics under a host test.

**`am_audio_rpi4.c/.h`.**
- `am_audio_rpi4_elastic_field` hands the unit the step it just set and the
  fill it sampled.
- **`am_audio_rpi4_field_lead(dev, lead_us)`**, declared in the header: the
  governor's lead, signed microseconds, paced fields only. It pairs with
  the fill and step of the controller call just made — the unit stores
  them; the call takes no fill, so it cannot be paired with a fresh read.
- The prime records `ring_dropped`, and the snapshot reports
  `window_drops`, the window's own (A3.5, the review's m-4: the counter is
  cumulative from `reset_counters`, and R-PO's paced run drops at its
  start).

**`main.c`.**
- `gov_field_paced` reads the generic timer right after
  `gov_present_and_track` and hands over *deadline − now* in signed
  microseconds. `gov_field_measure`, the unpaced variant, does not.
- `put_signed`, new: `put_dec` takes a `uint64_t`, and a Kickstart status
  field's lead is about −10 ms.
- `print_d8_line` prints `rs_step_end`, `rs_step_mean5`, the three leads,
  `q_dl_min5`/`max5`/`dmax5`, `q_dl_fields` and `window_drops`, all from
  the snapshot, `none` when empty.
- **The R0459 music stage** takes the queried DMA mask, like every other
  stage, and prints its own D8 and delivery line. These are the first
  images to run it on the DMA path, and a D7 fallback is sticky for the
  rest of the boot: without its own line, a fallback there would surface on
  the next stage's line. Its counters are report-only; it is a listening
  object.

**`tools/check_rpi4_boot_image.sh`** (A3.5, the review's m-5 and C-5).
- `am_audio_rs_window.c` joins the no-`uart0_`, no-mailbox loop.
- Three new clauses: the unit's **purity** (no `MMIO32`, no system
  register, no asm); `print_d8_line` reads the **snapshot**, never the live
  window (Kickstart runs on after its declared run end); the signed fields
  go through `put_signed`.

**CMake.** The unit in the image's source list; `test_audio_rs_window` as a
host target, an `add_test`, and a `verify` dependency.

## 2. The host test and the mutation set

`releases/R0454_Audio_DMA_Delivery/tests/host/test_audio_rs_window.c`,
**30 checks, 0 failures**, run inside `verify`.

It covers the 250-field edge; `rs_step_end`; the mean; the leads including
a negative one and a tie at the minimum; `q_dl` and its largest jump; that
an unpaced field counts for the step statistics only; the reset; that a
taken snapshot does not move under later fields; and **A3.5's two
pre-declared sawtooth cases** — a wrapping ring-only sawtooth at the
derived phase advance (0.32441 of a segment per field) must reach the
86-pair trigger through its ≈ 173-pair wrap jump, and a no-wrap sawtooth of
83-pair steps must stay under it.

**The mutation set (A3.5), run 2026-09-12: 6 of 6 applicable mutants
killed.**

| # | Mutant | Result |
|---|---|---|
| 1 | the live step in place of the snapshot | **excluded by construction**: the snapshot is taken by value, and the boot-image check asserts `print_d8_line` never reads the live window |
| 2 | an unsigned lead | KILLED — "a Kickstart status field's negative lead RAISES q_dl" |
| 3 | "≤" for "<" in `rs_step_min5`'s update | KILLED — "the companion lead is the FIRST minimum's, not the tie's" |
| 4 | a first difference across the window's edge | KILLED — "no first difference crosses the window's edge" |
| 5 | the lead's sign inverted in `q_dl` | KILLED — "a 1 ms lead is 55 pairs" |
| 6 | the mean counting pre-window fields | KILLED — "no mean before the 251st field" |
| 7 | the lead paired with a fresh queue read | **excluded by construction**: `am_audio_rpi4_field_lead` takes no fill |
| 8 | an unpaced field counted | KILLED — "no lead and no q_dl before the 251st field" |

The two exclusions follow A1.3's precedent of naming equivalents rather
than claiming a kill.

## 3. Integration and green runs (2026-09-12)

**The tree.** `release/r0454-audio-dma-delivery` merged with `origin/main`
(R0449, R0456, R0458, R0459), merge `64bca070`. Two conflicts, both
resolved by keeping both sides: `main.c` (R0454's run-end hook beside
R0449's Kickstart-image guard) and `check_rpi4_boot_image.sh` (R0454's
DMA-path clauses beside R0456's flip-order clause). The merge's two audio
inits — the music stage's and Kickstart's — take the queried DMA mask.

| Run | Result |
|---|---|
| host `verify` | **exit 0**, no `[FAIL]`; `test_audio_rs_window` runs inside it |
| cross build, the R-PO/scale image | **exit 0**, no error; only the pre-existing `freestanding.c` `snprintf` warnings |
| cross build, the Kickstart image (ROM read in place, build directory outside the work tree) | **exit 0**, 808,688 B |
| boot-image check, both images | **26 PASS, 0 FAIL** each |

The Kickstart configure was first refused for a build directory inside the
work tree — milestone rule 1 working as written. It was rebuilt outside.

## 4. What is left before the re-read

1. **The speed-variance sitting** (`research/Target_Speed_Variance/plan.md`)
   and its recorded reading. Francesco's decision 3.
2. Then the A3 images, from the tree above, with the integration diff
   committed under `releases/R0454_Audio_DMA_Delivery/docs/` (A2.3).
3. Then one sitting, two boots, every D8 item, D8.1 by ear on the scale and
   on R-PO's paced run, with the music stage as a report-only listening
   object.
