# R0454 — Gate 4 under Amendment A3 (2026-09-12)

**VERDICT: every item read is a PASS. One item was not read, and Gate 5
waits on it.** Evidence: `../tests/target/07-R0454a3_boot1_ks_target.log`
and `08-R0454a3_boot2_rpo_target.log`.

## A3's binding clause — the one Francesco made binding

**65,508 ≤ `rs_step_end` ≤ 65,561, inclusive.** Five stages reported it:

| boot | stage | `rs_step_end` | inside? |
|---|---|---|---|
| 1 (KS) | scale | 65,514 | yes |
| 1 (KS) | music | 65,511 | yes |
| 2 (R-PO) | scale | 65,514 | yes |
| 2 (R-PO) | music | 65,513 | yes |
| 2 (R-PO) | R-PO + pacing | 65,513 | yes |

**Five for five, and tightly**: every value sits in a 4-unit spread near
the band's lower edge, which is where 21 of the repository's 25
historical end values already sat. A3's whole point was to bind the one
quantity that measures the controller rather than the host's jitter, and
it behaves exactly as A3 predicted.

The from-5 s window is **reported, not binding** (Francesco, 2026-09-12)
and is unremarkable: `rs_step_min5`/`max5` 65,452–65,529 (scale),
65,421–65,528 (music).

## D8.6 — the capacity bar, on the delivery path under test

**126 ≥ 115. PASS**, on boot 2, on the DMA path, with `none` flat at
137 × 4 and `throttled` = 0x0 throughout. `+lut+audio` = 129. Governor
overhead 0.04×.

This is the reading the park was about: R0460's 6.3 % image variance
could have pushed a 122 down through the bar. It did not — the margin
is 11 points, not 6.

## Two standing VERIFY rows, discharged on silicon

- **The DMA re-fetch premise (ADR-0056 D4)** — that a self-linked hold
  CB is re-fetched from memory at every transfer start — was sourced
  from the letter of the datasheet and never observed. **`refetch=PASS`
  on every stage that ran long enough to exercise it**, on both images.
  The premise is now observed, not inferred.
- **R-AD3, the PWM FIFO depth.** `D8.10: FULL1->EMPT1 = 568 us` against
  the ≈ 577 µs predicted for 64 words (and ≈ 144 µs for 16). **64 words
  confirmed**, 1.6 % from prediction, identical on both boots.

## The delivery path itself — clean, on both images

`dma_hold_episodes=0`, `dma_late_links=0`, `dma_errors=0`,
`dma_stalls=0`, `dma_fallbacks=0`, `window_drops=0`,
`quiesce_timeouts=0`, `underruns=0`, `min_fresh_segments` 5–6,
`max_producer_gap_us` 40–84. **No F2 false trip**: not one
`fallback=stall-rule-1-hold` line on either boot, so the conflict that
Amendment A1 was written for did not fire, and A1's own correction is
not contradicted by anything here.

## `q_dl_dmax5` — the pre-declared reading, and its one excursion

The pre-declared rule: **zone 1** (at or under 39 pairs, 46 on
Kickstart) supplies the measured reference a future window bound would
be derived from; **zone 2 or 3** obliges the owner to investigate
*before* any bound is set.

| stage | `q_dl_dmax5` | zone |
|---|---|---|
| boot 1 scale | 2 | 1 |
| boot 1 music | 2 | 1 |
| boot 2 scale | 2 | 1 |
| boot 2 music | 3 | 1 |
| **boot 2 R-PO + pacing** | **259** | **above the bound — the trigger fires** |

**The trigger fired, and the investigation it obliges is already on
record.** The same line carries `rs_step_max = 66,847` — which is the
**clamp value**, the step set at the prime — together with
`ring_dropped = 311` and `lead_min5_us = 1,057` against
`lead_at_step_min5_us = 4,208`. That is the registered residual *"R-PO's
paced run starts over-full"* (ADR-0056 A2.1, quantified by A3.1): the
ring is not re-primed after the capacity run, the paced run therefore
begins over-full, and `q_dl` records the decay of that start rather than
anything the controller did wrong. The four stages that do NOT start
over-full read 2, 2, 2 and 3.

**Consequence for the deferred window bound:** the four zone-1 stages
supply its measured reference; **R-PO's paced run must be excluded from
that derivation, or re-primed first**, and that exclusion is now
evidenced rather than assumed. The register row is updated accordingly.

## The one item this sitting did NOT read

**The Kickstart `[R0454 KS] D8` block.** Boot 1's capture ends at the
t = 55 s status line; the block prints once, just after t = 60 s. The
Kickstart **[prime, 60 s]** window is therefore unread — the only
pre-declared D8 item of the whole amendment set still owing.

Everything up to t = 55 s is clean: `ratio=100` at every print,
`max_step_cck` 248 at t = 5 s then 93 thereafter, `fifo_empty_drains=0`,
`throttled=0x0`, 36.5–37.9 °C.

**What it costs to finish:** one boot of `kernel8-r0454a3-ks.img`, the
image already on the card, run ten seconds longer. Nothing is rebuilt.

## Two things to report honestly, neither blocking

1. **R0375 read 3.39× on boot 2**, against R0458's acceptance-4 band of
   3.40–3.46×. R0458 is FROZEN (2026-09-11) and discharged that
   acceptance then, so this is a regression re-read, not a gate — but it
   is 0.01 outside, and it is recorded rather than rounded. Boot 1 read
   3.40×, at the band's edge. Both sit inside R0460's unremoved 6.3 %
   image-level uncertainty, which is twenty times the miss.
2. **D8.7, the sides** (the tone and the scale on the LEFT channel) is a
   listening item and was not reported back. It is not inferable from a
   log.

---

# Addendum, 2026-09-12 — the Kickstart D8 block, read at last

Boot 4, `kernel8-r0454a3b-ks.img`, capture
`../tests/target/09-R0454a3b_boot4_ks_d8.log`.

**VERDICT: the last owing item is met. R0454's Gate 4 is COMPLETE on
every instrumented reading.**

| D8 item | required | Kickstart read | verdict |
|---|---|---|---|
| 2 `dma_hold_episodes` | 0 | 0 | PASS |
| 2 `dma_late_links` | 0 | 0 | PASS |
| 2 `fifo_empty_seen` | 0 | 0 | PASS |
| 2 `dma_errors` / `dma_stalls` | 0 | 0 / 0 | PASS |
| 2 `STA` end: GAPO1, GAPO2, WERR1, RERR1, BERR | all 0 | `0x600` — bits 2, 3, 4, 5 and 8 all clear | PASS |
| 3 `max_producer_gap_us` through the Copper phase | < 27,700 | **147** | PASS, 188× margin |
| 4 `min_fresh_segments` | ≥ 1 | **4** | PASS |
| 5 / A2 clamp: from 5 s never reaches 64,225 or 66,847 | — | min5 65,028, max5 65,522 | PASS |
| 5 / A3 `rs_step_end` | 65,508–65,561 | **65,512** | PASS |
| 9 the re-fetch VERIFY | both stages pass | `refetch=PASS` | PASS |
| — `dma_fallbacks`, `window_drops` | 0 | 0, 0 | PASS |

A3's binding clause is now met on **all three stages** and, counting
both Kickstart boots, **six readings out of six**.

## The finding this block was worth taking: A3.1's lead mechanism,
## confirmed quantitatively on silicon

`lead_min5_us = **−8,535**` — the **first negative lead ever recorded**.
At some field the producer was 8.5 ms *behind* where the controller
sampled it. Every other stage in the project's history has read a
positive lead of 6–11 ms.

That is exactly what A3.1 predicted for this stage, and the arithmetic
checks out. The lead term is **35.5 `rs_step` units per millisecond**,
so −8.5 ms should push the step about **300 units** below its settled
value; `rs_step_min5` reads 65,028 against `rs_step_mean5` 65,509.
A3.1's own recorded figure for the Kickstart status prints was 65,043 —
**this boot reads 65,028, fifteen units away.**

**And the instrument built to separate the two does separate them.**
`q_dl` is the queue with the lead term removed, and `q_dl_dmax5` reads
**10** against the Kickstart correct-run bound of **46** — zone 1. The
raw step swings ~480 units while the lead-corrected queue moves by ten
pairs. *The excursion is host timing, not the controller*, and that
sentence is now measured rather than modelled. It is the first direct
evidence that A3's lead mechanism is real and quantitatively right, and
it came from the one block that had never been implemented.

**Consequence for the deferred window bound:** all three stages are now
zone 1 and all three supply its measured reference. Nothing further is
owed to it by this release.

## Reported, not bound

- `final_fill = 1,465` (target 2,304), lower than the scale's 2,135 —
  consistent with a stage whose producer occasionally falls behind at a
  status print. **This is the first CLEAN final_fill reading on this
  stage**: the snapshot is taken before the block prints, so the
  registered instrument residual — *"`final_fill` is read AFTER ~310
  UART characters"* — does not apply to it.
- `ring_short = 1,801,332`: the clause counting it was retired by A2.2(2).

## One cosmetic defect in the repair itself

The delivery line printed **twice**. `print_d8_line` ends by printing it
as its own last statement, and the repair added a second call. The two
lines are byte-identical and no datum is affected. Corrected in the
source the same day; **no image is re-cut for it**, since the reading is
complete and correct.

## What Gate 5 still needs

Only Francesco's ears: **D8.1** (clean by ear) and **D8.7** (R0438's
tone on the LEFT, the scale on its documented side). Neither is
inferable from a log. Everything instrumented is read and passed.
